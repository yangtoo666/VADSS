/* USER CODE BEGIN Header */
/**
  ******************************************************************************
  * @file           : main.c
  * @brief          : VAD触发式离线语音分离播放器
  ******************************************************************************
  */
/* USER CODE END Header */
/* Includes ------------------------------------------------------------------*/
#include "main.h"
#include "extmem_manager.h"

/* Private includes ----------------------------------------------------------*/
/* USER CODE BEGIN Includes */
#include "hyperram.h"
#include "npu_cache.h"
#include "led.h"
#include "uart.h"
#include "es8388.h"
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <math.h>
#include "streaming_dprnn_int8_stateful_qdq.h"
#include "streaming_dprnn_int8_stateful_qdq_data.h"
/* USER CODE END Includes */

/* Private typedef -----------------------------------------------------------*/
/* USER CODE BEGIN PTD */
#define CACHE_ALIGN_SIZE(s) (((s) + 31) & ~31)

/* USER CODE END PTD */

/* Private define ------------------------------------------------------------*/
/* USER CODE BEGIN PD */
#define NPU_WEIGHTS_SIZE (sizeof(g_streaming_dprnn_int8_stateful_qdq_weights_array)) //

#define NPU_BYPASS_TEST 0

#define VAD_PORT GPIOD
#define VAD_PIN GPIO_PIN_1
#define VAD_ACTIVE_STATE 1

#define AUDIO_SAMPLE_RATE 8000
#define AUDIO_CHANNELS 1
#define BITS_PER_SAMPLE 16
#define MAX_RECORD_SAMPLES 32000U

// NPU 分块拼接参数 (与 Python 保持一致)
#define NPU_BLOCK_SAMPLES 2000    // ← 与模型输入匹配
#define NPU_OVERLAP_SAMPLES 500  // ← 1/4 重叠，折衷平滑与计算量
#define NPU_STRIDE_SAMPLES (NPU_BLOCK_SAMPLES - NPU_OVERLAP_SAMPLES) // 6000

#define OUT1_SCALE  0.017632076516747475f   // 从头文件 OUT_1_SCALE
#define OUT1_ZP     0                        // 从头文件 OUT_1_ZERO_POINT
#define OUT2_SCALE  0.021718958392739296f   // 从头文件 OUT_2_SCALE
#define OUT2_ZP     0                        // 从头文件 OUT_2_ZERO_POINT
#define IN_SCALE   0.0074805147014558315f   // 从头文件 IN_1_SCALE
#define IN_ZP      0                         // 从头文件 IN_1_ZERO_POINT

//#define INPUT_GAIN 20.0f

typedef enum {
  STATE_IDLE,
  STATE_RECORDING,
  STATE_PROCESSING,
  STATE_PLAYING_SPK1,
  STATE_PLAYING_SPK2
} SystemState_t;
/* USER CODE END PD */

/* Private macro -------------------------------------------------------------*/
/* USER CODE BEGIN PM */
/* USER CODE END PM */

/* Private variables ---------------------------------------------------------*/
CACHEAXI_HandleTypeDef hcacheaxi;

I2C_HandleTypeDef hi2c2;

RAMCFG_HandleTypeDef hramcfg_SRAM3;
RAMCFG_HandleTypeDef hramcfg_SRAM4;
RAMCFG_HandleTypeDef hramcfg_SRAM5;
RAMCFG_HandleTypeDef hramcfg_SRAM6;

SAI_HandleTypeDef hsai_BlockB1;
SAI_HandleTypeDef hsai_BlockA1;
DMA_HandleTypeDef handle_GPDMA1_Channel2;
DMA_HandleTypeDef handle_GPDMA1_Channel1;

UART_HandleTypeDef huart1;

XSPI_HandleTypeDef hxspi1;
XSPI_HandleTypeDef hxspi2;

/* USER CODE BEGIN PV */
static volatile uint32_t rec_dwt_start = 0;
static volatile uint32_t rec_dwt_end = 0;

static uint32_t recording_start_ms = 0;

static uint32_t playback_start_ms = 0;
#define PLAYBACK_TIMEOUT_MS 6000

// ★ 保留原有的指针声明！后续代码还要用！
static stai_network *network = NULL;
static int8_t *input_buffer = NULL;    // float* → int8_t*
static int8_t *output1_buffer = NULL;  // float* → int8_t*
static int8_t *output2_buffer = NULL;  // float* → int8_t*

// ★ NPU 上下文和 IO 缓冲强制放入外部 RAM (.EXTRAM)
__attribute__((aligned(32))) static uint8_t network_context_buffer[STAI_STREAMING_DPRNN_INT8_STATEFUL_QDQ_CONTEXT_SIZE];

__attribute__((aligned(32))) static int8_t npu_input_buffer[2000];    // float→int8_t，去.EXTRAM→SRAM
__attribute__((aligned(32))) static int8_t npu_output1_buffer[2000];  // 同上
__attribute__((aligned(32))) static int8_t npu_output2_buffer[2000];  // 同上

// ★ 大改：移除指针，改为强制分配到外部 RAM (.EXTRAM) 的全局数组
//__attribute__((aligned(32))) static uint8_t activations_buffer[STAI_STREAMING_DPRNN_INT8_STATEFUL_QDQ_ACTIVATIONS_SIZE]__attribute__((section(".EXTRAM")));
__attribute__((aligned(32))) static uint8_t activations_buffer[STAI_STREAMING_DPRNN_INT8_STATEFUL_QDQ_ACTIVATIONS_SIZE];

// ★ 大改：音频 DMA 和算法缓冲区也非常大，全部强制放入外部 RAM
// ★★★ 终极优化：在 HyperRAM 中开辟与 Flash 权重完全等大的缓冲区 ★★★
__attribute__((aligned(32))) static uint8_t npu_weights_buffer[sizeof(g_streaming_dprnn_int8_stateful_qdq_weights_array)]__attribute__((section(".EXTRAM")));
__attribute__((aligned(32))) static int16_t record_buffer[MAX_RECORD_SAMPLES * 2] __attribute__((section(".EXTRAM")));
__attribute__((aligned(32))) static int16_t mono_in_buffer[MAX_RECORD_SAMPLES] __attribute__((section(".EXTRAM")));
__attribute__((aligned(32))) static int16_t out_spk1_buffer[MAX_RECORD_SAMPLES] __attribute__((section(".EXTRAM")));
__attribute__((aligned(32))) static int16_t out_spk2_buffer[MAX_RECORD_SAMPLES] __attribute__((section(".EXTRAM")));

// 以下小数组留在内部 RAM 即可
__attribute__((aligned(32), section(".EXTRAM")))static int16_t prev_ov_spk1[NPU_OVERLAP_SAMPLES];
__attribute__((aligned(32), section(".EXTRAM")))static int16_t prev_ov_spk2[NPU_OVERLAP_SAMPLES];
__attribute__((aligned(32), section(".EXTRAM")))static int16_t curr_int_out1[NPU_BLOCK_SAMPLES];
__attribute__((aligned(32), section(".EXTRAM")))static int16_t curr_int_out2[NPU_BLOCK_SAMPLES];

__attribute__((aligned(32), section(".EXTRAM")))static float ai_input[NPU_BLOCK_SAMPLES];
__attribute__((aligned(32), section(".EXTRAM")))static float ai_out1[NPU_BLOCK_SAMPLES];
__attribute__((aligned(32), section(".EXTRAM")))static float ai_out2[NPU_BLOCK_SAMPLES];

volatile uint32_t recorded_samples = 0;
volatile uint8_t play_cplt = 0;

SystemState_t system_state = STATE_IDLE;
/* USER CODE END PV */

/* Private function prototypes -----------------------------------------------*/
static void MX_GPIO_Init(void);
static void MX_GPDMA1_Init(void);
static void MX_XSPI1_Init(void);
static void MX_USART1_UART_Init(void);
static void MX_I2C2_Init(void);
static void MX_SAI1_Init(void);
static void MX_CACHEAXI_Init(void);
static void MX_RAMCFG_Init(void);
static void SystemIsolation_Config(void);
/* USER CODE BEGIN PFP */
static void npu_system_config(void);
static void start_recording(void);
static void stop_recording(void);
static void start_playback(int16_t *buffer, uint32_t size);
int ai_voice_process(const int16_t *in_data, int16_t *out_spk1, int16_t *out_spk2, uint32_t len);
static void MPU_Config_HyperRAM_NoCache(void);
static void MPU_Config_HyperRAM_Cacheable(void);
void MX_RIF_Init(void);
/* USER CODE END PFP */

/* Private user code ---------------------------------------------------------*/
/* USER CODE BEGIN 0 */
void DWT_Init(void)
{
    CoreDebug->DEMCR |= CoreDebug_DEMCR_TRCENA_Msk;
    DWT->CYCCNT = 0;
    DWT->CTRL |= DWT_CTRL_CYCCNTENA_Msk;
}

void sys_delay_us(uint32_t us)
{
    uint32_t start_tick = DWT->CYCCNT;
    uint32_t delay_ticks = us * (SystemCoreClock / 1000000U);
    while ((DWT->CYCCNT - start_tick) < delay_ticks);
}

// ★★★ 新增：HardFault C 语言处理函数 ★★★
void Debug_HardFault_Handler(uint32_t *stack_frame)
{
    uint32_t r0 = stack_frame[0];
    uint32_t r1 = stack_frame[1];
    uint32_t r2 = stack_frame[2];
    uint32_t r3 = stack_frame[3];
    uint32_t r12 = stack_frame[4];
    uint32_t lr = stack_frame[5];    // 调用本函数的地址
    uint32_t pc = stack_frame[6];    // 出错的指令地址！！！
    uint32_t xpsr= stack_frame[7];
    (void)r12;  // suppress unused warning
    (void)xpsr; // suppress unused warning

    uint32_t cfsr = SCB->CFSR;  // Configurable Fault Status
    uint32_t hfsr = SCB->HFSR;  // HardFault Status
    uint32_t mmfar = SCB->MMFAR; // MemManage Fault Address
    uint32_t bfar = SCB->BFAR;   // Bus Fault Address

    printf("\r\n\r\n!!!!!!!!!! HARDFAULT !!!!!!!!!!\r\n");
    printf("PC = 0x%08X <-- 出错的指令地址\r\n", (unsigned)pc);
    printf("LR = 0x%08X <-- 调用来源\r\n", (unsigned)lr);
    printf("R0 = 0x%08X R1=0x%08X R2=0x%08X R3=0x%08X\r\n", (unsigned)r0, (unsigned)r1, (unsigned)r2, (unsigned)r3);
    printf("CFSR= 0x%08X HFSR=0x%08X\r\n", (unsigned)cfsr, (unsigned)hfsr);

    // 如果有精确地址，打印出来
    if (cfsr & (1<<7)) {
        printf("MMFAR=0x%08X <-- 非法访问的精确地址\r\n", (unsigned)mmfar);
    }
    if (cfsr & (1<<15)) {
        printf("BFAR =0x%08X <-- 总线错误地址\r\n", (unsigned)bfar);
    }

    // 逐位解析 CFSR，直接告诉你原因
    if (cfsr & 0x01) printf("-> IACCVIOL: 取指令访问违例(NPU/CPU没权限执行此处代码)\r\n");
    if (cfsr & 0x08) printf("-> MUNSTKERR: 异常出栈错误\r\n");
    if (cfsr & 0x10) printf("-> MSTKERR: 异常入栈错误\r\n");
    if (cfsr & 0x100) printf("-> IBUSERR: 取指令总线错误(通常是指令地址不可访问)\r\n");
    if (cfsr & 0x200) printf("-> PRECISERR: 精确数据总线错误(地址在BFAR中)\r\n");
    if (cfsr & 0x400) printf("-> IMPRECISERR: 非精确数据总线错误(DMA/NPU总线冲突)\r\n");
    if (cfsr & 0x8000) printf("-> BFARVALID: BFAR地址有效\r\n");
    if (cfsr & 0x10000) printf("-> UNDEFINSTR: 未定义指令\r\n");
    if (cfsr & 0x20000) printf("-> INVSTATE: 非法执行状态\r\n");
    if (cfsr & 0x40000) printf("-> INVPC: 非法PC加载\r\n");
    if (cfsr & 0x80000) printf("-> NOCP: 协处理器访问错误\r\n");
    if (cfsr & 0x1000000) printf("-> UNALIGNED: 未对齐访问(怀疑Cache维护或NPU指针)\r\n");
    if (cfsr & 0x2000000) printf("-> DIVBYZERO: 除零\r\n");
    printf("!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!\r\n");

    __disable_irq();
    while(1) {
        // 这里可以加 LED 闪烁，肉眼确认是 HardFault
        // LED0(0);
        HAL_Delay(100);
        LED0(1);
        HAL_Delay(100);
    }
}
/* USER CODE END 0 */

/**
  * @brief  The application entry point.
  * @retval int
  */
int main(void)
{

  /* USER CODE BEGIN 1 */

  /* USER CODE END 1 */

  /* Enable the CPU Cache */

  /* Enable I-Cache---------------------------------------------------------*/
  SCB_EnableICache();

  /* Enable D-Cache---------------------------------------------------------*/
  SCB_EnableDCache();

  /* MCU Configuration--------------------------------------------------------*/

  /* Update SystemCoreClock variable according to RCC registers values. */
  SystemCoreClockUpdate();
  HAL_Init();

  /* USER CODE BEGIN Init */

  /* USER CODE END Init */

  /* Update SystemCoreClock variable */
  SystemCoreClockUpdate();

  /* USER CODE BEGIN SysInit */

  /* USER CODE END SysInit */

  /* Initialize all configured peripherals */
  MX_GPIO_Init();
  MX_GPDMA1_Init();
  MX_XSPI1_Init();
  MX_USART1_UART_Init();
  MX_I2C2_Init();
  MX_SAI1_Init();
  MX_CACHEAXI_Init();
  SystemIsolation_Config();
  MX_EXTMEM_MANAGER_Init();
  /* USER CODE BEGIN 2 */
  MX_RIF_Init();

  MX_RAMCFG_Init();





  uint32_t sai_clk = HAL_RCCEx_GetPeriphCLKFreq(RCC_PERIPHCLK_SAI1);
    uint32_t current_mckdiv = (hsai_BlockA1.Instance->CR1 & SAI_xCR1_MCKDIV) >> SAI_xCR1_MCKDIV_Pos;
    printf("Raw SAI CLK: %lu Hz, Current MCKDIV: %lu\r\n", sai_clk, current_mckdiv);

  // ★★★ 必须添加：初始化 DWT 周期计数器，否则 sys_delay_us() 会死机 ★★★
    DWT_Init();
    // ★★★ 新增：总线速度诊断 ★★★
    printf("\r\n========== BUS SPEED DIAGNOSTIC ==========\r\n");
#define BENCH_SIZE_WORDS (1024 * 32) // 128KB
    uint32_t start_tick, end_tick;
    volatile uint32_t sum = 0;

    start_tick = HAL_GetTick();
    uint32_t *ptr_ram = (uint32_t *)0x90000000;
    for(int i = 0; i < BENCH_SIZE_WORDS; i++) { sum += ptr_ram[i]; }
    end_tick = HAL_GetTick();
    printf("[BENCH] HyperRAM Read 128KB: %lu ms\r\n", end_tick - start_tick);

    start_tick = HAL_GetTick();
    uint32_t *ptr_flash = (uint32_t *)g_streaming_dprnn_int8_stateful_qdq_weights_array;
    for(int i = 0; i < BENCH_SIZE_WORDS; i++) { sum += ptr_flash[i]; }
    end_tick = HAL_GetTick();
    printf("[BENCH] Flash Read 128KB: %lu ms\r\n", end_tick - start_tick);
    printf("==========================================\r\n\r\n");

    // 骗过编译器
    if (sum == 0xDEADBEEF) printf("Dummy\r\n");

    printf("[DIAG] === Flash access test ===\r\n");

    // 测试 1：读 0x70100000（Flash 起始）
    volatile uint32_t *flash_base = (volatile uint32_t *)0x70100000;
    printf("[DIAG] Flash @0x70100000: 0x%08X\r\n", flash_base[0]);

    // 测试 2：读 0x70100400（APP 代码起始，应该是向量表）
    volatile uint32_t *app_start = (volatile uint32_t *)0x70100400;
    printf("[DIAG] Flash @0x70100400: 0x%08X\r\n", app_start[0]);

    // 测试 3：读 0x7011CB80（权重地址）
    volatile uint32_t *weights_addr = (volatile uint32_t *)0x7011CB80;
    printf("[DIAG] Flash @0x7011CB80: 0x%08X 0x%08X\r\n", weights_addr[0], weights_addr[1]);

    // 测试 4：读权重数组（通过符号）
    printf("[DIAG] Weights symbol @%p: 0x%08X 0x%08X\r\n",
           g_streaming_dprnn_int8_stateful_qdq_weights_array,
           ((uint32_t*)g_streaming_dprnn_int8_stateful_qdq_weights_array)[0],
           ((uint32_t*)g_streaming_dprnn_int8_stateful_qdq_weights_array)[1]);
    printf("[DIAG] === Flash access test ===\r\n");


    // NPU 配置
    npu_system_config();

    // ★ 修正后的时钟诊断代码 ★
    printf("\r\n========== NPU CLOCK DIAGNOSTIC ==========\r\n");

    // IC6 诊断 (源为 PLL2 = 1000MHz)
    {
      uint32_t ic6_reg = RCC->IC6CFGR;
      uint32_t div_val = (ic6_reg >> 28) & 0xF;
      uint32_t div = div_val + 1;
      uint32_t freq = 1000000000 / div; // ★ 源是 PLL2 (1GHz)

      printf("IC6CFGR = 0x%08lX\r\n", ic6_reg);
      printf("  Div field (bits 28-31) = %lu -> Divider = %lu\r\n", div_val, div);
      printf("  Estimated Freq ~= %lu MHz (Target: 1000 MHz)\r\n", freq / 1000000);
    }

    // IC11 诊断 (源为 PLL3 = 800MHz)
    {
      uint32_t ic11_reg = RCC->IC11CFGR;
      uint32_t div_val = (ic11_reg >> 28) & 0xF;
      uint32_t div = div_val + 1;
      uint32_t freq = 800000000 / div; // ★ 源是 PLL3 (800MHz)

      printf("IC11CFGR = 0x%08lX\r\n", ic11_reg);
      printf("  Div field (bits 28-31) = %lu -> Divider = %lu\r\n", div_val, div);
      printf("  Estimated Freq ~= %lu MHz (Target: 800 MHz)\r\n", freq / 1000000);
    }
    printf("==========================================\r\n");



    // 3.1 分配网络上下文
    network = (stai_network*)network_context_buffer;
    input_buffer = npu_input_buffer;
    output1_buffer = npu_output1_buffer;
    output2_buffer = npu_output2_buffer;

    // 3.4 初始化网络
    stai_return_code ret = stai_streaming_dprnn_int8_stateful_qdq_init(network);
    printf("[NPU_INIT] init() returned %d (expect %d)\r\n", ret, STAI_SUCCESS);
    if (ret != STAI_SUCCESS) {
        printf("Appli: Network init fail, error=%d\r\n", stai_streaming_dprnn_int8_stateful_qdq_get_error(network));
        while(1);
    }

    uint32_t *ctx = (uint32_t *)network_context_buffer;
    printf("[NPU_CTX] Context dump:\r\n");
    for (int i = 0; i < 50; i++) {
        printf(" [%2d] 0x%08lX\r\n", i, ctx[i]);
    }
    printf("[DIAG] output1_buffer addr: %p\r\n", output1_buffer);
    printf("[DIAG] output2_buffer addr: %p\r\n", output2_buffer);



//      // 改后：直接指向 Flash 中的权重数组
//      const stai_ptr weights_ptr = (stai_ptr)g_streaming_dprnn_int8_stateful_qdq_weights_array;
//
//      ret = stai_streaming_dprnn_int8_stateful_qdq_set_weights(network, &weights_ptr, 1);


    // ★★★ 把权重从 Flash 拷贝到 HyperRAM，NPU 只从 RAM 读取 ★★★
    size_t weights_size = sizeof(g_streaming_dprnn_int8_stateful_qdq_weights_array);
    printf("[DIAG] Copying weights from Flash (%p) to HyperRAM (%p), size=%lu\r\n",
           (void*)g_streaming_dprnn_int8_stateful_qdq_weights_array,
           (void*)npu_weights_buffer,
           (unsigned long)weights_size);

    // ========== ① HyperRAM 64-bit 基础写入测试（先排除硬件问题）==========
    {
        volatile uint64_t *hyperram_test = (volatile uint64_t *)0x900547c0;
        hyperram_test[0] = 0x3f4fa1923f56298eULL;  // 第一个权重值
        __DSB();
        uint64_t read_back = hyperram_test[0];
        printf("[DIAG] HyperRAM 64-bit test: wrote=0x%016llX read=0x%016llX\r\n",
               (unsigned long long)0x3f4fa1923f56298eULL,
               (unsigned long long)read_back);

        if (read_back != 0x3f4fa1923f56298eULL) {
            printf("[FATAL] HyperRAM 64-bit write failed! HyperRAM/XSPI1/MPU 有问题\r\n");
            Error_Handler();
        }
    }

    // ========== ② 打印源地址（Flash/SRAM）的实际内容 ==========
    printf("[DIAG] Source weights @%p:\r\n", (void*)g_streaming_dprnn_int8_stateful_qdq_weights_array);
    const uint64_t *src_u64 = (const uint64_t*)g_streaming_dprnn_int8_stateful_qdq_weights_array;
    for (int i = 0; i < 8; i++) {
        printf("  [%d] 0x%08X%08X\r\n", i,
               (unsigned)(src_u64[i] >> 32),
               (unsigned)(src_u64[i] & 0xFFFFFFFF));
    }

    // ========== ③ 打印目标地址（HyperRAM）memcpy 前的内容 ==========
    printf("[DIAG] Target HyperRAM @%p BEFORE memcpy:\r\n", (void*)npu_weights_buffer);
    const uint64_t *dst_before_u64 = (const uint64_t*)npu_weights_buffer;
    for (int i = 0; i < 8; i++) {
        printf("  [%d] 0x%08X%08X\r\n", i,
               (unsigned)(dst_before_u64[i] >> 32),
               (unsigned)(dst_before_u64[i] & 0xFFFFFFFF));
    }

    // ========== ④ 执行拷贝 ==========
    memcpy(npu_weights_buffer,
           g_streaming_dprnn_int8_stateful_qdq_weights_array,
           weights_size);

    // ========== ⑤ Cache 维护 ==========
    SCB_CleanDCache_by_Addr((uint32_t*)npu_weights_buffer,
                            CACHE_ALIGN_SIZE(weights_size));
    __DSB();
    SCB_InvalidateDCache_by_Addr((uint32_t*)npu_weights_buffer,
                                 CACHE_ALIGN_SIZE(weights_size));
    __DSB();

    // ========== ⑥ 打印目标地址（HyperRAM）memcpy 后的内容 ==========
    printf("[DIAG] Target HyperRAM @%p AFTER memcpy:\r\n", (void*)npu_weights_buffer);
    const uint64_t *dst_after_u64 = (const uint64_t*)npu_weights_buffer;
    for (int i = 0; i < 8; i++) {
        printf("  [%d] 0x%08X%08X\r\n", i,
               (unsigned)(dst_after_u64[i] >> 32),
               (unsigned)(dst_after_u64[i] & 0xFFFFFFFF));
    }

    // ========== ⑦ 逐字对比前 8 个 64-bit 值 ==========
    int mismatch = 0;
    for (int i = 0; i < 8; i++) {
        if (src_u64[i] != dst_after_u64[i]) {
            printf("[FATAL] Mismatch at [%d]:\r\n", i);
            printf("  src=0x%08X%08X\r\n",
                   (unsigned)(src_u64[i] >> 32),
                   (unsigned)(src_u64[i] & 0xFFFFFFFF));
            printf("  dst=0x%08X%08X\r\n",
                   (unsigned)(dst_after_u64[i] >> 32),
                   (unsigned)(dst_after_u64[i] & 0xFFFFFFFF));
            mismatch = 1;
        }
    }
    if (!mismatch) {
        printf("[OK] First 8 qwords match perfectly!\r\n");
    }

    const stai_ptr weights_ptr = (stai_ptr)npu_weights_buffer;
    ret = stai_streaming_dprnn_int8_stateful_qdq_set_weights(network, &weights_ptr, 1);

    printf("[NPU_INIT] set_weights() returned %d\r\n", ret);
    if (ret != STAI_SUCCESS) { printf("Appli: Set weights fail\r\n"); while(1); }



    // 3.7 设置激活缓冲区
      memset(activations_buffer, 0, sizeof(activations_buffer));
      SCB_CleanDCache_by_Addr((uint32_t *)activations_buffer, CACHE_ALIGN_SIZE(sizeof(activations_buffer)));
      __DSB();


    stai_ptr act_ptrs[] = { (stai_ptr)activations_buffer };
    ret = stai_streaming_dprnn_int8_stateful_qdq_set_activations(network, act_ptrs, 1);
    printf("[NPU_INIT] set_activations() returned %d\r\n", ret);
    if (ret != STAI_SUCCESS) { printf("Appli: Set activations fail\r\n"); while(1); }

    // 3.6 设置输入 / 输出缓冲区
    stai_ptr inp_ptrs[] = { (stai_ptr)input_buffer };
    stai_ptr out_ptrs[] = { (stai_ptr)output1_buffer, (stai_ptr)output2_buffer };
    ret = stai_streaming_dprnn_int8_stateful_qdq_set_inputs(network, inp_ptrs, 1);
    printf("[NPU_INIT] set_inputs() returned %d\r\n", ret);
    ret = stai_streaming_dprnn_int8_stateful_qdq_set_outputs(network, out_ptrs, 2);
    printf("[NPU_INIT] set_outputs() returned %d\r\n", ret);

    if (ret != STAI_SUCCESS) { printf("Appli: Set IO fail\r\n"); while(1); }

    // ★★★ 关键诊断：解析 context 中的预分配 output 地址 ★★★
        printf("[NPU_CTX] Context dump after set_outputs (full 50 words):\r\n");
        for (int i = 0; i < 50; i++) {
            printf(" [%2d] 0x%08lX", i, ctx[i]);
            // 标记可能的地址
            if (ctx[i] >= 0x34000000 && ctx[i] < 0x34200000) printf(" <-- SRAM?");
            if (ctx[i] >= 0x90000000 && ctx[i] < 0x92000000) printf(" <-- HyperRAM?");
            printf("\r\n");
        }


    // 3.8 检查错误
    ret = stai_streaming_dprnn_int8_stateful_qdq_get_error(network);
    printf("[NPU_INIT] get_error() = %d (expect %d)\r\n", ret, STAI_SUCCESS);
    if (ret != STAI_SUCCESS) { printf("Appli: NPU Init error\r\n"); while(1); }

    printf("[DIAG] npu_weights_buffer addr: 0x%08X (expect 0x90000000)\r\n", (unsigned)npu_weights_buffer);
    printf("[DIAG] record_buffer addr:      0x%08X (expect 0x90000000)\r\n", (unsigned)record_buffer);
    printf("[DIAG] activations_buffer addr: 0x%08X (expect 0x90000000)\r\n", (unsigned)activations_buffer);

    es8388_init();
    HAL_Delay(200); // 加 200ms 稳定时间
    printf("Appli: ES8388 Codec Init OK\r\n");



    // ★★★ 打印 SAI 实际硬件采样率 ★★★
    // 前面已经定义了 sai_clk 和 current_mckdiv，直接复用
    uint32_t mclk = sai_clk / (current_mckdiv + 1);
    uint32_t actual_fs = mclk / 256;  // 假设 256fs 模式

    printf("\r\n=== SAI Clock Diagnostic ===\r\n");
    printf("SAICLK  = %lu Hz\r\n", sai_clk);
    printf("MCKDIV  = %lu\r\n", current_mckdiv);
    printf("MCLK    = %lu Hz\r\n", mclk);
    printf("FS      = %lu Hz (expected 8000)\r\n", actual_fs);
    printf("===========================\r\n");

       // ★ 一次性打开 ADDA，后续录音/播放不再开关
       es8388_adda_cfg(1, 1);          // DAC on, ADC on
       es8388_output_cfg(1, 1);        // 输出通路
       es8388_hpvol_set(33);
       es8388_spkvol_set(33);

       // ★★★ 新增：配置麦克风输入（只配一次，不在 start_recording 里重复）★★★
          es8388_input_cfg(0);            // 麦克风输入
          es8388_mic_gain(5);             // ← 降低增益：原来是 8，试试 3 或 4
          es8388_alc_ctrl(0, 0, 0);      // ← 关闭 ALC：原来是 (3,4,4)，关闭消除咔哒声
          es8388_sai_cfg(0, 3);           // 飞利浦 I2S, 16bit

       // 保持 Master 时钟运行（用最小数据量）
       SET_BIT(hsai_BlockA1.Instance->CR1, SAI_xCR1_SAIEN);
       static int16_t dummy_tx[8] = {0};
       HAL_SAI_Transmit_DMA(&hsai_BlockA1, (uint8_t*)dummy_tx, 8);
       HAL_Delay(10);

       printf("\r\n========== MEMORY MAP DIAGNOSTIC ==========\r\n");
       #define PRINT_BUF(name) \
           printf("  %-25s 0x%08X ~ 0x%08X (%7lu bytes)\r\n", \
                  #name, (unsigned)name, (unsigned)((uint8_t*)name + sizeof(name) - 1), sizeof(name))

       PRINT_BUF(activations_buffer);
       PRINT_BUF(npu_weights_buffer);
       PRINT_BUF(npu_input_buffer);
       PRINT_BUF(npu_output1_buffer);
       PRINT_BUF(npu_output2_buffer);
       PRINT_BUF(record_buffer);
       PRINT_BUF(mono_in_buffer);
       PRINT_BUF(out_spk1_buffer);
       PRINT_BUF(out_spk2_buffer);
       PRINT_BUF(ai_input);
       PRINT_BUF(ai_out1);
       PRINT_BUF(ai_out2);
       PRINT_BUF(curr_int_out1);
       PRINT_BUF(curr_int_out2);
       PRINT_BUF(prev_ov_spk1);
       PRINT_BUF(prev_ov_spk2);
       printf("============================================\r\n");


    printf("\r\n=== System Ready (8kHz Mono). Waiting for VAD... ===\r\n");
  /* USER CODE END 2 */

  /* Infinite loop */
  /* USER CODE BEGIN WHILE */
    while (1) {
      switch (system_state) {
        case STATE_IDLE:
            // 保留 80ms 防抖，防止噪声误触发 4s 录音
            static uint32_t vad_high_start_ms = 0;
            if (HAL_GPIO_ReadPin(VAD_PORT, VAD_PIN) == VAD_ACTIVE_STATE) {
                if (vad_high_start_ms == 0) vad_high_start_ms = HAL_GetTick();
                if (HAL_GetTick() - vad_high_start_ms >= 80) {
                    printf("VAD: Speech Detected, force 4s recording\r\n");
                    start_recording();
                    recording_start_ms = HAL_GetTick();
                    system_state = STATE_RECORDING;
                    vad_high_start_ms = 0;
                }
            } else {
                vad_high_start_ms = 0;
            }
            break;

        case STATE_RECORDING:
        {
            uint32_t elapsed = HAL_GetTick() - recording_start_ms;

            /* 实时更新样本数 */
            uint32_t remaining = __HAL_DMA_GET_COUNTER(&handle_GPDMA1_Channel2);
            recorded_samples = (MAX_RECORD_SAMPLES * 2 - remaining) / 2;

            /* 停止条件：缓冲区满，完全无视 VAD 状态 */
            if (recorded_samples >= MAX_RECORD_SAMPLES)
//            if (elapsed >= FORCE_RECORD_MS || recorded_samples >= MAX_RECORD_SAMPLES)
            {
                stop_recording();
                system_state = STATE_PROCESSING;
            }
            break;
        }

        case STATE_PROCESSING:
            printf("NPU Processing...\r\n");
            LED0(0);
            if (recorded_samples < 1000) {
                printf("Audio too short, skip.\r\n");
                system_state = STATE_IDLE;
                break;
            }

            uint32_t infer_start = HAL_GetTick();
            int proc_ret = ai_voice_process( mono_in_buffer, out_spk1_buffer, out_spk2_buffer, recorded_samples );
            uint32_t infer_ms = HAL_GetTick() - infer_start;

            LED0(1);
            if (proc_ret != 0) {
                printf("[TIME] NPU Inference FAILED after %lu ms\r\n", infer_ms);
                system_state = STATE_IDLE;
                break;
            }
            printf("[TIME] NPU Inference Done: %lu ms\r\n", infer_ms);
            printf("NPU Done. Playing SPK1...\r\n");
            start_playback(out_spk1_buffer, recorded_samples);
            system_state = STATE_PLAYING_SPK1;
            break;

        case STATE_PLAYING_SPK1:
            if (play_cplt == 1) {
                play_cplt = 0;
                printf("Playing SPK2...\r\n");
                start_playback(out_spk2_buffer, recorded_samples);
                system_state = STATE_PLAYING_SPK2;
            } else if (HAL_GetTick() - playback_start_ms > PLAYBACK_TIMEOUT_MS) {
                printf("SPK1 Playback timeout, force next\r\n");
                HAL_SAI_Abort(&hsai_BlockB1);
                hsai_BlockB1.State = HAL_SAI_STATE_READY;
                hsai_BlockB1.Lock = HAL_UNLOCKED;
                if (hsai_BlockB1.hdmarx) {
                    hsai_BlockB1.hdmarx->State = HAL_DMA_STATE_READY;
                    hsai_BlockB1.hdmarx->Lock = HAL_UNLOCKED;
                }
                play_cplt = 0;
                start_playback(out_spk2_buffer, recorded_samples);
                system_state = STATE_PLAYING_SPK2;
            }
            break;

        case STATE_PLAYING_SPK2:
            if (play_cplt == 1) {
                play_cplt = 0;
                printf("Playback Finished. Return to IDLE.\r\n");
                static int16_t dummy_tx[8] = {0};
                HAL_SAI_Transmit_DMA(&hsai_BlockA1, (uint8_t*)dummy_tx, 8);
                system_state = STATE_IDLE;  // 播放完毕，重新开始检测 VAD
            } else if (HAL_GetTick() - playback_start_ms > PLAYBACK_TIMEOUT_MS) {
                printf("SPK2 Playback timeout, return to idle\r\n");
                static int16_t dummy_tx[8] = {0};
                HAL_SAI_Transmit_DMA(&hsai_BlockA1, (uint8_t*)dummy_tx, 8);
                play_cplt = 0;
                system_state = STATE_IDLE;  // 播放超时，重新开始检测 VAD
            }
            break;
      }


    /* USER CODE END WHILE */

    /* USER CODE BEGIN 3 */
  }
  /* USER CODE END 3 */
}

/**
  * @brief CACHEAXI Initialization Function
  * @param None
  * @retval None
  */
static void MX_CACHEAXI_Init(void)
{

  /* USER CODE BEGIN CACHEAXI_Init 0 */

  /* USER CODE END CACHEAXI_Init 0 */

  /* USER CODE BEGIN CACHEAXI_Init 1 */

  /* USER CODE END CACHEAXI_Init 1 */
  hcacheaxi.Instance = CACHEAXI;
  if (HAL_CACHEAXI_Init(&hcacheaxi) != HAL_OK)
  {
    Error_Handler();
  }
  /* USER CODE BEGIN CACHEAXI_Init 2 */

  /* USER CODE END CACHEAXI_Init 2 */

}

/**
  * @brief GPDMA1 Initialization Function
  * @param None
  * @retval None
  */
static void MX_GPDMA1_Init(void)
{

  /* USER CODE BEGIN GPDMA1_Init 0 */

  /* USER CODE END GPDMA1_Init 0 */

  /* Peripheral clock enable */
  __HAL_RCC_GPDMA1_CLK_ENABLE();

  /* GPDMA1 interrupt Init */
    HAL_NVIC_SetPriority(GPDMA1_Channel1_IRQn, 0, 0);
    HAL_NVIC_EnableIRQ(GPDMA1_Channel1_IRQn);
    HAL_NVIC_SetPriority(GPDMA1_Channel2_IRQn, 0, 0);
    HAL_NVIC_EnableIRQ(GPDMA1_Channel2_IRQn);

  /* USER CODE BEGIN GPDMA1_Init 1 */

  /* USER CODE END GPDMA1_Init 1 */
  /* USER CODE BEGIN GPDMA1_Init 2 */

  /* USER CODE END GPDMA1_Init 2 */

}

/**
  * @brief I2C2 Initialization Function
  * @param None
  * @retval None
  */
static void MX_I2C2_Init(void)
{

  /* USER CODE BEGIN I2C2_Init 0 */

  /* USER CODE END I2C2_Init 0 */

  /* USER CODE BEGIN I2C2_Init 1 */

  /* USER CODE END I2C2_Init 1 */
  hi2c2.Instance = I2C2;
  hi2c2.Init.Timing = 0x30C0EDFF;
  hi2c2.Init.OwnAddress1 = 0;
  hi2c2.Init.AddressingMode = I2C_ADDRESSINGMODE_7BIT;
  hi2c2.Init.DualAddressMode = I2C_DUALADDRESS_DISABLE;
  hi2c2.Init.OwnAddress2 = 0;
  hi2c2.Init.OwnAddress2Masks = I2C_OA2_NOMASK;
  hi2c2.Init.GeneralCallMode = I2C_GENERALCALL_DISABLE;
  hi2c2.Init.NoStretchMode = I2C_NOSTRETCH_DISABLE;
  if (HAL_I2C_Init(&hi2c2) != HAL_OK)
  {
    Error_Handler();
  }

  /** Configure Analogue filter
  */
  if (HAL_I2CEx_ConfigAnalogFilter(&hi2c2, I2C_ANALOGFILTER_ENABLE) != HAL_OK)
  {
    Error_Handler();
  }

  /** Configure Digital filter
  */
  if (HAL_I2CEx_ConfigDigitalFilter(&hi2c2, 0) != HAL_OK)
  {
    Error_Handler();
  }
  /* USER CODE BEGIN I2C2_Init 2 */

  /* USER CODE END I2C2_Init 2 */

}

/**
  * @brief RAMCFG Initialization Function
  * @param None
  * @retval None
  */
static void MX_RAMCFG_Init(void)
{

  /* USER CODE BEGIN RAMCFG_Init 0 */

  /* USER CODE END RAMCFG_Init 0 */

  /* USER CODE BEGIN RAMCFG_Init 1 */

  /* USER CODE END RAMCFG_Init 1 */

  /** Initialize RAMCFG SRAM3
  */
  hramcfg_SRAM3.Instance = RAMCFG_SRAM3_AXI;
  if (HAL_RAMCFG_Init(&hramcfg_SRAM3) != HAL_OK)
  {
    Error_Handler();
  }

  /** Initialize RAMCFG SRAM4
  */
  hramcfg_SRAM4.Instance = RAMCFG_SRAM4_AXI;
  if (HAL_RAMCFG_Init(&hramcfg_SRAM4) != HAL_OK)
  {
    Error_Handler();
  }

  /** Initialize RAMCFG SRAM5
  */
  hramcfg_SRAM5.Instance = RAMCFG_SRAM5_AXI;
  if (HAL_RAMCFG_Init(&hramcfg_SRAM5) != HAL_OK)
  {
    Error_Handler();
  }

  /** Initialize RAMCFG SRAM6
  */
  hramcfg_SRAM6.Instance = RAMCFG_SRAM6_AXI;
  if (HAL_RAMCFG_Init(&hramcfg_SRAM6) != HAL_OK)
  {
    Error_Handler();
  }
  /* USER CODE BEGIN RAMCFG_Init 2 */

  /* USER CODE END RAMCFG_Init 2 */

}

/**
  * @brief RIF Initialization Function
  * @param None
  * @retval None
  */
void MX_RIF_Init(void)
{

  /* USER CODE BEGIN RIF_Init 0 */

  /* USER CODE END RIF_Init 0 */

  /* set all required IPs as secure privileged */
  __HAL_RCC_RIFSC_CLK_ENABLE();
  RIMC_MasterConfig_t RIMC_master = {0};
  RIMC_master.MasterCID = RIF_CID_1;
  RIMC_master.SecPriv = RIF_ATTRIBUTE_SEC | RIF_ATTRIBUTE_PRIV;

  /*RIMC configuration*/
  HAL_RIF_RIMC_ConfigMasterAttributes(RIF_MASTER_INDEX_NPU, &RIMC_master);

  /*RISUP configuration*/
  HAL_RIF_RISC_SetSlaveSecureAttributes(RIF_RISC_PERIPH_INDEX_SAI1 , RIF_ATTRIBUTE_SEC | RIF_ATTRIBUTE_PRIV);
  HAL_RIF_RISC_SetSlaveSecureAttributes(RIF_RISC_PERIPH_INDEX_I2C2 , RIF_ATTRIBUTE_SEC | RIF_ATTRIBUTE_PRIV);
  HAL_RIF_RISC_SetSlaveSecureAttributes(RIF_RISC_PERIPH_INDEX_USART1 , RIF_ATTRIBUTE_SEC | RIF_ATTRIBUTE_PRIV);
  HAL_RIF_RISC_SetSlaveSecureAttributes(RIF_RISC_PERIPH_INDEX_NPU , RIF_ATTRIBUTE_SEC | RIF_ATTRIBUTE_PRIV);

  /* RIF-Aware IPs Config */

  /* set up EXTI configuration */
  /* I2C2 wake-up line */
  HAL_EXTI_ConfigLineAttributes(23,EXTI_LINE_SEC|EXTI_LINE_PRIV);
  /* USART1 wake-up line */
  HAL_EXTI_ConfigLineAttributes(28,EXTI_LINE_SEC|EXTI_LINE_PRIV);

  /* set up PWR configuration */
  HAL_PWR_ConfigAttributes(PWR_ITEM_0,PWR_SEC_NPRIV);

  /* set up GPIO configuration */
  HAL_GPIO_ConfigPinAttributes(GPIOA,GPIO_PIN_3,GPIO_PIN_SEC|GPIO_PIN_NPRIV);
  HAL_GPIO_ConfigPinAttributes(GPIOB,GPIO_PIN_0,GPIO_PIN_SEC|GPIO_PIN_NPRIV);
  HAL_GPIO_ConfigPinAttributes(GPIOB,GPIO_PIN_2,GPIO_PIN_SEC|GPIO_PIN_NPRIV);
  HAL_GPIO_ConfigPinAttributes(GPIOC,GPIO_PIN_2,GPIO_PIN_SEC|GPIO_PIN_NPRIV);
  HAL_GPIO_ConfigPinAttributes(GPIOC,GPIO_PIN_6,GPIO_PIN_SEC|GPIO_PIN_NPRIV);
  HAL_GPIO_ConfigPinAttributes(GPIOC,GPIO_PIN_13,GPIO_PIN_SEC|GPIO_PIN_NPRIV);
  HAL_GPIO_ConfigPinAttributes(GPIOD,GPIO_PIN_1,GPIO_PIN_SEC|GPIO_PIN_NPRIV);
  HAL_GPIO_ConfigPinAttributes(GPIOD,GPIO_PIN_4,GPIO_PIN_SEC|GPIO_PIN_NPRIV);
  HAL_GPIO_ConfigPinAttributes(GPIOD,GPIO_PIN_14,GPIO_PIN_SEC|GPIO_PIN_NPRIV);
  HAL_GPIO_ConfigPinAttributes(GPIOE,GPIO_PIN_2,GPIO_PIN_SEC|GPIO_PIN_NPRIV);
  HAL_GPIO_ConfigPinAttributes(GPIOE,GPIO_PIN_3,GPIO_PIN_SEC|GPIO_PIN_NPRIV);
  HAL_GPIO_ConfigPinAttributes(GPIOE,GPIO_PIN_5,GPIO_PIN_SEC|GPIO_PIN_NPRIV);
  HAL_GPIO_ConfigPinAttributes(GPIOE,GPIO_PIN_6,GPIO_PIN_SEC|GPIO_PIN_NPRIV);
  HAL_GPIO_ConfigPinAttributes(GPIOE,GPIO_PIN_10,GPIO_PIN_SEC|GPIO_PIN_NPRIV);
  HAL_GPIO_ConfigPinAttributes(GPIOE,GPIO_PIN_13,GPIO_PIN_SEC|GPIO_PIN_NPRIV);
  HAL_GPIO_ConfigPinAttributes(GPIOE,GPIO_PIN_14,GPIO_PIN_SEC|GPIO_PIN_NPRIV);
  HAL_GPIO_ConfigPinAttributes(GPIOG,GPIO_PIN_4,GPIO_PIN_SEC|GPIO_PIN_NPRIV);
  HAL_GPIO_ConfigPinAttributes(GPIOG,GPIO_PIN_6,GPIO_PIN_SEC|GPIO_PIN_NPRIV);
  HAL_GPIO_ConfigPinAttributes(GPIOG,GPIO_PIN_10,GPIO_PIN_SEC|GPIO_PIN_NPRIV);
  HAL_GPIO_ConfigPinAttributes(GPIOG,GPIO_PIN_11,GPIO_PIN_SEC|GPIO_PIN_NPRIV);
  HAL_GPIO_ConfigPinAttributes(GPION,GPIO_PIN_0,GPIO_PIN_SEC|GPIO_PIN_NPRIV);
  HAL_GPIO_ConfigPinAttributes(GPION,GPIO_PIN_1,GPIO_PIN_SEC|GPIO_PIN_NPRIV);
  HAL_GPIO_ConfigPinAttributes(GPION,GPIO_PIN_2,GPIO_PIN_SEC|GPIO_PIN_NPRIV);
  HAL_GPIO_ConfigPinAttributes(GPION,GPIO_PIN_3,GPIO_PIN_SEC|GPIO_PIN_NPRIV);
  HAL_GPIO_ConfigPinAttributes(GPION,GPIO_PIN_4,GPIO_PIN_SEC|GPIO_PIN_NPRIV);
  HAL_GPIO_ConfigPinAttributes(GPION,GPIO_PIN_5,GPIO_PIN_SEC|GPIO_PIN_NPRIV);
  HAL_GPIO_ConfigPinAttributes(GPION,GPIO_PIN_6,GPIO_PIN_SEC|GPIO_PIN_NPRIV);
  HAL_GPIO_ConfigPinAttributes(GPION,GPIO_PIN_8,GPIO_PIN_SEC|GPIO_PIN_NPRIV);
  HAL_GPIO_ConfigPinAttributes(GPION,GPIO_PIN_9,GPIO_PIN_SEC|GPIO_PIN_NPRIV);
  HAL_GPIO_ConfigPinAttributes(GPION,GPIO_PIN_10,GPIO_PIN_SEC|GPIO_PIN_NPRIV);
  HAL_GPIO_ConfigPinAttributes(GPION,GPIO_PIN_11,GPIO_PIN_SEC|GPIO_PIN_NPRIV);
  HAL_GPIO_ConfigPinAttributes(GPIOO,GPIO_PIN_0,GPIO_PIN_SEC|GPIO_PIN_NPRIV);
  HAL_GPIO_ConfigPinAttributes(GPIOO,GPIO_PIN_2,GPIO_PIN_SEC|GPIO_PIN_NPRIV);
  HAL_GPIO_ConfigPinAttributes(GPIOO,GPIO_PIN_4,GPIO_PIN_SEC|GPIO_PIN_NPRIV);
  HAL_GPIO_ConfigPinAttributes(GPIOO,GPIO_PIN_5,GPIO_PIN_SEC|GPIO_PIN_NPRIV);
  HAL_GPIO_ConfigPinAttributes(GPIOP,GPIO_PIN_0,GPIO_PIN_SEC|GPIO_PIN_NPRIV);
  HAL_GPIO_ConfigPinAttributes(GPIOP,GPIO_PIN_1,GPIO_PIN_SEC|GPIO_PIN_NPRIV);
  HAL_GPIO_ConfigPinAttributes(GPIOP,GPIO_PIN_2,GPIO_PIN_SEC|GPIO_PIN_NPRIV);
  HAL_GPIO_ConfigPinAttributes(GPIOP,GPIO_PIN_3,GPIO_PIN_SEC|GPIO_PIN_NPRIV);
  HAL_GPIO_ConfigPinAttributes(GPIOP,GPIO_PIN_4,GPIO_PIN_SEC|GPIO_PIN_NPRIV);
  HAL_GPIO_ConfigPinAttributes(GPIOP,GPIO_PIN_5,GPIO_PIN_SEC|GPIO_PIN_NPRIV);
  HAL_GPIO_ConfigPinAttributes(GPIOP,GPIO_PIN_6,GPIO_PIN_SEC|GPIO_PIN_NPRIV);
  HAL_GPIO_ConfigPinAttributes(GPIOP,GPIO_PIN_7,GPIO_PIN_SEC|GPIO_PIN_NPRIV);

  /* USER CODE BEGIN RIF_Init 1 */

  /* USER CODE END RIF_Init 1 */
  /* USER CODE BEGIN RIF_Init 2 */
  // 1. 开启 RISAF 时钟
  __HAL_RCC_RISAF_CLK_ENABLE();

  // 2. 配置 RISAF Region 1，显式授予 CID0 和 CID1 读写权限
  RISAF_BaseRegionConfig_t risaf_cfg = {0};
  risaf_cfg.Filtering      = RISAF_FILTER_ENABLE;
  risaf_cfg.Secure         = RIF_ATTRIBUTE_SEC;
  risaf_cfg.PrivWhitelist  = RIF_CID_0 | RIF_CID_1;
  risaf_cfg.ReadWhitelist  = RIF_CID_0 | RIF_CID_1;
  risaf_cfg.WriteWhitelist = RIF_CID_0 | RIF_CID_1;

  // 2.1 内部 SRAM (RISAF2) - 2MB
  risaf_cfg.StartAddress = 0x34000000UL;
  risaf_cfg.EndAddress   = 0x341FFFFFUL;
  HAL_RIF_RISAF_ConfigBaseRegion(RISAF2, RISAF_REGION_1, &risaf_cfg);

  // 2.2 HyperRAM (RISAF11) - 32MB (注意：绝不能超过 0x91FFFFFF)
  risaf_cfg.StartAddress = 0x90000000UL;
  risaf_cfg.EndAddress   = 0x91FFFFFFUL;
  HAL_RIF_RISAF_ConfigBaseRegion(RISAF11, RISAF_REGION_1, &risaf_cfg);

  // 2.3 Flash (RISAF12) - 32MB (权重在这里，必须放行)
  risaf_cfg.StartAddress = 0x70000000UL;
  risaf_cfg.EndAddress   = 0x71FFFFFFUL;
  HAL_RIF_RISAF_ConfigBaseRegion(RISAF12, RISAF_REGION_1, &risaf_cfg);

  // 3. 使能 Region 1 (高优先级覆盖默认规则)
  RISAF2->REG[1].CFGR  |= 1U;
  RISAF11->REG[1].CFGR |= 1U;
  RISAF12->REG[1].CFGR |= 1U;

  // 4. 外设控制器放行 (保留你原来的代码)
  HAL_RIF_RISC_SetSlaveSecureAttributes(RIF_RISC_PERIPH_INDEX_XSPI1, RIF_ATTRIBUTE_SEC | RIF_ATTRIBUTE_PRIV);
  HAL_RIF_RISC_SetSlaveSecureAttributes(RIF_RISC_PERIPH_INDEX_XSPI2, RIF_ATTRIBUTE_SEC | RIF_ATTRIBUTE_PRIV);
  HAL_RIF_RISC_SetSlaveSecureAttributes(RIF_RCC_PERIPH_INDEX_GPDMA1, RIF_ATTRIBUTE_SEC | RIF_ATTRIBUTE_PRIV);
  /* USER CODE END RIF_Init 2 */

}

/**
  * @brief SAI1 Initialization Function
  * @param None
  * @retval None
  */
static void MX_SAI1_Init(void)
{

  /* USER CODE BEGIN SAI1_Init 0 */

  /* USER CODE END SAI1_Init 0 */

  /* USER CODE BEGIN SAI1_Init 1 */
//	hsai_BlockA1.Init.AudioFrequency = SAI_AUDIO_FREQUENCY_8K;

	//  // ★★★ 核心修改1：必须使用 MCKDIV 模式，HAL 才不会覆盖你的分频值 ★★★
	//  hsai_BlockA1.Init.AudioFrequency = SAI_AUDIO_FREQUENCY_MCKDIV;
	//  // ★★★ 核心修改2：手动设置分频系数为 31 (分频 32) ★★★
	//  hsai_BlockA1.Init.Mckdiv = 31;

	//  hsai_BlockB1.FrameInit.FrameLength = 32;
	//   hsai_BlockB1.FrameInit.ActiveFrameLength = 16;
	//   hsai_BlockB1.FrameInit.FSDefinition = SAI_FS_CHANNEL_IDENTIFICATION;
	//   hsai_BlockB1.FrameInit.FSPolarity = SAI_FS_ACTIVE_LOW;
	//   hsai_BlockB1.FrameInit.FSOffset = SAI_FS_BEFOREFIRSTBIT;
  /* USER CODE END SAI1_Init 1 */
  hsai_BlockB1.Instance = SAI1_Block_B;
  hsai_BlockB1.Init.Protocol = SAI_FREE_PROTOCOL;
  hsai_BlockB1.Init.AudioMode = SAI_MODESLAVE_RX;
  hsai_BlockB1.Init.DataSize = SAI_DATASIZE_16;
  hsai_BlockB1.Init.FirstBit = SAI_FIRSTBIT_MSB;
  hsai_BlockB1.Init.ClockStrobing = SAI_CLOCKSTROBING_FALLINGEDGE;
  hsai_BlockB1.Init.Synchro = SAI_SYNCHRONOUS;
  hsai_BlockB1.Init.OutputDrive = SAI_OUTPUTDRIVE_ENABLE;
  hsai_BlockB1.Init.NoDivider = SAI_MASTERDIVIDER_ENABLE;
  hsai_BlockB1.Init.FIFOThreshold = SAI_FIFOTHRESHOLD_1QF;
  hsai_BlockB1.Init.SynchroExt = SAI_SYNCEXT_DISABLE;
  hsai_BlockB1.Init.MckOutput = SAI_MCK_OUTPUT_ENABLE;
  hsai_BlockB1.Init.MonoStereoMode = SAI_STEREOMODE;
  hsai_BlockB1.Init.CompandingMode = SAI_NOCOMPANDING;
  hsai_BlockB1.Init.TriState = SAI_OUTPUT_NOTRELEASED;
  hsai_BlockB1.Init.PdmInit.Activation = DISABLE;
  hsai_BlockB1.Init.PdmInit.MicPairsNbr = 1;
  hsai_BlockB1.Init.PdmInit.ClockEnable = SAI_PDM_CLOCK1_ENABLE;
  hsai_BlockB1.FrameInit.FrameLength = 32;
  hsai_BlockB1.FrameInit.ActiveFrameLength = 16;
  hsai_BlockB1.FrameInit.FSDefinition = SAI_FS_CHANNEL_IDENTIFICATION;
  hsai_BlockB1.FrameInit.FSPolarity = SAI_FS_ACTIVE_LOW;
  hsai_BlockB1.FrameInit.FSOffset = SAI_FS_BEFOREFIRSTBIT;
  hsai_BlockB1.SlotInit.FirstBitOffset = 0;
  hsai_BlockB1.SlotInit.SlotSize = SAI_SLOTSIZE_DATASIZE;
  hsai_BlockB1.SlotInit.SlotNumber = 2;
  hsai_BlockB1.SlotInit.SlotActive = 0x00000000;
  if (HAL_SAI_Init(&hsai_BlockB1) != HAL_OK)
  {
    Error_Handler();
  }
  hsai_BlockA1.Instance = SAI1_Block_A;
  hsai_BlockA1.Init.AudioMode = SAI_MODEMASTER_TX;
  hsai_BlockA1.Init.Synchro = SAI_ASYNCHRONOUS;
  hsai_BlockA1.Init.OutputDrive = SAI_OUTPUTDRIVE_ENABLE;
  hsai_BlockA1.Init.NoDivider = SAI_MASTERDIVIDER_ENABLE;
  hsai_BlockA1.Init.FIFOThreshold = SAI_FIFOTHRESHOLD_1QF;
  hsai_BlockA1.Init.AudioFrequency = SAI_AUDIO_FREQUENCY_8K;
  hsai_BlockA1.Init.SynchroExt = SAI_SYNCEXT_DISABLE;
  hsai_BlockA1.Init.MckOutput = SAI_MCK_OUTPUT_ENABLE;
  hsai_BlockA1.Init.MonoStereoMode = SAI_STEREOMODE;
  hsai_BlockA1.Init.CompandingMode = SAI_NOCOMPANDING;
  hsai_BlockA1.Init.TriState = SAI_OUTPUT_NOTRELEASED;
  if (HAL_SAI_InitProtocol(&hsai_BlockA1, SAI_I2S_STANDARD, SAI_PROTOCOL_DATASIZE_16BIT, 2) != HAL_OK)
  {
    Error_Handler();
  }
  /* USER CODE BEGIN SAI1_Init 2 */

  // ★★★ 修复：杀掉 CubeMX 生成的错误配置，强制用标准 I2S 协议重新初始化 ★★★
  HAL_SAI_DeInit(&hsai_BlockA1);
  HAL_SAI_DeInit(&hsai_BlockB1);

  // Block A: Master TX (播放)
  if (HAL_SAI_InitProtocol(&hsai_BlockA1, SAI_I2S_STANDARD, SAI_PROTOCOL_DATASIZE_16BIT, 2) != HAL_OK)
  {
    Error_Handler();
  }
  // Block B: Slave RX (录音)
  if (HAL_SAI_InitProtocol(&hsai_BlockB1, SAI_I2S_STANDARD, SAI_PROTOCOL_DATASIZE_16BIT, 2) != HAL_OK)
  {
    Error_Handler();
  }

  /* USER CODE END SAI1_Init 2 */

}

/**
  * @brief USART1 Initialization Function
  * @param None
  * @retval None
  */
static void MX_USART1_UART_Init(void)
{

  /* USER CODE BEGIN USART1_Init 0 */

  /* USER CODE END USART1_Init 0 */

  /* USER CODE BEGIN USART1_Init 1 */

  /* USER CODE END USART1_Init 1 */
  huart1.Instance = USART1;
  huart1.Init.BaudRate = 115200;
  huart1.Init.WordLength = UART_WORDLENGTH_8B;
  huart1.Init.StopBits = UART_STOPBITS_1;
  huart1.Init.Parity = UART_PARITY_NONE;
  huart1.Init.Mode = UART_MODE_TX_RX;
  huart1.Init.HwFlowCtl = UART_HWCONTROL_NONE;
  huart1.Init.OverSampling = UART_OVERSAMPLING_16;
  huart1.Init.OneBitSampling = UART_ONE_BIT_SAMPLE_DISABLE;
  huart1.Init.ClockPrescaler = UART_PRESCALER_DIV1;
  huart1.AdvancedInit.AdvFeatureInit = UART_ADVFEATURE_NO_INIT;
  if (HAL_UART_Init(&huart1) != HAL_OK)
  {
    Error_Handler();
  }
  if (HAL_UARTEx_SetTxFifoThreshold(&huart1, UART_TXFIFO_THRESHOLD_1_8) != HAL_OK)
  {
    Error_Handler();
  }
  if (HAL_UARTEx_SetRxFifoThreshold(&huart1, UART_RXFIFO_THRESHOLD_1_8) != HAL_OK)
  {
    Error_Handler();
  }
  if (HAL_UARTEx_DisableFifoMode(&huart1) != HAL_OK)
  {
    Error_Handler();
  }
  /* USER CODE BEGIN USART1_Init 2 */

  /* USER CODE END USART1_Init 2 */

}

/**
  * @brief XSPI1 Initialization Function
  * @param None
  * @retval None
  */
static void MX_XSPI1_Init(void)
{

  /* USER CODE BEGIN XSPI1_Init 0 */

  /* USER CODE END XSPI1_Init 0 */

  XSPIM_CfgTypeDef sXspiManagerCfg = {0};
  XSPI_HyperbusCfgTypeDef sHyperBusCfg = {0};

  /* USER CODE BEGIN XSPI1_Init 1 */

  /* USER CODE END XSPI1_Init 1 */
  /* XSPI1 parameter configuration*/
  hxspi1.Instance = XSPI1;
  hxspi1.Init.FifoThresholdByte = 4;
  hxspi1.Init.MemoryMode = HAL_XSPI_SINGLE_MEM;
  hxspi1.Init.MemoryType = HAL_XSPI_MEMTYPE_HYPERBUS;
  hxspi1.Init.MemorySize = HAL_XSPI_SIZE_256MB;
  hxspi1.Init.ChipSelectHighTimeCycle = 2;
  hxspi1.Init.FreeRunningClock = HAL_XSPI_FREERUNCLK_DISABLE;
  hxspi1.Init.ClockMode = HAL_XSPI_CLOCK_MODE_0;
  hxspi1.Init.WrapSize = HAL_XSPI_WRAP_32_BYTES;
  hxspi1.Init.ClockPrescaler = 1 - 1;
  hxspi1.Init.SampleShifting = HAL_XSPI_SAMPLE_SHIFT_NONE;
  hxspi1.Init.DelayHoldQuarterCycle = HAL_XSPI_DHQC_DISABLE;
  hxspi1.Init.ChipSelectBoundary = HAL_XSPI_BONDARYOF_NONE;
  hxspi1.Init.MaxTran = 0;
  hxspi1.Init.Refresh = 0;
  hxspi1.Init.MemorySelect = HAL_XSPI_CSSEL_NCS1;
  if (HAL_XSPI_Init(&hxspi1) != HAL_OK)
  {
    Error_Handler();
  }
  sXspiManagerCfg.nCSOverride = HAL_XSPI_CSSEL_OVR_NCS1;
  sXspiManagerCfg.IOPort = HAL_XSPIM_IOPORT_1;
  sXspiManagerCfg.Req2AckTime = 1;
  if (HAL_XSPIM_Config(&hxspi1, &sXspiManagerCfg, HAL_XSPI_TIMEOUT_DEFAULT_VALUE) != HAL_OK)
  {
    Error_Handler();
  }
  sHyperBusCfg.RWRecoveryTimeCycle = 7;
  sHyperBusCfg.AccessTimeCycle = 7;
  sHyperBusCfg.WriteZeroLatency = HAL_XSPI_LATENCY_ON_WRITE;
  sHyperBusCfg.LatencyMode = HAL_XSPI_FIXED_LATENCY;
  if (HAL_XSPI_HyperbusCfg(&hxspi1, &sHyperBusCfg, HAL_XSPI_TIMEOUT_DEFAULT_VALUE) != HAL_OK)
  {
    Error_Handler();
  }
  /* USER CODE BEGIN XSPI1_Init 2 */

  /* USER CODE END XSPI1_Init 2 */

}

/**
  * @brief XSPI2 Initialization Function
  * @param None
  * @retval None
  */
void MX_XSPI2_Init(void)
{

  /* USER CODE BEGIN XSPI2_Init 0 */

  /* USER CODE END XSPI2_Init 0 */

  XSPIM_CfgTypeDef sXspiManagerCfg = {0};

  /* USER CODE BEGIN XSPI2_Init 1 */

  /* USER CODE END XSPI2_Init 1 */
  /* XSPI2 parameter configuration*/
  hxspi2.Instance = XSPI2;
  hxspi2.Init.FifoThresholdByte = 4;
  hxspi2.Init.MemoryMode = HAL_XSPI_SINGLE_MEM;
  hxspi2.Init.MemoryType = HAL_XSPI_MEMTYPE_MACRONIX;
  hxspi2.Init.MemorySize = HAL_XSPI_SIZE_256MB;
  hxspi2.Init.ChipSelectHighTimeCycle = 1;
  hxspi2.Init.FreeRunningClock = HAL_XSPI_FREERUNCLK_DISABLE;
  hxspi2.Init.ClockMode = HAL_XSPI_CLOCK_MODE_0;
  hxspi2.Init.WrapSize = HAL_XSPI_WRAP_NOT_SUPPORTED;
  hxspi2.Init.ClockPrescaler = 1 - 1;
  hxspi2.Init.SampleShifting = HAL_XSPI_SAMPLE_SHIFT_NONE;
  hxspi2.Init.DelayHoldQuarterCycle = HAL_XSPI_DHQC_DISABLE;
  hxspi2.Init.ChipSelectBoundary = HAL_XSPI_BONDARYOF_NONE;
  hxspi2.Init.MaxTran = 0;
  hxspi2.Init.Refresh = 0;
  hxspi2.Init.MemorySelect = HAL_XSPI_CSSEL_NCS1;
  if (HAL_XSPI_Init(&hxspi2) != HAL_OK)
  {
    Error_Handler();
  }
  sXspiManagerCfg.nCSOverride = HAL_XSPI_CSSEL_OVR_NCS1;
  sXspiManagerCfg.IOPort = HAL_XSPIM_IOPORT_2;
  sXspiManagerCfg.Req2AckTime = 1;
  if (HAL_XSPIM_Config(&hxspi2, &sXspiManagerCfg, HAL_XSPI_TIMEOUT_DEFAULT_VALUE) != HAL_OK)
  {
    Error_Handler();
  }
  /* USER CODE BEGIN XSPI2_Init 2 */

  /* USER CODE END XSPI2_Init 2 */

}

/**
  * @brief GPIO Initialization Function
  * @param None
  * @retval None
  */
static void MX_GPIO_Init(void)
{
  GPIO_InitTypeDef GPIO_InitStruct = {0};
/* USER CODE BEGIN MX_GPIO_Init_1 */

/* USER CODE END MX_GPIO_Init_1 */

  /* GPIO Ports Clock Enable */
  __HAL_RCC_GPIOE_CLK_ENABLE();
  __HAL_RCC_GPIOD_CLK_ENABLE();
  __HAL_RCC_GPIOC_CLK_ENABLE();
  __HAL_RCC_GPIOB_CLK_ENABLE();
  __HAL_RCC_GPIOP_CLK_ENABLE();
  __HAL_RCC_GPIOO_CLK_ENABLE();
  __HAL_RCC_GPIOG_CLK_ENABLE();
  __HAL_RCC_GPION_CLK_ENABLE();
  __HAL_RCC_GPIOA_CLK_ENABLE();

  /*Configure GPIO pin Output Level */
  HAL_GPIO_WritePin(GPIOE, GPIO_PIN_13|GPIO_PIN_14|GPIO_PIN_10, GPIO_PIN_SET);

  /*Configure GPIO pin Output Level */
  HAL_GPIO_WritePin(GPIOG, GPIO_PIN_6|GPIO_PIN_4, GPIO_PIN_RESET);

  /*Configure GPIO pin Output Level */
  HAL_GPIO_WritePin(GPIOA, GPIO_PIN_3, GPIO_PIN_RESET);

  /*Configure GPIO pin Output Level */
  HAL_GPIO_WritePin(GPIOG, GPIO_PIN_10, GPIO_PIN_SET);

  /*Configure GPIO pin : PE13 */
  GPIO_InitStruct.Pin = GPIO_PIN_13;
  GPIO_InitStruct.Mode = GPIO_MODE_OUTPUT_PP;
  GPIO_InitStruct.Pull = GPIO_PULLUP;
  GPIO_InitStruct.Speed = GPIO_SPEED_FREQ_VERY_HIGH;
  HAL_GPIO_Init(GPIOE, &GPIO_InitStruct);

  /*Configure GPIO pin : PD1 */
  GPIO_InitStruct.Pin = GPIO_PIN_1;
  GPIO_InitStruct.Mode = GPIO_MODE_INPUT;
  GPIO_InitStruct.Pull = GPIO_PULLUP;
  HAL_GPIO_Init(GPIOD, &GPIO_InitStruct);

  /*Configure GPIO pin : PC6 */
  GPIO_InitStruct.Pin = GPIO_PIN_6;
  GPIO_InitStruct.Mode = GPIO_MODE_INPUT;
  GPIO_InitStruct.Pull = GPIO_PULLUP;
  HAL_GPIO_Init(GPIOC, &GPIO_InitStruct);

  /*Configure GPIO pin : PE14 */
  GPIO_InitStruct.Pin = GPIO_PIN_14;
  GPIO_InitStruct.Mode = GPIO_MODE_OUTPUT_OD;
  GPIO_InitStruct.Pull = GPIO_PULLUP;
  GPIO_InitStruct.Speed = GPIO_SPEED_FREQ_VERY_HIGH;
  HAL_GPIO_Init(GPIOE, &GPIO_InitStruct);

  /*Configure GPIO pin : PE10 */
  GPIO_InitStruct.Pin = GPIO_PIN_10;
  GPIO_InitStruct.Mode = GPIO_MODE_OUTPUT_PP;
  GPIO_InitStruct.Pull = GPIO_PULLDOWN;
  GPIO_InitStruct.Speed = GPIO_SPEED_FREQ_VERY_HIGH;
  HAL_GPIO_Init(GPIOE, &GPIO_InitStruct);

  /*Configure GPIO pin : PC13 */
  GPIO_InitStruct.Pin = GPIO_PIN_13;
  GPIO_InitStruct.Mode = GPIO_MODE_INPUT;
  GPIO_InitStruct.Pull = GPIO_PULLDOWN;
  HAL_GPIO_Init(GPIOC, &GPIO_InitStruct);

  /*Configure GPIO pins : PG6 PG4 */
  GPIO_InitStruct.Pin = GPIO_PIN_6|GPIO_PIN_4;
  GPIO_InitStruct.Mode = GPIO_MODE_OUTPUT_PP;
  GPIO_InitStruct.Pull = GPIO_PULLUP;
  GPIO_InitStruct.Speed = GPIO_SPEED_FREQ_VERY_HIGH;
  HAL_GPIO_Init(GPIOG, &GPIO_InitStruct);

  /*Configure GPIO pin : PA3 */
  GPIO_InitStruct.Pin = GPIO_PIN_3;
  GPIO_InitStruct.Mode = GPIO_MODE_OUTPUT_PP;
  GPIO_InitStruct.Pull = GPIO_PULLUP;
  GPIO_InitStruct.Speed = GPIO_SPEED_FREQ_VERY_HIGH;
  HAL_GPIO_Init(GPIOA, &GPIO_InitStruct);

  /*Configure GPIO pin : PG10 */
  GPIO_InitStruct.Pin = GPIO_PIN_10;
  GPIO_InitStruct.Mode = GPIO_MODE_OUTPUT_PP;
  GPIO_InitStruct.Pull = GPIO_PULLDOWN;
  GPIO_InitStruct.Speed = GPIO_SPEED_FREQ_VERY_HIGH;
  HAL_GPIO_Init(GPIOG, &GPIO_InitStruct);

  /*Configure GPIO pin : PG11 */
  GPIO_InitStruct.Pin = GPIO_PIN_11;
  GPIO_InitStruct.Mode = GPIO_MODE_INPUT;
  GPIO_InitStruct.Pull = GPIO_PULLUP;
  HAL_GPIO_Init(GPIOG, &GPIO_InitStruct);

/* USER CODE BEGIN MX_GPIO_Init_2 */

/* USER CODE END MX_GPIO_Init_2 */
}

/* USER CODE BEGIN 4 */
static void MPU_Config_HyperRAM_NoCache(void)
{
    MPU_Region_InitTypeDef MPU_InitStruct = {0};
    HAL_MPU_Disable();

    // ★ STM32N6 (ARMv8-M) 核心修改：使用 MAIR 寄存器配置内存属性
    MPU->MAIR0 = (MPU->MAIR0 & ~(0xFFUL << (0 * 8))) | ((uint32_t)0x44 << (0 * 8));

    MPU_InitStruct.Enable = MPU_REGION_ENABLE;
    MPU_InitStruct.Number = MPU_REGION_NUMBER0;
    MPU_InitStruct.BaseAddress = 0x90000000;
    MPU_InitStruct.LimitAddress = 0x92000000;
    MPU_InitStruct.AttributesIndex = 0;
    MPU_InitStruct.AccessPermission = MPU_REGION_ALL_RW;
    MPU_InitStruct.DisableExec = MPU_INSTRUCTION_ACCESS_DISABLE;
    MPU_InitStruct.IsShareable = 3;
    HAL_MPU_ConfigRegion(&MPU_InitStruct);

    HAL_MPU_Enable(MPU_HFNMI_PRIVDEF);
}

//static void MPU_Config_HyperRAM_Cacheable(void)
//{
//    MPU_Region_InitTypeDef MPU_InitStruct = {0};
//    HAL_MPU_Disable();
//
//    MPU->MAIR0 = (MPU->MAIR0 & ~(0xFFUL << (0 * 8))) | ((uint32_t)0xFF << (0 * 8));
//
//    MPU_InitStruct.Enable = MPU_REGION_ENABLE;
//    MPU_InitStruct.Number = MPU_REGION_NUMBER0;
//    MPU_InitStruct.BaseAddress = 0x90000000;
//    MPU_InitStruct.LimitAddress = 0x92000000;
//    MPU_InitStruct.AttributesIndex = 0;
//    MPU_InitStruct.AccessPermission = MPU_REGION_ALL_RW;
//    MPU_InitStruct.DisableExec = MPU_INSTRUCTION_ACCESS_DISABLE;
//    MPU_InitStruct.IsShareable = 0;
//    HAL_MPU_ConfigRegion(&MPU_InitStruct);
//
//    HAL_MPU_Enable(MPU_HFNMI_PRIVDEF);
//}

static void MPU_Config_HyperRAM_Cacheable(void)
{
  MPU_Region_InitTypeDef MPU_InitStruct = {0};
  HAL_MPU_Disable();

  // 配置 MAIR0 属性 0：Write-Back Cacheable, Read/Write Allocate
  MPU->MAIR0 = (MPU->MAIR0 & ~(0xFFUL << (0 * 8))) | ((uint32_t)0xFF << (0 * 8));

  MPU_InitStruct.Enable = MPU_REGION_ENABLE;
  MPU_InitStruct.Number = MPU_REGION_NUMBER0;
  MPU_InitStruct.BaseAddress = 0x90000000;               // 匹配链接脚本 EXTRAM 起始
  MPU_InitStruct.LimitAddress = 0x90000000 + 32 * 1024 * 1024; // 匹配链接脚本 32MB 长度
  MPU_InitStruct.AttributesIndex = 0;                     // 使用上面配置的 MAIR0 属性 0
  MPU_InitStruct.AccessPermission = MPU_REGION_ALL_RW;
  MPU_InitStruct.DisableExec = MPU_INSTRUCTION_ACCESS_DISABLE;
  MPU_InitStruct.IsShareable = 0;                         // 必须为0，CACHEAXI 硬件一致性才能生效
  HAL_MPU_ConfigRegion(&MPU_InitStruct);

  HAL_MPU_Enable(MPU_HFNMI_PRIVDEF);
}



static void npu_system_config(void)
{
    __HAL_RCC_NPU_CLK_ENABLE();
    __HAL_RCC_NPU_FORCE_RESET();
    __HAL_RCC_NPU_RELEASE_RESET();

    // ★★★ 强制修复 NPU 时钟：写入 0 代表 1 分频 (不分频) ★★★
      // IC6: PLL2 (1000MHz) / 1 = 1000 MHz
      MODIFY_REG(RCC->IC6CFGR, 0xF << 28, 0x0 << 28);
      LL_RCC_IC6_Enable();

      // IC11: PLL3 (800MHz) / 1 = 800 MHz
      MODIFY_REG(RCC->IC11CFGR, 0xF << 28, 0x0 << 28);
      LL_RCC_IC11_Enable();

    __HAL_RCC_IAC_CLK_ENABLE();
    __HAL_RCC_IAC_FORCE_RESET();
    __HAL_RCC_IAC_RELEASE_RESET();

    npu_cache_init();
    npu_cache_enable();

    // 保留防休眠配置
    LL_BUS_EnableClockLowPower(~0);
    LL_MEM_EnableClockLowPower(~0);
    LL_AHB1_GRP1_EnableClockLowPower(~0);
    LL_AHB2_GRP1_EnableClockLowPower(~0);
    LL_AHB3_GRP1_EnableClockLowPower(~0);
    LL_AHB4_GRP1_EnableClockLowPower(~0);
    LL_AHB5_GRP1_EnableClockLowPower(~0);  // NPU 所在总线
    LL_APB1_GRP1_EnableClockLowPower(~0);
    LL_APB1_GRP2_EnableClockLowPower(~0);
    LL_APB2_GRP1_EnableClockLowPower(~0);
    LL_APB4_GRP1_EnableClockLowPower(~0);
    LL_APB4_GRP2_EnableClockLowPower(~0);
    LL_APB5_GRP1_EnableClockLowPower(~0);
    LL_MISC_EnableClockLowPower(~0);
}

// ==================== 1. start_recording ====================
static void start_recording(void)
{
    recorded_samples = 0;
    rec_dwt_start = DWT->CYCCNT;  // ★ 记录开始时的 DWT 周期数

    // 只停 Block B，不动 Block A（Master 时钟保持）
    HAL_SAI_Abort(&hsai_BlockB1);
    hsai_BlockB1.State = HAL_SAI_STATE_READY;
    hsai_BlockB1.Lock = HAL_UNLOCKED;
    if (hsai_BlockB1.hdmarx) {
        hsai_BlockB1.hdmarx->State = HAL_DMA_STATE_READY;
        hsai_BlockB1.hdmarx->Lock = HAL_UNLOCKED;
        hsai_BlockB1.hdmarx->ErrorCode = HAL_DMA_ERROR_NONE;
    }

    // ★★★ 诊断 DMA 配置 ★★★
    // ★★★ 诊断 DMA 配置 ★★★
    DMA_Channel_TypeDef *dma_ch = handle_GPDMA1_Channel2.Instance;
    uint32_t ccr = dma_ch->CCR;
    printf("[REC] DMA CCR=0x%08lX, NDTR=%lu\r\n", ccr, __HAL_DMA_GET_COUNTER(&handle_GPDMA1_Channel2));


    HAL_StatusTypeDef rx_ret = HAL_SAI_Receive_DMA(&hsai_BlockB1, (uint8_t*)record_buffer, MAX_RECORD_SAMPLES * 2);
    if (rx_ret == HAL_OK) {
        uint32_t ndtr = __HAL_DMA_GET_COUNTER(&handle_GPDMA1_Channel2);
        printf("[REC] RX DMA started, NDTR=%lu (expect %lu)\r\n", ndtr, (uint32_t)(MAX_RECORD_SAMPLES * 2));
    } else {
        printf("[REC] RX DMA start FAILED: %d\r\n", rx_ret);
    }
}
// ==================== 3. start_playback ====================


static void start_playback(int16_t *buffer, uint32_t size)
{
    play_cplt = 0;
    playback_start_ms = HAL_GetTick();

    // 只停 Block B（保险），绝不中断 Block A Master 时钟
    HAL_SAI_Abort(&hsai_BlockB1);

    // 重置 Block A 句柄状态（不碰 SAI 外设寄存器）
    hsai_BlockA1.State = HAL_SAI_STATE_READY;
    hsai_BlockA1.Lock = HAL_UNLOCKED;
    if (hsai_BlockA1.hdmatx) {
        hsai_BlockA1.hdmatx->State = HAL_DMA_STATE_READY;
        hsai_BlockA1.hdmatx->Lock = HAL_UNLOCKED;
        hsai_BlockA1.hdmatx->ErrorCode = HAL_DMA_ERROR_NONE;
    }

    // 准备双声道数据
    for (uint32_t i = 0; i < size; i++) {
        record_buffer[i * 2]     = buffer[i];
        record_buffer[i * 2 + 1] = buffer[i];
    }
    uint32_t play_size = size * 2 * sizeof(int16_t);
    SCB_CleanDCache_by_Addr((uint32_t *)record_buffer, CACHE_ALIGN_SIZE(play_size));
    __DSB();

    HAL_StatusTypeDef hal_ret = HAL_SAI_Transmit_DMA(&hsai_BlockA1, (uint8_t*)record_buffer, size * 2);
    if (hal_ret != HAL_OK) {
        printf("[PLAY] HAL_SAI_Transmit_DMA FAILED: %d\r\n", hal_ret);
    }
    printf("[PLAY] hdmatx=%p\r\n", hsai_BlockA1.hdmatx);
}

// ==================== 2. stop_recording ====================


static void stop_recording(void)
{

	rec_dwt_end = DWT->CYCCNT;  // ★ 记录结束时的 DWT 周期数
	uint32_t rec_cycles = rec_dwt_end - rec_dwt_start;

	    // ★★★ 新增：用 HAL Tick 交叉验证 ★★★
	    uint32_t tick_now = HAL_GetTick();
	    uint32_t tick_dur = tick_now - recording_start_ms;
	    float rec_time_ms = (float)rec_cycles / (SystemCoreClock / 1000000.0f) / 1000.0f;

	    printf("[REC] DWT time=%.2f ms | HAL Tick time=%lu ms\r\n", rec_time_ms, tick_dur);

    uint32_t total_dma_items = MAX_RECORD_SAMPLES * 2;
    uint32_t remaining_items = __HAL_DMA_GET_COUNTER(&handle_GPDMA1_Channel2);
    uint32_t transferred_items = total_dma_items - remaining_items;
    recorded_samples = transferred_items / 2;

    // 只停 RX，不关 ADDA，保持 Master 时钟
    HAL_SAI_Abort(&hsai_BlockB1);

    if (recorded_samples > 0) {
        SCB_InvalidateDCache_by_Addr((uint32_t *)record_buffer,
            CACHE_ALIGN_SIZE(MAX_RECORD_SAMPLES * 2 * sizeof(int16_t)));
        __DSB();

        for (uint32_t i = 0; i < recorded_samples; i++) {
            mono_in_buffer[i] = record_buffer[i * 2];
        }
    }
    printf("[REC] Stop. samples=%lu\r\n", recorded_samples);



    // 启动 dummy TX 保持 Master 时钟连续输出
    static int16_t dummy_tx[8] = {0};
    HAL_SAI_Transmit_DMA(&hsai_BlockA1, (uint8_t*)dummy_tx, 8);
}


// 计算 int16 数组的点积 (用于相似度估算)
static int32_t calc_dot_product(int16_t *a, int16_t *b, uint32_t len)
{
    int32_t sum = 0;
    for (uint32_t i = 0; i < len; i++) {
        sum += (int32_t)a[i] * (int32_t)b[i];
    }
    return sum;
}




// 核心处理函数
int ai_voice_process(const int16_t *in_data, int16_t *out_spk1, int16_t *out_spk2, uint32_t len)
{
    // 防御性检查
    if (len == 0 || len > MAX_RECORD_SAMPLES) {
        printf("[AI] Invalid len=%lu, skip\r\n", len);
        return -1;
    }

    memset(out_spk1, 0, len * sizeof(int16_t));
    memset(out_spk2, 0, len * sizeof(int16_t));
    memset(prev_ov_spk1, 0, sizeof(prev_ov_spk1));
    memset(prev_ov_spk2, 0, sizeof(prev_ov_spk2));
//    memset(activations_buffer, 0, sizeof(activations_buffer));
//        SCB_CleanDCache_by_Addr((uint32_t *)activations_buffer,
//            CACHE_ALIGN_SIZE(sizeof(activations_buffer)));
//        __DSB();

    uint32_t pos = 0;
    uint8_t is_first_block = 1;

    if (NPU_BYPASS_TEST) {
        printf("[AI] BYPASS MODE: skip NPU, copy input to SPK1, mute SPK2\r\n");
        memcpy(out_spk1, in_data, len * sizeof(int16_t));
        return 0;
    }

    while (pos < len) {
        uint32_t valid_len = (pos + NPU_BLOCK_SAMPLES <= len) ? NPU_BLOCK_SAMPLES : (len - pos);
        uint8_t is_full_block = (valid_len == NPU_BLOCK_SAMPLES) ? 1 : 0;


        // ========== 步骤0：原始输入诊断 ==========
        {
            int16_t in_min = 32767, in_max = -32768;
            int64_t in_sum = 0;
            for (uint32_t i = 0; i < valid_len; i++) {
                int16_t v = in_data[pos + i];
                if (v < in_min) in_min = v;
                if (v > in_max) in_max = v;
                in_sum += v;
            }
            float in_mean = (float)in_sum / (float)valid_len;
            printf("[DIAG] Block pos=%lu | INT16 IN: min=%d max=%d mean=%.1f\r\n",
                   pos, in_min, in_max, in_mean);
        }

        // 1. 准备输入数据到用户缓冲区

        for (uint32_t i = 0; i < NPU_BLOCK_SAMPLES; i++) {
            float f_val = (pos + i < len) ? ((float)in_data[pos + i] / 32768.0f) : 0.0f;
            int32_t q_val = (int32_t)roundf(f_val / IN_SCALE) + IN_ZP;
            // 饱和到 int8 范围
            if (q_val > 127) q_val = 127;
            else if (q_val < -128) q_val = -128;
            input_buffer[i] = (int8_t)q_val;
        }



        int8_t q_min = 127, q_max = -128;
        int32_t q_sum = 0;
        for (int i = 0; i < NPU_BLOCK_SAMPLES; i++) {
            int8_t v = input_buffer[i];
            if (v < q_min) q_min = v;
            if (v > q_max) q_max = v;
            q_sum += v;
        }
        printf("[DIAG] INT8 IN: min=%d max=%d mean=%.2f (scale=%.6f)\n",
               q_min, q_max, (float)q_sum / NPU_BLOCK_SAMPLES, IN_SCALE);


        // ★★★ 步骤2.5：Cache 维护 —— Clean input ★★★
     SCB_CleanDCache_by_Addr((uint32_t *)input_buffer,
            CACHE_ALIGN_SIZE(NPU_BLOCK_SAMPLES * sizeof(int8_t)));
        __DSB();



        // ========== 步骤2：确认并写入 NPU 实际输入地址 ==========
        stai_ptr actual_inputs[1];
        stai_size n_inputs = 1;
        stai_streaming_dprnn_int8_stateful_qdq_get_inputs(network, actual_inputs, &n_inputs);
        printf("[DIAG] Actual input addr=%p, user input=%p\r\n", actual_inputs[0], input_buffer);

        // 如果 NPU 实际输入地址与用户缓冲区不同，必须把数据拷贝过去
        if (actual_inputs[0] != (stai_ptr)input_buffer) {
            memcpy(actual_inputs[0], input_buffer, NPU_BLOCK_SAMPLES  * sizeof(int8_t));
            SCB_CleanDCache_by_Addr((uint32_t*)actual_inputs[0], CACHE_ALIGN_SIZE(NPU_BLOCK_SAMPLES  * sizeof(int8_t)));
            __DSB();
            printf("[DIAG] Input copied to actual NPU input addr\r\n");
        }



        // ========== 步骤3：NPU 推理 ==========
        uint32_t npu_start_tick = HAL_GetTick();
        stai_return_code ret = stai_streaming_dprnn_int8_stateful_qdq_run(network, STAI_MODE_SYNC);
        uint32_t npu_end_tick = HAL_GetTick();

        // ★★★ 关键：Invalidate 整个 activations_buffer，因为 NPU 可能在任意位置写入 ★★★
        SCB_InvalidateDCache_by_Addr((uint32_t*)activations_buffer,
            CACHE_ALIGN_SIZE(sizeof(activations_buffer)));
        __DSB();


        // ========== 步骤3.5：获取 NPU 实际输出地址并诊断 ==========
        stai_ptr actual_outputs[2];
        stai_size n_outputs = 2;
        stai_return_code get_ret = stai_streaming_dprnn_int8_stateful_qdq_get_outputs(network, actual_outputs, &n_outputs);
        printf("[DIAG] get_outputs() ret=%d, n_outputs=%lu\r\n", get_ret, (unsigned long)n_outputs);
        printf("[DIAG] Actual output1 addr=%p, output2 addr=%p\r\n",
               (void*)actual_outputs[0], (void*)actual_outputs[1]);

        // Invalidate NPU 实际写入的地址
        SCB_InvalidateDCache_by_Addr((uint32_t*)actual_outputs[0], CACHE_ALIGN_SIZE(NPU_BLOCK_SAMPLES  * sizeof(int8_t)

        ));
        SCB_InvalidateDCache_by_Addr((uint32_t*)actual_outputs[1], CACHE_ALIGN_SIZE(NPU_BLOCK_SAMPLES  * sizeof(int8_t)));
        __DSB();

        // ★★★ 详细诊断：输出前 16 个 float 值 ★★★
//        float *real_out1 = (float*)actual_outputs[0];
//        float *real_out2 = (float*)actual_outputs[1];
        int8_t *real_out1 = (int8_t*)actual_outputs[0];   // float* → int8_t*
        int8_t *real_out2 = (int8_t*)actual_outputs[1];   // float* → int8_t*
        printf("[DIAG] Output1[0..15] (int8): ");
        for (int i = 0; i < 16; i++) printf("%d ", real_out1[i]);
        printf("\r\n[DIAG] Output2[0..15] (int8): ");
        for (int i = 0; i < 16; i++) printf("%d ", real_out2[i]);
        printf("\r\n");





        for (uint32_t i = 0; i < NPU_BLOCK_SAMPLES; i++) {
            // int8 反量化：float = (int8 - zp) * scale
            float f1 = ((float)real_out1[i] - OUT1_ZP) * OUT1_SCALE;
            float f2 = ((float)real_out2[i] - OUT2_ZP) * OUT2_SCALE;
            // 限幅到 [-1.0, 1.0]
            f1 = f1 > 1.0f ? 1.0f : (f1 < -1.0f ? -1.0f : f1);
            f2 = f2 > 1.0f ? 1.0f : (f2 < -1.0f ? -1.0f : f2);
            // float → int16
            curr_int_out1[i] = (int16_t)roundf(f1 * 32767.0f);
            curr_int_out2[i] = (int16_t)roundf(f2 * 32767.0f);
        }

        printf("[DIAG] Output1[0..15] (float): ");
        for (int i = 0; i < 16; i++) printf("%.4f ", ((float)real_out1[i] - OUT1_ZP) * OUT1_SCALE);
        printf("\r\n[DIAG] Output2[0..15] (float): ");
        for (int i = 0; i < 16; i++) printf("%.4f ", ((float)real_out2[i] - OUT2_ZP) * OUT2_SCALE);
        printf("\r\n");


        // 在获取 actual_outputs 后，打印 raw uint32_t 值
        uint32_t *raw1 = (uint32_t*)actual_outputs[0];
        uint32_t *raw2 = (uint32_t*)actual_outputs[1];
        printf("[RAW] out1[0]=%d, out1[15]=%d, out1[100]=%d\n",
               real_out1[0], real_out1[15], real_out1[100]);
        printf("[RAW] out2[0]=%d, out2[15]=%d, out2[100]=%d\n",
               real_out2[0], real_out2[15], real_out2[100]);

        printf("[DIAG] ai_input=%p, ai_out1=%p, ai_out2=%p\n",
               (void*)ai_input, (void*)ai_out1, (void*)ai_out2);
        printf("[DIAG] curr_int_out1=%p, curr_int_out2=%p\n",
               (void*)curr_int_out1, (void*)curr_int_out2);
        printf("[DIAG] prev_ov_spk1=%p, prev_ov_spk2=%p\n",
               (void*)prev_ov_spk1, (void*)prev_ov_spk2);

        /// ========== 步骤5：float → int16 反量化（修正版）==========
//        for (uint32_t i = 0; i < NPU_BLOCK_SAMPLES; i++) {
//            float f1 = real_out1[i] * 32767.0f;
//            float f2 = real_out2[i] * 32767.0f;
//
//            // 饱和到 int16 范围 [-32768, 32767]，而不是先截断 float 到 [-1,1]
//            if (f1 > 32767.0f) f1 = 32767.0f;
//            else if (f1 < -32768.0f) f1 = -32768.0f;
//
//            if (f2 > 32767.0f) f2 = 32767.0f;
//            else if (f2 < -32768.0f) f2 = -32768.0f;
//
//            curr_int_out1[i] = (int16_t)roundf(f1);
//            curr_int_out2[i] = (int16_t)roundf(f2);
//        }



        // ========== 步骤5.5：int16 输出诊断 ==========
        {
            int16_t r1_min = 32767, r1_max = -32768;
            int16_t r2_min = 32767, r2_max = -32768;
            int64_t r1_sum = 0, r2_sum = 0;
            for (uint32_t i = 0; i < NPU_BLOCK_SAMPLES; i++) {
                int16_t v1 = curr_int_out1[i];
                int16_t v2 = curr_int_out2[i];
                if (v1 < r1_min) r1_min = v1;
                if (v1 > r1_max) r1_max = v1;
                r1_sum += v1;
                if (v2 < r2_min) r2_min = v2;
                if (v2 > r2_max) r2_max = v2;
                r2_sum += v2;
            }

        }



        // ========== 步骤6：排列不变性检查 (修正：比较当前帧的头部与上一帧的尾部) ==========
        if (!is_first_block && is_full_block) {
            // ★ 关键修正：当前帧的重叠区是头部 [0, OVERLAP_SAMPLES-1]
            int16_t *curr_ov1 = &curr_int_out1[0];
            int16_t *curr_ov2 = &curr_int_out2[0];

            // prev_ov_spk1 存储的是上一帧的尾部
            int32_t d11 = abs(calc_dot_product(curr_ov1, prev_ov_spk1, NPU_OVERLAP_SAMPLES));
            int32_t d12 = abs(calc_dot_product(curr_ov1, prev_ov_spk2, NPU_OVERLAP_SAMPLES));
            int32_t d21 = abs(calc_dot_product(curr_ov2, prev_ov_spk1, NPU_OVERLAP_SAMPLES));
            int32_t d22 = abs(calc_dot_product(curr_ov2, prev_ov_spk2, NPU_OVERLAP_SAMPLES));

            // 如果交叉相似度大于同侧相似度，说明说话人发生了对调
            if ((d12 + d21) > (d11 + d22)) {
                for (uint32_t i = 0; i < NPU_BLOCK_SAMPLES; i++) {
                    int16_t tmp = curr_int_out1[i];
                    curr_int_out1[i] = curr_int_out2[i];
                    curr_int_out2[i] = tmp;
                }
            }
        }

        // ========== 步骤7：Overlap-Add (交叉淡入淡出) ==========
        if (is_first_block) {
            // 第一块没有历史重叠，直接全量拷贝
            for (uint32_t i = 0; i < valid_len; i++) {
                out_spk1[pos + i] = curr_int_out1[i];
                out_spk2[pos + i] = curr_int_out2[i];
            }
        } else {
            // 1. 头部重叠区 (0 ~ OVERLAP-1)：与上一帧的尾部进行交叉淡入淡出
            //    (这正是在步骤6中比较过的同一时间段的数据)
            for (uint32_t i = 0; i < NPU_OVERLAP_SAMPLES && i < valid_len; i++) {
                float weight = (float)i / NPU_OVERLAP_SAMPLES; // 线性权重 0.0 -> 1.0
                // out_spk1[pos + i] 此时存的是上一帧留下的尾部数据
                out_spk1[pos + i] = (int16_t)(out_spk1[pos + i] * (1.0f - weight) + curr_int_out1[i] * weight);
                out_spk2[pos + i] = (int16_t)(out_spk2[pos + i] * (1.0f - weight) + curr_int_out2[i] * weight);
            }
            // 2. 稳定区 + 尾部重叠区 (OVERLAP ~ BLOCK_SIZE-1)：直接覆盖写入
            for (uint32_t i = NPU_OVERLAP_SAMPLES; i < valid_len; i++) {
                out_spk1[pos + i] = curr_int_out1[i];
                out_spk2[pos + i] = curr_int_out2[i];
            }
        }

        // ========== 步骤8：更新 overlap 缓存 ==========
        // 保存当前帧的尾部，供下一帧的步骤6和步骤7使用
        if (is_full_block) {
            memcpy(prev_ov_spk1, &curr_int_out1[NPU_STRIDE_SAMPLES], NPU_OVERLAP_SAMPLES * sizeof(int16_t));
            memcpy(prev_ov_spk2, &curr_int_out2[NPU_STRIDE_SAMPLES], NPU_OVERLAP_SAMPLES * sizeof(int16_t));
            is_first_block = 0;
        }



        pos += NPU_STRIDE_SAMPLES;
    }

    SCB_CleanDCache_by_Addr((uint32_t *)out_spk1, CACHE_ALIGN_SIZE(len * sizeof(int16_t)));
    SCB_CleanDCache_by_Addr((uint32_t *)out_spk2, CACHE_ALIGN_SIZE(len * sizeof(int16_t)));
    __DSB();

    return 0;
}

void HAL_SAI_RxHalfCpltCallback(SAI_HandleTypeDef *hsai)
{
//    if(hsai->Instance == SAI1_Block_B) recorded_samples = MAX_RECORD_SAMPLES / 2;
}

void HAL_SAI_RxCpltCallback(SAI_HandleTypeDef *hsai)
{
//    if(hsai->Instance == SAI1_Block_B) recorded_samples = MAX_RECORD_SAMPLES;
}

void HAL_SAI_TxCpltCallback(SAI_HandleTypeDef *hsai)
{
    if(hsai->Instance == SAI1_Block_A) play_cplt = 1;
}
/* USER CODE END 4 */

/**
  * @brief  This function is executed in case of error occurrence.
  * @retval None
  */
void Error_Handler(void)
{
  /* USER CODE BEGIN Error_Handler_Debug */
  /* User can add his own implementation to report the HAL error return state */
  __disable_irq();
  while (1)
  {
  }
  /* USER CODE END Error_Handler_Debug */
}

#ifdef  USE_FULL_ASSERT
/**
  * @brief  Reports the name of the source file and the source line number
  *         where the assert_param error has occurred.
  * @param  file: pointer to the source file name
  * @param  line: assert_param error line source number
  * @retval None
  */
void assert_failed(uint8_t *file, uint32_t line)
{
  /* USER CODE BEGIN 6 */
  /* User can add his own implementation to report the file name and line number,
     ex: printf("Wrong parameters value: file %s on line %d\r\n", file, line) */
  /* USER CODE END 6 */
}
#endif /* USE_FULL_ASSERT */
