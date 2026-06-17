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
#define NPU_WEIGHTS_SIZE  (162457 * 8) // 1,299,656 bytes (约 1.24 MB)
#define NPU_BYPASS_TEST 0

#define VAD_PORT GPIOD
#define VAD_PIN GPIO_PIN_1
#define VAD_ACTIVE_STATE 1

#define AUDIO_SAMPLE_RATE 8000
#define AUDIO_CHANNELS 1
#define BITS_PER_SAMPLE 16
#define MAX_RECORD_SAMPLES 30000U

// NPU 分块拼接参数 (与 Python 保持一致)
#define NPU_BLOCK_SAMPLES 8000     // ← 与模型输入匹配
#define NPU_OVERLAP_SAMPLES 2000   // ← 1/4 重叠，折衷平滑与计算量
#define NPU_STRIDE_SAMPLES (NPU_BLOCK_SAMPLES - NPU_OVERLAP_SAMPLES) // 6000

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

SAI_HandleTypeDef hsai_BlockA1;
SAI_HandleTypeDef hsai_BlockB1;
DMA_HandleTypeDef handle_GPDMA1_Channel2;
DMA_HandleTypeDef handle_GPDMA1_Channel1;

UART_HandleTypeDef huart1;

XSPI_HandleTypeDef hxspi1;
XSPI_HandleTypeDef hxspi2;

/* USER CODE BEGIN PV */
static uint32_t rec_start_tick = 0; // ★ 新增：录音起始滴答计时
static uint32_t recording_start_ms = 0;
#define FORCE_RECORD_MS     4000   // 最大强制录音时长 4s（和打印一致）
#define MIN_RECORD_MS       1500   // 最少录 1.5s，避免 VAD 误触发
#define VAD_HANGOVER_MS     1200   // VAD 变低后多录 1.2s，处理说话停顿

static uint32_t vad_low_start_ms = 0;  // 记录 VAD 首次变低的时间点

static uint32_t playback_start_ms = 0;
#define PLAYBACK_TIMEOUT_MS 6000

// ★ 保留原有的指针声明！后续代码还要用！
static stai_network *network = NULL;
static int8_t *input_buffer = NULL;
static float *output1_buffer = NULL;
static float *output2_buffer = NULL;

// ★ NPU 上下文和 IO 缓冲强制放入外部 RAM (.EXTRAM)
__attribute__((aligned(32))) static uint8_t network_context_buffer[STAI_STREAMING_DPRNN_INT8_STATEFUL_QDQ_CONTEXT_SIZE];
__attribute__((aligned(32))) static int8_t npu_input_buffer[8000] __attribute__((section(".EXTRAM")));
__attribute__((aligned(32))) static float npu_output1_buffer[8000] __attribute__((section(".EXTRAM")));
__attribute__((aligned(32))) static float npu_output2_buffer[8000] __attribute__((section(".EXTRAM")));


// ★ 大改：移除指针，改为强制分配到外部 RAM (.EXTRAM) 的全局数组

__attribute__((aligned(32))) static uint8_t activations_buffer[STAI_STREAMING_DPRNN_INT8_STATEFUL_QDQ_ACTIVATIONS_SIZE] __attribute__((section(".EXTRAM")));

// ★ 大改：音频 DMA 和算法缓冲区也非常大，全部强制放入外部 RAM
// ★★★ 终极优化：在 HyperRAM 中开辟与 Flash 权重完全等大的缓冲区 ★★★
__attribute__((aligned(32))) static uint8_t npu_weights_buffer[sizeof(g_streaming_dprnn_int8_stateful_qdq_weights_array)] __attribute__((section(".EXTRAM")));

__attribute__((aligned(32))) static int16_t record_buffer[MAX_RECORD_SAMPLES * 2] __attribute__((section(".EXTRAM")));
__attribute__((aligned(32))) static int16_t mono_in_buffer[MAX_RECORD_SAMPLES] __attribute__((section(".EXTRAM")));
__attribute__((aligned(32))) static int16_t out_spk1_buffer[MAX_RECORD_SAMPLES] __attribute__((section(".EXTRAM")));
__attribute__((aligned(32))) static int16_t out_spk2_buffer[MAX_RECORD_SAMPLES] __attribute__((section(".EXTRAM")));

// 以下小数组留在内部 RAM 即可
static int16_t prev_ov_spk1[NPU_OVERLAP_SAMPLES];
static int16_t prev_ov_spk2[NPU_OVERLAP_SAMPLES];
static int16_t curr_int_out1[NPU_BLOCK_SAMPLES];
static int16_t curr_int_out2[NPU_BLOCK_SAMPLES];

volatile uint32_t recorded_samples = 0;
volatile uint8_t play_cplt = 0;
SystemState_t system_state = STATE_IDLE;
/* USER CODE END PV */

/* Private function prototypes -----------------------------------------------*/
static void MX_GPIO_Init(void);
static void MX_GPDMA1_Init(void);

void MX_XSPI2_Init(void);
static void MX_USART1_UART_Init(void);
static void MX_I2C2_Init(void);

static void MX_CACHEAXI_Init(void);
void MX_RIF_Init(void);


/* USER CODE BEGIN PFP */
static void npu_system_config(void);
static void start_recording(void);
static void stop_recording(void);
static void start_playback(int16_t *buffer, uint32_t size);
int ai_voice_process(const int16_t *in_data, int16_t *out_spk1, int16_t *out_spk2, uint32_t len);
static void MPU_Config_HyperRAM_NoCache(void);
static void MPU_Config_HyperRAM_Cacheable(void);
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
    uint32_t r0  = stack_frame[0];
    uint32_t r1  = stack_frame[1];
    uint32_t r2  = stack_frame[2];
    uint32_t r3  = stack_frame[3];
    uint32_t r12 = stack_frame[4];
    uint32_t lr  = stack_frame[5];   // 调用本函数的地址
    uint32_t pc  = stack_frame[6];   // 出错的指令地址！！！
    uint32_t xpsr= stack_frame[7];

    (void)r12;   // suppress unused warning
    (void)xpsr;  // suppress unused warning

    uint32_t cfsr  = SCB->CFSR;      // Configurable Fault Status
    uint32_t hfsr  = SCB->HFSR;      // HardFault Status
    uint32_t mmfar = SCB->MMFAR;     // MemManage Fault Address
    uint32_t bfar  = SCB->BFAR;      // Bus Fault Address

    printf("\r\n\r\n!!!!!!!!!! HARDFAULT !!!!!!!!!!\r\n");
    printf("PC  = 0x%08X  <-- 出错的指令地址\r\n", (unsigned)pc);
    printf("LR  = 0x%08X  <-- 调用来源\r\n", (unsigned)lr);
    printf("R0  = 0x%08X  R1=0x%08X  R2=0x%08X  R3=0x%08X\r\n",
           (unsigned)r0, (unsigned)r1, (unsigned)r2, (unsigned)r3);
    printf("CFSR= 0x%08X  HFSR=0x%08X\r\n", (unsigned)cfsr, (unsigned)hfsr);

    // 如果有精确地址，打印出来
    if (cfsr & (1<<7)) {
        printf("MMFAR=0x%08X  <-- 非法访问的精确地址\r\n", (unsigned)mmfar);
    }
    if (cfsr & (1<<15)) {
        printf("BFAR =0x%08X  <-- 总线错误地址\r\n", (unsigned)bfar);
    }

    // 逐位解析 CFSR，直接告诉你原因
    if (cfsr & 0x01)       printf("-> IACCVIOL: 取指令访问违例(NPU/CPU没权限执行此处代码)\r\n");
    if (cfsr & 0x08)       printf("-> MUNSTKERR: 异常出栈错误\r\n");
    if (cfsr & 0x10)       printf("-> MSTKERR: 异常入栈错误\r\n");
    if (cfsr & 0x100)      printf("-> IBUSERR: 取指令总线错误(通常是指令地址不可访问)\r\n");
    if (cfsr & 0x200)      printf("-> PRECISERR: 精确数据总线错误(地址在BFAR中)\r\n");
    if (cfsr & 0x400)      printf("-> IMPRECISERR: 非精确数据总线错误(DMA/NPU总线冲突)\r\n");
    if (cfsr & 0x8000)     printf("-> BFARVALID: BFAR地址有效\r\n");
    if (cfsr & 0x10000)    printf("-> UNDEFINSTR: 未定义指令\r\n");
    if (cfsr & 0x20000)    printf("-> INVSTATE: 非法执行状态\r\n");
    if (cfsr & 0x40000)    printf("-> INVPC: 非法PC加载\r\n");
    if (cfsr & 0x80000)    printf("-> NOCP: 协处理器访问错误\r\n");
    if (cfsr & 0x1000000)  printf("-> UNALIGNED: 未对齐访问(怀疑Cache维护或NPU指针)\r\n");
    if (cfsr & 0x2000000)  printf("-> DIVBYZERO: 除零\r\n");

    printf("!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!\r\n");

    __disable_irq();
    while(1) {
        // 这里可以加 LED 闪烁，肉眼确认是 HardFault
        // LED0(0); HAL_Delay(100); LED0(1); HAL_Delay(100);
    }
}
/* USER CODE END 0 */

/**
  * @brief  The application entry point.
  * @retval int
  */

// ★ 1. 声明链接脚本里的边界符号
// ★ 1. 声明链接脚本里的边界符号
extern uint32_t __sextram;
extern uint32_t __eextram;


int main(void)
{
  /* USER CODE BEGIN 1 */
  /* 第一行必须重定位向量表 */
  SCB->VTOR = 0x70100400;

  // ★★★ 终极修复：强制关闭 Cache 休眠，拯救 1MHz 降频！★★★
    MEMSYSCTL->MSCR |= MEMSYSCTL_MSCR_ICACTIVE_Msk;
    MEMSYSCTL->MSCR |= MEMSYSCTL_MSCR_DCACTIVE_Msk;

  /* 必须先初始化 HAL 和 GPIO */
  SystemCoreClockUpdate();
  HAL_Init();
  SystemCoreClockUpdate();



  // ★★★ 强制关闭 LPOM (低功耗优化)，拯救 NPU 总线速度！★★★
  // 方法1：使用 HAL 库函数（推荐）

  DWT_Init();
  
 MPU_Config_HyperRAM_Cacheable();
  MX_GPIO_Init();
  led_init(); // 提前初始化 LED


  
  // ★★★ 关键修复1：把串口初始化提前！这样才能尽早看到打印 ★★★
  MX_GPDMA1_Init();

  __HAL_RCC_SAI1_CLK_ENABLE();
  printf("[CLK] SAI1 clock enabled, AHB5ENR=0x%08lX\r\n", RCC->AHB5ENR);

  MX_USART1_UART_Init();
  uart_init(115200);

  printf("\r\n========================================\r\n");
  printf("Appli: VTOR & HAL & UART Init OK!\r\n");
  printf("========================================\r\n");

  // 心跳灯：快速闪烁 5 次，证明 FSBL 成功跳转
  for(int i = 0; i < 7; i++) {
    LED0(0); // 亮
    HAL_Delay(100);
    LED0(1); // 灭
    HAL_Delay(100);
  }
  printf("Appli: Heartbeat 1 Done\r\n");


  // 替换原EXTRAM清零代码段
  uint32_t extram_start = (uint32_t)&__sextram;
  uint32_t extram_size = (uint32_t)&__eextram - extram_start;
  printf("Appli: Clearing EXTRAM (0x%08lX, %lu bytes / %.1f MB)...\r\n",
         (unsigned long)extram_start, (unsigned long)extram_size, (float)extram_size / 1024 / 1024);

  if (extram_size > 0) {
    const uint32_t BLOCK_SIZE = 16 * 1024; // 16KB/块，平衡速度和稳定性
    uint32_t *p = (uint32_t *)extram_start;
    uint32_t remaining_words = extram_size / 4; // 按32位字计数

    while (remaining_words > 0) {
      uint32_t clear_words = (remaining_words > BLOCK_SIZE/4) ? BLOCK_SIZE/4 : remaining_words;

      // ★ 手动逐字写入，绝对不用memset！
      for (uint32_t i = 0; i < clear_words; i++) {
        p[i] = 0;
      }



      p += clear_words;
      remaining_words -= clear_words;

      // 每4MB打印一次进度（32MB总共打印8次）
      if ((extram_size - remaining_words*4) % (4*1024*1024) == 0) {
        printf("Appli: EXTRAM Clear Progress: %.1f/32.0 MB\r\n",
               (float)(extram_size - remaining_words*4) / 1024 / 1024);
      }
    }

    // 最后整体清理缓存
    SCB_CleanInvalidateDCache();
  }
  printf("Appli: EXTRAM Full 32MB Cleared OK!\r\n");



  // 开启 Cache
  SCB_EnableICache();
  SCB_EnableDCache();
  MX_CACHEAXI_Init();
  printf("Appli: Cache Enabled\r\n");

  // 其他外设初始化
  MX_I2C2_Init();


//  // ★ FIX: 先配置 8kHz 时钟树，再初始化 SAI，确保分频系数正确
//    if (es8388_sai_clock_config(AUDIO_SAMPLE_RATE) != 0) {
//        printf("SAI clock config failed!\r\n");
//        while(1);
//    }

  /* ★★★ 新增：用驱动重新配置 SAI 分频和 DMA ★★★ */
    if (es8388_sai_init_tx(2, AUDIO_SAMPLE_RATE, BITS_PER_SAMPLE) != 0) {
        printf("es8388_sai_init_tx failed!\r\n");
        while(1);
    }
    if (es8388_sai_init_rx(2, AUDIO_SAMPLE_RATE, BITS_PER_SAMPLE) != 0) {
        printf("es8388_sai_init_rx failed!\r\n");
        while(1);
    }

    // 打印 MCKDIV 实际值，确认 HAL 计算是否正确
    uint32_t cr1 = hsai_BlockA1.Instance->CR1;
    uint32_t mckdiv = (cr1 >> 16) & 0xF;
    uint32_t nodiv = (cr1 >> 11) & 1;
    printf("[SAI] CR1=0x%08lX, MCKDIV=%lu, NODIV=%lu\r\n", cr1, mckdiv, nodiv);

    // 在 es8388_sai_init_rx 之后、MX_RIF_Init 之前插入
    printf("\r\n========== SAI CLOCK DIAGNOSTIC ==========\r\n");

    // Block A CR1
    uint32_t cr1_a = SAI1_Block_A->CR1;
    printf("Block A CR1 = 0x%08lX\r\n", cr1_a);
    printf("  SAIEN   = %lu (bit16)\r\n", (cr1_a >> 16) & 1);
    printf("  DMAEN   = %lu (bit17)\r\n", (cr1_a >> 17) & 1);
    printf("  NODIV   = %lu (bit12)\r\n", (cr1_a >> 12) & 1);  // NODIV 在 bit12
    printf("  MCKDIV  = %lu (bits19:16)\r\n", (cr1_a >> 16) & 0xF); // 修正：N6是bits19:16

    printf("  FTH     = %lu (bits14:13)\r\n", (cr1_a >> 13) & 0x3);  // FIFO threshold

    // 读取 RCC 时钟配置，确认 PLL2 和 IC7 实际频率
    uint32_t pll2_freq = HAL_RCCEx_GetPeriphCLKFreq(RCC_PERIPHCLK_SAI1);
    printf("SAI1CLK (from HAL) = %lu Hz\r\n", pll2_freq);

    // 直接读 RCC 寄存器确认 IC7 分频
    // RCC->IC7CFGR 或类似寄存器，具体看参考手册
    // 如果 HAL 没有提供，可以用：
    printf("SystemCoreClock = %lu Hz\r\n", SystemCoreClock);

    printf("==========================================\r\n\r\n");

  MX_RIF_Init();
  printf("Appli: Peripherals Init Done\r\n");
//  /* ★ FIX: 启动一次 Dummy TX，让 Master 时钟提前跑起来，避免第一次录音没时钟 */
  /* 在 MX_SAI1_Init(); 之后，es8388_init(); 之前 */
   {
       static int16_t dummy_tx[32] = {0};
//       HAL_SAI_Transmit_DMA(&hsai_BlockA1, (uint8_t*)dummy_tx, 32);
       HAL_StatusTypeDef dummy_ret = HAL_SAI_Transmit_DMA(&hsai_BlockA1, (uint8_t*)dummy_tx, 32);
       printf("[DUMMY] HAL_SAI_Transmit_DMA ret=%d, CR1=0x%08lX\r\n", dummy_ret, hsai_BlockA1.Instance->CR1);
       printf("Appli: Dummy TX started, Master clock running\r\n");
   }
  /* USER CODE BEGIN 2 */


   // ★★★ 新增：总线速度诊断，找出真正的慢速瓶颈！★★★
   printf("\r\n========== BUS SPEED DIAGNOSTIC ==========\r\n");
   #define BENCH_SIZE_WORDS (1024 * 32) // 128KB
   uint32_t start_tick, end_tick;
   volatile uint32_t sum = 0;

   // 1. 测试 HyperRAM 读取
   start_tick = HAL_GetTick();
   uint32_t *ptr_ram = (uint32_t *)0x90000000;
   for(int i = 0; i < BENCH_SIZE_WORDS; i++) { sum += ptr_ram[i]; }
   end_tick = HAL_GetTick();
   printf("[BENCH] HyperRAM Read 128KB: %lu ms\r\n", end_tick - start_tick);

   // 2. 测试 Flash 读取 (从权重数组首地址开始)
   start_tick = HAL_GetTick();
   uint32_t *ptr_flash = (uint32_t *)g_streaming_dprnn_int8_stateful_qdq_weights_array;
   for(int i = 0; i < BENCH_SIZE_WORDS; i++) { sum += ptr_flash[i]; }
   end_tick = HAL_GetTick();
   printf("[BENCH] Flash Read 128KB: %lu ms\r\n", end_tick - start_tick);
   printf("==========================================\r\n\r\n");

   // 骗过编译器，防止 sum 被优化掉
   if (sum == 0xDEADBEEF) printf("Dummy\r\n");

      // ========== 1. 使用 HSI 配置 PLL1 输出 400 MHz (通过 HAL 库) ==========
    RCC_OscInitTypeDef RCC_OscInitStruct = {0};
    RCC_OscInitStruct.OscillatorType = RCC_OSCILLATORTYPE_HSI;
    RCC_OscInitStruct.HSIState = RCC_HSI_ON;
    RCC_OscInitStruct.HSICalibrationValue = RCC_HSICALIBRATION_DEFAULT;
    RCC_OscInitStruct.PLL1.PLLState = RCC_PLL_ON;
    RCC_OscInitStruct.PLL1.PLLSource = RCC_PLLSOURCE_HSI;
    RCC_OscInitStruct.PLL1.PLLM = 8;      // 64/8 = 8 MHz
    RCC_OscInitStruct.PLL1.PLLN = 400;    // 8 * 400 = 3200 MHz (VCO)
    RCC_OscInitStruct.PLL1.PLLFractional = 0;
    RCC_OscInitStruct.PLL1.PLLP1 = 8;     // 3200/8 = 400 MHz
    RCC_OscInitStruct.PLL1.PLLP2 = 1;
    if (HAL_RCC_OscConfig(&RCC_OscInitStruct) != HAL_OK) {
        printf("PLL1 config via HAL failed!\r\n");
        while(1);
    }
    printf("PLL1 configured to 400 MHz (HSI=64, M=8, N=400, P1=8)\r\n");

    // ========== 2. 配置 NPU 时钟源 IC6 和 IC11 ==========
    // 使用 LL 库函数（如果可用）
    LL_RCC_IC6_SetSource(LL_RCC_ICCLKSOURCE_PLL1);
    LL_RCC_IC6_SetDivider(1);
    LL_RCC_IC6_Enable();

    LL_RCC_IC11_SetSource(LL_RCC_ICCLKSOURCE_PLL1);
    LL_RCC_IC11_SetDivider(1);
    LL_RCC_IC11_Enable();

    // 确保 NPU 时钟使能
    __HAL_RCC_NPU_CLK_ENABLE();
    printf("NPU clock source configured (IC6/IC11 from PLL1, divider 1)\r\n");

   npu_system_config();

   // ✅ 新增：诊断 NPU 时钟域是否真的开启
   printf("\r\n========== NPU CLOCK DIAGNOSTIC ==========\r\n");
   printf("RCC->IC6CFGR  = 0x%08lX (src=%lu, div=%lu)\r\n",
          RCC->IC6CFGR,
          (RCC->IC6CFGR >> 8) & 0x7,   // 时钟源位，具体位域以参考手册为准
          (RCC->IC6CFGR >> 0) & 0xFF); // 分频位
   printf("RCC->IC11CFGR = 0x%08lX\r\n", RCC->IC11CFGR);
   printf("RCC->AHB5ENR  = 0x%08lX\r\n", RCC->AHB5ENR);
   printf("==========================================\r\n");

       uint32_t pll1_freq = HAL_RCCEx_GetPLL1CLKFreq();
    printf("[CLK] PLL1 frequency = %lu Hz\n", pll1_freq);
    uint32_t ic6_div = (RCC->IC6CFGR >> RCC_IC6CFGR_IC6INT_Pos) & 0xFF;
    ic6_div = (ic6_div == 0) ? 256 : ic6_div; // 实际分频 = IC6INT + 1? 需看手册，这里简化
    printf("[CLK] IC6 divider = %lu, NPU core clock ≈ %lu Hz\n", ic6_div, pll1_freq / ic6_div);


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

    // 在 stai_streaming_dprnn_int8_stateful_qdq_init(network) 之后
    uint32_t *ctx = (uint32_t *)network_context_buffer;
    printf("[NPU_CTX] Context dump:\r\n");
    for (int i = 0; i < 14; i++) {
        printf("  [%2d] 0x%08lX\r\n", i, ctx[i]);
    }

//    // 3.5 设置权重
//    const stai_ptr weights_ptr = (stai_ptr)g_streaming_dprnn_int8_stateful_qdq_weights_array;
//    ret = stai_streaming_dprnn_int8_stateful_qdq_set_weights(network, &weights_ptr, 1);
//    printf("[NPU_INIT] set_weights() returned %d\r\n", ret);
//    if (ret != STAI_SUCCESS) { printf("Appli: Set weights fail\r\n"); while(1); }

    // =========================================================================
    // ★★★ 终极优化：将 1.24MB 权重从 Flash 搬运到 333MB/s 满血 HyperRAM ★★★
    // =========================================================================
    uint32_t weights_size = sizeof(g_streaming_dprnn_int8_stateful_qdq_weights_array);
    printf("Appli: Copying weights (%lu bytes / %.2f MB) from Flash to HyperRAM...\r\n",
           weights_size, (float)weights_size / 1024 / 1024);

    // 1. 执行拷贝 (Flash -> CPU L1 Cache -> HyperRAM)
    memcpy(npu_weights_buffer, g_streaming_dprnn_int8_stateful_qdq_weights_array, weights_size);

    // 2. 关键 Cache 维护：确保 CPU 写入的数据全部刷新到 HyperRAM，NPU 才能读到
    SCB_CleanDCache_by_Addr((uint32_t *)npu_weights_buffer, CACHE_ALIGN_SIZE(weights_size));
    __DSB(); // 内存同步屏障，必须等！
    printf("Appli: Weights copied to HyperRAM OK!\r\n");

    // 3.5 设置权重 —— ★ 指向 HyperRAM，彻底告别 Flash 延迟 ★
    const stai_ptr weights_ptr = (stai_ptr)npu_weights_buffer; // ← 不再指向 Flash！
    ret = stai_streaming_dprnn_int8_stateful_qdq_set_weights(network, &weights_ptr, 1);
    printf("[NPU_INIT] set_weights() returned %d\r\n", ret);
    if (ret != STAI_SUCCESS) {
      printf("Appli: Set weights fail\r\n");
      while(1);
    }


    // 3.6 设置输入 / 输出缓冲区
    stai_ptr inp_ptrs[] = { (stai_ptr)input_buffer };
    stai_ptr out_ptrs[] = { (stai_ptr)output1_buffer, (stai_ptr)output2_buffer };
    ret = stai_streaming_dprnn_int8_stateful_qdq_set_inputs(network, inp_ptrs, 1);
    printf("[NPU_INIT] set_inputs() returned %d\r\n", ret);
    ret = stai_streaming_dprnn_int8_stateful_qdq_set_outputs(network, out_ptrs, 2);
    printf("[NPU_INIT] set_outputs() returned %d\r\n", ret);
    if (ret != STAI_SUCCESS) { printf("Appli: Set IO fail\r\n"); while(1); }

    // 3.7 设置激活缓冲区
    stai_ptr act_ptrs[] = { (stai_ptr)activations_buffer };
    ret = stai_streaming_dprnn_int8_stateful_qdq_set_activations(network, act_ptrs, 1);
    printf("[NPU_INIT] set_activations() returned %d\r\n", ret);
    if (ret != STAI_SUCCESS) { printf("Appli: Set activations fail\r\n"); while(1); }


    // 3.8 检查错误
    ret = stai_streaming_dprnn_int8_stateful_qdq_get_error(network);
    printf("[NPU_INIT] get_error() = %d (expect %d)\r\n", ret, STAI_SUCCESS);
    if (ret != STAI_SUCCESS) {
        printf("Appli: NPU Init error\r\n");
        while(1);
    }


  es8388_init();
  printf("Appli: ES8388 Codec Init OK\r\n");

//  // ★★★ 暴力展开版带宽测试：逼迫 AXI 打出 Burst 突发！★★★
//  #define BENCH_SIZE_WORDS (1024 * 256) // 1MB
//  uint32_t *src32 = (uint32_t *)0x90000000;
//  uint32_t *dst32 = (uint32_t *)0x90100000;
//
//  SCB_CleanInvalidateDCache();
//
//  // 1. 纯读带宽测试 (打破指令依赖，4路并行累加)
//  uint32_t tick_start = HAL_GetTick();
//  volatile uint32_t sum1 = 0, sum2 = 0, sum3 = 0, sum4 = 0;
//  for (int i = 0; i < BENCH_SIZE_WORDS; i += 4) {
//      sum1 += src32[i];
//      sum2 += src32[i+1];
//      sum3 += src32[i+2];
//      sum4 += src32[i+3];
//  }
//  uint32_t tick_end = HAL_GetTick();
//  float read_mb_s = (float)(BENCH_SIZE_WORDS * 4) / 1024.0f / 1024.0f / ((tick_end - tick_start) / 1000.0f);
//  printf("[BENCH] HyperRAM Burst Read Bandwidth: %.2f MB/s\r\n", read_mb_s);
//
//  // 2. 读写拷贝带宽测试 (注意：同芯片拷贝受限于 Write-Allocate，这是物理定律)
//  // 为了测出纯粹写带宽，我们直接往 dst 写入固定值，避免读 src 的干扰
//  tick_start = HAL_GetTick();
//  uint32_t fill_val = 0x12345678;
//  for (int i = 0; i < BENCH_SIZE_WORDS; i += 4) {
//      dst32[i]   = fill_val;
//      dst32[i+1] = fill_val;
//      dst32[i+2] = fill_val;
//      dst32[i+3] = fill_val;
//  }
//  SCB_CleanDCache(); // 等所有脏行写完
//  tick_end = HAL_GetTick();
//  float write_mb_s = (float)(BENCH_SIZE_WORDS * 4) / 1024.0f / 1024.0f / ((tick_end - tick_start) / 1000.0f);
//  printf("[BENCH] HyperRAM Burst Write Bandwidth: %.2f MB/s\r\n", write_mb_s);


  printf("\r\n=== System Ready (8kHz Mono). Waiting for VAD... ===\r\n");
  /* USER CODE END 2 */

  /* Infinite loop */
  /* USER CODE BEGIN WHILE */



  while (1)
  {
    switch (system_state)
    {
    case STATE_IDLE:
        if (HAL_GPIO_ReadPin(VAD_PORT, VAD_PIN) == VAD_ACTIVE_STATE) {
            printf("VAD: Speech Detected, max %ds recording\r\n", FORCE_RECORD_MS/1000);
            start_recording();
            recording_start_ms = HAL_GetTick();
            vad_low_start_ms = 0;          // 重置 hangover
            system_state = STATE_RECORDING;
        }
        break;

    case STATE_RECORDING:
    {
        uint32_t elapsed = HAL_GetTick() - recording_start_ms;
        uint8_t vad_now = HAL_GPIO_ReadPin(VAD_PORT, VAD_PIN);

        // 每 500ms 打印一次状态
            static uint32_t last_dbg_tick = 0;
            if (HAL_GetTick() - last_dbg_tick > 500) {
                uint32_t remaining = __HAL_DMA_GET_COUNTER(&handle_GPDMA1_Channel2);
                uint32_t samples_so_far = (MAX_RECORD_SAMPLES * 2 - remaining) / 2;
                printf("[REC_DBG] elapsed=%lums, vad=%d, samples=%lu, hangover_ms=%ld\r\n",
                       elapsed, vad_now, samples_so_far,
                       vad_low_start_ms ? (int32_t)(HAL_GetTick() - vad_low_start_ms) : -1);

                // 新增诊断：DMA 是否还在跑
                    printf("[REC_DBG] elapsed=%lums, vad=%d, samples=%lu, hangover_ms=%ld\r\n",
                           elapsed, vad_now, samples_so_far,
                           vad_low_start_ms ? (int32_t)(HAL_GetTick() - vad_low_start_ms) : -1);

                    // 新增：打印 DMA 通道控制寄存器和 SAI CR1
                    // ✅ 正确：CCR 的 bit0 是 EN 位，CSR 是状态
                    printf("[REC_DBG] DMA_CCR=0x%08lX (EN=%lu), DMA_CSR=0x%08lX\r\n",
                           handle_GPDMA1_Channel2.Instance->CCR,
                           handle_GPDMA1_Channel2.Instance->CCR & 1,
                           handle_GPDMA1_Channel2.Instance->CSR);
                    printf("[REC_DBG] SAI_CR1=0x%08lX, SAI_SR=0x%08lX\r\n",
                           SAI1_Block_B->CR1,
                           SAI1_Block_B->SR);

                last_dbg_tick = HAL_GetTick();
            }

        /* 实时更新样本数（调试用，stop_recording 里还会再算一次） */
        uint32_t remaining = __HAL_DMA_GET_COUNTER(&handle_GPDMA1_Channel2);
        recorded_samples = (MAX_RECORD_SAMPLES * 2 - remaining) / 2;

        /* ---- VAD Hangover 逻辑 ---- */
        if (vad_now != VAD_ACTIVE_STATE) {
            if (vad_low_start_ms == 0) {
                vad_low_start_ms = HAL_GetTick();  // 首次检测到 VAD 变低
                printf("VAD: Low detected, hangover %dms started\r\n", VAD_HANGOVER_MS);
            }
        } else {
            if (vad_low_start_ms > 0) {
                printf("VAD: High again, hangover cancelled\r\n");
            }
            vad_low_start_ms = 0;  // 说话继续，取消 hangover
        }

        /* ---- 停止条件（满足任一） ---- */
        uint8_t stop = 0;

        // 1. 录满缓冲区
        if (recorded_samples >= MAX_RECORD_SAMPLES) {
            printf("REC: Buffer full\r\n");
            stop = 1;
        }
        // 2. 超过最大时长
        else if (elapsed >= FORCE_RECORD_MS) {
            printf("REC: Max duration reached\r\n");
            stop = 1;
        }
        // 3. VAD 停超 hangover 时间，且满足最小时长
        else if (vad_low_start_ms > 0 &&
                 (HAL_GetTick() - vad_low_start_ms >= VAD_HANGOVER_MS) &&
                 elapsed >= MIN_RECORD_MS) {
            printf("REC: VAD hangover timeout\r\n");
            stop = 1;
        }

        if (stop) {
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

        // ========== 推理计时开始 ==========
        uint32_t infer_start = HAL_GetTick();
        int proc_ret = ai_voice_process( mono_in_buffer, out_spk1_buffer, out_spk2_buffer, recorded_samples );
        uint32_t infer_ms = HAL_GetTick() - infer_start;
        // ========== 推理计时结束 ==========

        LED0(1);
                if (proc_ret != 0) {
                  printf("[TIME] NPU Inference FAILED after %lu ms\r\n", infer_ms); // ← 修复1：改为 %lu
                  system_state = STATE_IDLE;
                  break;
                }
                printf("[TIME] NPU Inference Done: %lu ms\r\n", infer_ms); // ← 修复2：删掉 infer_cycles，改为 %lu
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

            /* 不要在这里 Abort Block A！start_playback() 里会处理 */
            HAL_SAI_Abort(&hsai_BlockB1);  /* 保险，停掉 RX */

            hsai_BlockB1.State = HAL_SAI_STATE_READY;
            hsai_BlockB1.Lock  = HAL_UNLOCKED;
            if (hsai_BlockB1.hdmarx) {
                hsai_BlockB1.hdmarx->State = HAL_DMA_STATE_READY;
                hsai_BlockB1.hdmarx->Lock  = HAL_UNLOCKED;
            }

            play_cplt = 0;
            start_playback(out_spk2_buffer, recorded_samples);
            system_state = STATE_PLAYING_SPK2;
        }
        break;

    case STATE_PLAYING_SPK2:
        if (play_cplt == 1) {
            play_cplt = 0;
            printf("Playback Finished.\r\n");

            /* ★★★ 播放结束后启动 Dummy TX，保持 Master 时钟不断 ★★★ */
            static int16_t dummy_tx[32] = {0};
            HAL_SAI_Transmit_DMA(&hsai_BlockA1, (uint8_t*)dummy_tx, 32);

            system_state = STATE_IDLE;
        } else if (HAL_GetTick() - playback_start_ms > PLAYBACK_TIMEOUT_MS) {
            printf("SPK2 Playback timeout, return to idle\r\n");

            /* 同样恢复 Dummy TX */
            static int16_t dummy_tx[32] = {0};
            HAL_SAI_Transmit_DMA(&hsai_BlockA1, (uint8_t*)dummy_tx, 32);

            play_cplt = 0;
            system_state = STATE_IDLE;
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
  * @brief RIF Initialization Function
  * @param None
  * @retval None
  */
void MX_RIF_Init(void)
{
  /* USER CODE BEGIN RIF_Init 0 */
  /* USER CODE END RIF_Init 0 */

  __HAL_RCC_RIFSC_CLK_ENABLE();

  // ★★★ NPU RIMC: CID=1, NS+Privilege（官方 Demo 标准配置）★★★
  RIMC_MasterConfig_t RIMC_master = {0};
  RIMC_master.MasterCID = RIF_CID_1;
  RIMC_master.SecPriv = RIF_ATTRIBUTE_NSEC | RIF_ATTRIBUTE_PRIV;
  HAL_RIF_RIMC_ConfigMasterAttributes(RIF_MASTER_INDEX_NPU, &RIMC_master);
  printf("[RIMC] NPU Master CID=1, NS+Priv configured\r\n");

  /* RISUP configuration: 全部统一为 CID=1 可访问，NS+Privilege */
  HAL_RIF_RISC_SetSlaveSecureAttributes(RIF_RISC_PERIPH_INDEX_SAI1,
                                          RIF_ATTRIBUTE_NSEC | RIF_ATTRIBUTE_PRIV);
  HAL_RIF_RISC_SetSlaveSecureAttributes(RIF_RISC_PERIPH_INDEX_I2C2,
                                          RIF_ATTRIBUTE_NSEC | RIF_ATTRIBUTE_PRIV);
  HAL_RIF_RISC_SetSlaveSecureAttributes(RIF_RISC_PERIPH_INDEX_USART1,
                                          RIF_ATTRIBUTE_NSEC | RIF_ATTRIBUTE_PRIV);
  HAL_RIF_RISC_SetSlaveSecureAttributes(RIF_RISC_PERIPH_INDEX_NPU,
                                          RIF_ATTRIBUTE_NSEC | RIF_ATTRIBUTE_PRIV);
  HAL_RIF_RISC_SetSlaveSecureAttributes(RIF_RISC_PERIPH_INDEX_XSPI1,
                                          RIF_ATTRIBUTE_NSEC | RIF_ATTRIBUTE_PRIV);
  HAL_RIF_RISC_SetSlaveSecureAttributes(RIF_RISC_PERIPH_INDEX_XSPI2,
                                          RIF_ATTRIBUTE_NSEC | RIF_ATTRIBUTE_PRIV);

  /* RIF-Aware IPs Config */

  /* set up EXTI configuration */
  HAL_EXTI_ConfigLineAttributes(23, EXTI_LINE_NSEC | EXTI_LINE_PRIV);
  HAL_EXTI_ConfigLineAttributes(28, EXTI_LINE_NSEC | EXTI_LINE_PRIV);

  /* set up PWR configuration */
  HAL_PWR_ConfigAttributes(PWR_ITEM_0, PWR_NSEC_NPRIV);

  /* set up GPIO configuration: 全部 NS+Privilege */
  HAL_GPIO_ConfigPinAttributes(GPIOA, GPIO_PIN_3,  GPIO_PIN_NSEC | GPIO_PIN_PRIV);
  HAL_GPIO_ConfigPinAttributes(GPIOB, GPIO_PIN_0,  GPIO_PIN_NSEC | GPIO_PIN_PRIV);
  HAL_GPIO_ConfigPinAttributes(GPIOB, GPIO_PIN_2,  GPIO_PIN_NSEC | GPIO_PIN_PRIV);
  HAL_GPIO_ConfigPinAttributes(GPIOC, GPIO_PIN_2,  GPIO_PIN_NSEC | GPIO_PIN_PRIV);
  HAL_GPIO_ConfigPinAttributes(GPIOC, GPIO_PIN_6,  GPIO_PIN_NSEC | GPIO_PIN_PRIV);
  HAL_GPIO_ConfigPinAttributes(GPIOC, GPIO_PIN_13, GPIO_PIN_NSEC | GPIO_PIN_PRIV);
  HAL_GPIO_ConfigPinAttributes(GPIOD, GPIO_PIN_1,  GPIO_PIN_NSEC | GPIO_PIN_PRIV);
  HAL_GPIO_ConfigPinAttributes(GPIOD, GPIO_PIN_4,  GPIO_PIN_NSEC | GPIO_PIN_PRIV);
  HAL_GPIO_ConfigPinAttributes(GPIOD, GPIO_PIN_14, GPIO_PIN_NSEC | GPIO_PIN_PRIV);
  HAL_GPIO_ConfigPinAttributes(GPIOE, GPIO_PIN_2,  GPIO_PIN_NSEC | GPIO_PIN_PRIV);
  HAL_GPIO_ConfigPinAttributes(GPIOE, GPIO_PIN_3,  GPIO_PIN_NSEC | GPIO_PIN_PRIV);
  HAL_GPIO_ConfigPinAttributes(GPIOE, GPIO_PIN_5,  GPIO_PIN_NSEC | GPIO_PIN_PRIV);
  HAL_GPIO_ConfigPinAttributes(GPIOE, GPIO_PIN_6,  GPIO_PIN_NSEC | GPIO_PIN_PRIV);
  HAL_GPIO_ConfigPinAttributes(GPIOE, GPIO_PIN_10, GPIO_PIN_NSEC | GPIO_PIN_PRIV);
  HAL_GPIO_ConfigPinAttributes(GPIOE, GPIO_PIN_13, GPIO_PIN_NSEC | GPIO_PIN_PRIV);
  HAL_GPIO_ConfigPinAttributes(GPIOE, GPIO_PIN_14, GPIO_PIN_NSEC | GPIO_PIN_PRIV);
  HAL_GPIO_ConfigPinAttributes(GPIOG, GPIO_PIN_4,  GPIO_PIN_NSEC | GPIO_PIN_PRIV);
  HAL_GPIO_ConfigPinAttributes(GPIOG, GPIO_PIN_6,  GPIO_PIN_NSEC | GPIO_PIN_PRIV);
  HAL_GPIO_ConfigPinAttributes(GPIOG, GPIO_PIN_10, GPIO_PIN_NSEC | GPIO_PIN_PRIV);
  HAL_GPIO_ConfigPinAttributes(GPIOG, GPIO_PIN_11, GPIO_PIN_NSEC | GPIO_PIN_PRIV);
  HAL_GPIO_ConfigPinAttributes(GPION, GPIO_PIN_0,  GPIO_PIN_NSEC | GPIO_PIN_PRIV);
  HAL_GPIO_ConfigPinAttributes(GPION, GPIO_PIN_1,  GPIO_PIN_NSEC | GPIO_PIN_PRIV);
  HAL_GPIO_ConfigPinAttributes(GPION, GPIO_PIN_2,  GPIO_PIN_NSEC | GPIO_PIN_PRIV);
  HAL_GPIO_ConfigPinAttributes(GPION, GPIO_PIN_3,  GPIO_PIN_NSEC | GPIO_PIN_PRIV);
  HAL_GPIO_ConfigPinAttributes(GPION, GPIO_PIN_4,  GPIO_PIN_NSEC | GPIO_PIN_PRIV);
  HAL_GPIO_ConfigPinAttributes(GPION, GPIO_PIN_5,  GPIO_PIN_NSEC | GPIO_PIN_PRIV);
  HAL_GPIO_ConfigPinAttributes(GPION, GPIO_PIN_6,  GPIO_PIN_NSEC | GPIO_PIN_PRIV);
  HAL_GPIO_ConfigPinAttributes(GPION, GPIO_PIN_8,  GPIO_PIN_NSEC | GPIO_PIN_PRIV);
  HAL_GPIO_ConfigPinAttributes(GPION, GPIO_PIN_9,  GPIO_PIN_NSEC | GPIO_PIN_PRIV);
  HAL_GPIO_ConfigPinAttributes(GPION, GPIO_PIN_10, GPIO_PIN_NSEC | GPIO_PIN_PRIV);
  HAL_GPIO_ConfigPinAttributes(GPION, GPIO_PIN_11, GPIO_PIN_NSEC | GPIO_PIN_PRIV);
  HAL_GPIO_ConfigPinAttributes(GPIOO, GPIO_PIN_0,  GPIO_PIN_NSEC | GPIO_PIN_PRIV);
  HAL_GPIO_ConfigPinAttributes(GPIOO, GPIO_PIN_2,  GPIO_PIN_NSEC | GPIO_PIN_PRIV);
  HAL_GPIO_ConfigPinAttributes(GPIOO, GPIO_PIN_4,  GPIO_PIN_NSEC | GPIO_PIN_PRIV);
  HAL_GPIO_ConfigPinAttributes(GPIOO, GPIO_PIN_5,  GPIO_PIN_NSEC | GPIO_PIN_PRIV);
  HAL_GPIO_ConfigPinAttributes(GPIOP, GPIO_PIN_0,  GPIO_PIN_NSEC | GPIO_PIN_PRIV);
  HAL_GPIO_ConfigPinAttributes(GPIOP, GPIO_PIN_1,  GPIO_PIN_NSEC | GPIO_PIN_PRIV);
  HAL_GPIO_ConfigPinAttributes(GPIOP, GPIO_PIN_2,  GPIO_PIN_NSEC | GPIO_PIN_PRIV);
  HAL_GPIO_ConfigPinAttributes(GPIOP, GPIO_PIN_3,  GPIO_PIN_NSEC | GPIO_PIN_PRIV);
  HAL_GPIO_ConfigPinAttributes(GPIOP, GPIO_PIN_4,  GPIO_PIN_NSEC | GPIO_PIN_PRIV);
  HAL_GPIO_ConfigPinAttributes(GPIOP, GPIO_PIN_5,  GPIO_PIN_NSEC | GPIO_PIN_PRIV);
  HAL_GPIO_ConfigPinAttributes(GPIOP, GPIO_PIN_6,  GPIO_PIN_NSEC | GPIO_PIN_PRIV);
  HAL_GPIO_ConfigPinAttributes(GPIOP, GPIO_PIN_7,  GPIO_PIN_NSEC | GPIO_PIN_PRIV);

  /* USER CODE BEGIN RIF_Init 1 */
  /* USER CODE END RIF_Init 1 */

  /* USER CODE BEGIN RIF_Init 2 */
  /* USER CODE END RIF_Init 2 */
}

/**
  * @brief SAI1 Initialization Function
  * @param None
  * @retval None
  */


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
//  GPIO_InitStruct.Pull = GPIO_PULLUP;
  GPIO_InitStruct.Pull = GPIO_PULLDOWN; // 修改这里：改为下拉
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
    // 我们将 MAIR0 的 Index 0 配置为 0x44 (Normal Memory, Non-Cacheable)
    // 0x44 的含义：Outer Non-Cacheable (0x4) + Inner Non-Cacheable (0x4)
    MPU->MAIR0 = (MPU->MAIR0 & ~(0xFFUL << (0 * 8))) | ((uint32_t)0x44 << (0 * 8));

    // 配置 Region 0 用于 HyperRAM
    MPU_InitStruct.Enable = MPU_REGION_ENABLE;
    MPU_InitStruct.Number = MPU_REGION_NUMBER0;
    MPU_InitStruct.BaseAddress = 0x90000000;
    MPU_InitStruct.LimitAddress = 0x92000000; // ★ ARMv8-M 使用 LimitAddress (32MB 边界)
    MPU_InitStruct.AttributesIndex = 0;       // ★ 使用刚才配置的 MAIR0 Index 0
    MPU_InitStruct.AccessPermission = MPU_REGION_ALL_RW; // 全读写权限
    MPU_InitStruct.DisableExec = MPU_INSTRUCTION_ACCESS_DISABLE; // 禁止执行
    MPU_InitStruct.IsShareable = 3;   // 共享属性

    HAL_MPU_ConfigRegion(&MPU_InitStruct);

    // 使能 MPU (开启 HardFault/NMI 访问 和 特权级默认映射)
    HAL_MPU_Enable(MPU_HFNMI_PRIVDEF);
}

static void MPU_Config_HyperRAM_Cacheable(void)
{
    MPU_Region_InitTypeDef MPU_InitStruct = {0};

    HAL_MPU_Disable();

    // MAIR0 Index 0: Write-Back, Write-Allocate, Read-Allocate (0xFF)
    MPU->MAIR0 = (MPU->MAIR0 & ~(0xFFUL << (0 * 8))) | ((uint32_t)0xFF << (0 * 8));

    MPU_InitStruct.Enable = MPU_REGION_ENABLE;
    MPU_InitStruct.Number = MPU_REGION_NUMBER0;
    MPU_InitStruct.BaseAddress = 0x90000000;
    MPU_InitStruct.LimitAddress = 0x92000000;   // 32 MB 空间
    MPU_InitStruct.AttributesIndex = 0;
    MPU_InitStruct.AccessPermission = MPU_REGION_ALL_RW;
    MPU_InitStruct.DisableExec = MPU_INSTRUCTION_ACCESS_DISABLE;
    MPU_InitStruct.IsShareable = 3;

    HAL_MPU_ConfigRegion(&MPU_InitStruct);
    HAL_MPU_Enable(MPU_HFNMI_PRIVDEF);
}

// // ★★★ 替换：HyperRAM 改为 Write-Through Cacheable (0xAA) ★★★
// static void MPU_Config_HyperRAM_Cacheable(void)
// {
//     MPU_Region_InitTypeDef MPU_InitStruct = {0};

//     HAL_MPU_Disable();

//     // MAIR0 Index 0: Normal Memory, Inner/Outer Write-Through (0xAA)
//     // 0xAA = Outer Write-Through (0xA) + Inner Write-Through (0xA)
//     // 对 NPU/CPU 共享内存，Write-Through 比 Write-Back 更安全：
//     // - CPU 写入直接穿透到 HyperRAM，NPU 立即可见
//     // - 无需担心 dirty line 回写延迟
//     // - 与 mpool 中的 "cacheable": "CACHEABLE_ON" 一致
//     MPU->MAIR0 = (MPU->MAIR0 & ~(0xFFUL << (0 * 8))) | ((uint32_t)0xFF << (0 * 8));

//     // 配置 Region 0 用于 HyperRAM
//     MPU_InitStruct.Enable = MPU_REGION_ENABLE;
//     MPU_InitStruct.Number = MPU_REGION_NUMBER0;
//     MPU_InitStruct.BaseAddress = 0x90000000;
//     MPU_InitStruct.LimitAddress = 0x92000000; // 32MB 边界
//     MPU_InitStruct.AttributesIndex = 0;       // 使用 MAIR0 Index 0 (0xAA)
//     MPU_InitStruct.AccessPermission = MPU_REGION_ALL_RW;
//     MPU_InitStruct.DisableExec = MPU_INSTRUCTION_ACCESS_DISABLE;
//     MPU_InitStruct.IsShareable = 3;           // 共享属性，允许多 master 访问

//     HAL_MPU_ConfigRegion(&MPU_InitStruct);

//     // 使能 MPU
//     HAL_MPU_Enable(MPU_HFNMI_PRIVDEF);
// }



// 设为 1 可完全跳过 NPU，直接把输入复制到输出1，输出2静音
// 如果 Bypass 不崩溃而 NPU 崩溃，说明问题在 NPU 运行时/内存权限


static float ai_input[NPU_BLOCK_SAMPLES];
static float ai_out1[NPU_BLOCK_SAMPLES];
static float ai_out2[NPU_BLOCK_SAMPLES];

static void npu_system_config(void)
{
    __HAL_RCC_NPU_CLK_ENABLE();
    __HAL_RCC_NPU_FORCE_RESET();
    __HAL_RCC_NPU_RELEASE_RESET();
    __HAL_RCC_IAC_CLK_ENABLE();
    __HAL_RCC_IAC_FORCE_RESET();
    __HAL_RCC_IAC_RELEASE_RESET();
    npu_cache_init();
    npu_cache_enable();

    // 低功耗时钟配置已注释（不影响性能）
    // LL_BUS_EnableClockLowPower(~0);
    // ...
}


// ==================== 1. start_recording ====================
static void start_recording(void)
{
    recorded_samples = 0;
    rec_start_tick = HAL_GetTick();
    es8388_adda_cfg(0, 1);
    es8388_input_cfg(0);
    es8388_mic_gain(8);
    es8388_alc_ctrl(3, 4, 4);
    es8388_sai_cfg(0, 3);

    HAL_SAI_Abort(&hsai_BlockB1);

    hsai_BlockB1.State = HAL_SAI_STATE_READY;
    hsai_BlockB1.Lock  = HAL_UNLOCKED;
    if (hsai_BlockB1.hdmarx) {
        hsai_BlockB1.hdmarx->State     = HAL_DMA_STATE_READY;
        hsai_BlockB1.hdmarx->Lock      = HAL_UNLOCKED;
        hsai_BlockB1.hdmarx->ErrorCode = HAL_DMA_ERROR_NONE;
    }

    SET_BIT(hsai_BlockA1.Instance->CR1, SAI_xCR1_SAIEN);

    printf("[REC] Block A CR1=0x%08lX (SAIEN=%d, bit17=%d)\r\n",
           hsai_BlockA1.Instance->CR1,
           (int)((hsai_BlockA1.Instance->CR1 >> 16) & 1),
           (int)((hsai_BlockA1.Instance->CR1 >> 17) & 1));
    printf("[REC] Block B CR1=0x%08lX\r\n", hsai_BlockB1.Instance->CR1);

    // ★ 只定义一次 rx_ret
    HAL_StatusTypeDef rx_ret = HAL_SAI_Receive_DMA(&hsai_BlockB1,
                                                   (uint8_t*)record_buffer,
                                                   MAX_RECORD_SAMPLES * 2);
    if (rx_ret != HAL_OK) {
        printf("[REC] RX DMA start FAILED: %d\r\n", rx_ret);
    } else {
        printf("[REC] RX DMA started\r\n");
    }

    HAL_Delay(10);
    uint32_t remaining_check = __HAL_DMA_GET_COUNTER(&handle_GPDMA1_Channel2);
    printf("[REC] Post-start DMA check: remaining=%lu\r\n", remaining_check);
}
// ==================== 3. start_playback ====================
static void start_playback(int16_t *buffer, uint32_t size)
{
    play_cplt = 0;
    playback_start_ms = HAL_GetTick();
    printf("[PLAY] Start playback, size=%lu\r\n", size);

    es8388_adda_cfg(1, 0);   // DAC on, ADC off
    es8388_output_cfg(1, 1);
    es8388_hpvol_set(5);
    es8388_spkvol_set(5);

    es8388_sai_cfg(0, 3);   // 飞利浦 I2S, 16bit

    /* 播放前停止 Block B（保险）和 Block A（准备真实 TX） */
    HAL_SAI_Abort(&hsai_BlockB1);
    HAL_SAI_Abort(&hsai_BlockA1);

    /* 重置句柄状态 */
    hsai_BlockA1.State = HAL_SAI_STATE_READY;
    hsai_BlockA1.Lock  = HAL_UNLOCKED;
    hsai_BlockB1.State = HAL_SAI_STATE_READY;
    hsai_BlockB1.Lock  = HAL_UNLOCKED;

    if (hsai_BlockA1.hdmatx) {
        hsai_BlockA1.hdmatx->State     = HAL_DMA_STATE_READY;
        hsai_BlockA1.hdmatx->Lock        = HAL_UNLOCKED;
        hsai_BlockA1.hdmatx->ErrorCode   = HAL_DMA_ERROR_NONE;
    }
    if (hsai_BlockB1.hdmarx) {
        hsai_BlockB1.hdmarx->State     = HAL_DMA_STATE_READY;
        hsai_BlockB1.hdmarx->Lock      = HAL_UNLOCKED;
        hsai_BlockB1.hdmarx->ErrorCode = HAL_DMA_ERROR_NONE;
    }

    /* 准备双声道数据 */
    for (uint32_t i = 0; i < size; i++) {
        record_buffer[i * 2]     = buffer[i];
        record_buffer[i * 2 + 1] = buffer[i];
    }
    uint32_t play_size = size * 2 * sizeof(int16_t);
    SCB_CleanDCache_by_Addr((uint32_t *)record_buffer, play_size);

    /* 启动真实 TX */
    HAL_StatusTypeDef hal_ret = HAL_SAI_Transmit_DMA(&hsai_BlockA1,
                                                       (uint8_t*)record_buffer,
                                                       size * 2);
    if (hal_ret != HAL_OK) {
        printf("[PLAY] HAL_SAI_Transmit_DMA FAILED: %d\r\n", hal_ret);
    } else {
        printf("[PLAY] DMA started OK\r\n");
    }
}
// ==================== 2. stop_recording ====================
static void stop_recording(void)
{
	uint32_t elapsed_ms = HAL_GetTick() - rec_start_tick;
	    float actual_fs = (float)recorded_samples / (elapsed_ms / 1000.0f);
	    printf("[REC] Actual sample rate: %.0f Hz (expected %d)\r\n", actual_fs, AUDIO_SAMPLE_RATE);
    uint32_t total_dma_items = MAX_RECORD_SAMPLES * 2;
    uint32_t remaining_items = __HAL_DMA_GET_COUNTER(&handle_GPDMA1_Channel2);
    uint32_t transferred_items = total_dma_items - remaining_items;
    recorded_samples = transferred_items / 2;

    /* 只停 RX，保留 Master 时钟继续输出 */
    HAL_SAI_Abort(&hsai_BlockB1);
    /* HAL_SAI_Abort(&hsai_BlockA1);  // ← 注释掉或删掉！ */

    es8388_adda_cfg(0, 0);

    if (recorded_samples > 0) {
        uint32_t record_size = recorded_samples * 2 * sizeof(int16_t);
        SCB_InvalidateDCache_by_Addr((uint32_t *)record_buffer, record_size);
        for (uint32_t i = 0; i < recorded_samples; i++) {
            mono_in_buffer[i] = record_buffer[i * 2];
        }
    }

    printf("[REC] Stop. remaining=%lu, transferred=%lu, samples=%lu\r\n",
           remaining_items, transferred_items, recorded_samples);
}



// 计算 int16 数组的点积 (用于相似度估算)
static int32_t calc_dot_product(int16_t *a, int16_t *b, uint32_t len)
{
  int32_t sum = 0;
  for (uint32_t i = 0; i < len; i++)
  {
    sum += (int32_t)a[i] * (int32_t)b[i];
  }
  return sum;
}

// 核心处理函数
// 核心处理函数
int ai_voice_process(const int16_t *in_data, int16_t *out_spk1, int16_t *out_spk2, uint32_t len)
{
	


    // ========== 防御性检查 ==========
    if (len == 0 || len > MAX_RECORD_SAMPLES) {
        printf("[AI] Invalid len=%lu, skip\r\n", len);
        return -1;
    }

    memset(out_spk1, 0, len * sizeof(int16_t));
    memset(out_spk2, 0, len * sizeof(int16_t));
    memset(prev_ov_spk1, 0, sizeof(prev_ov_spk1));
    memset(prev_ov_spk2, 0, sizeof(prev_ov_spk2));

    uint32_t pos = 0;
    uint8_t is_first_block = 1;
    if (NPU_BYPASS_TEST) {
        printf("[AI] BYPASS MODE: skip NPU, copy input to SPK1, mute SPK2\r\n");
        // 把输入直接复制到 out_spk1（单声道转单声道，直接 memcpy）
        // 注意：in_data 是 int16，out_spk1 也是 int16，直接复制
        memcpy(out_spk1, in_data, len * sizeof(int16_t));
        // out_spk2 保持静音（前面 memset 已过）
        return 0;
    }
    while (pos < len)
    {
        uint32_t valid_len = (pos + NPU_BLOCK_SAMPLES <= len) ?
                              NPU_BLOCK_SAMPLES : (len - pos);
        uint8_t is_full_block = (valid_len == NPU_BLOCK_SAMPLES) ? 1 : 0;

        // ========== 步骤1：int16 → float 归一化 ==========
        for (uint32_t i = 0; i < NPU_BLOCK_SAMPLES; i++) {
            ai_input[i] = (pos + i < len) ?
                          ((float)in_data[pos + i] / 32768.0f) : 0.0f;
        }

        // ========== 步骤2：float → int8 量化 ==========
        for (uint32_t i = 0; i < NPU_BLOCK_SAMPLES; i++) {
            float qf = ai_input[i] / STAI_STREAMING_DPRNN_INT8_STATEFUL_QDQ_IN_1_SCALE;
            int32_t q = (int32_t)(qf + 0.5f);
            if (q > 127) q = 127;
            else if (q < -128) q = -128;
            input_buffer[i] = (int8_t)q;
        }

        // ★★★ 步骤2.5：Cache 维护 —— Clean input，确保 NPU 看到最新数据 ★★★
        // input_buffer 在 HyperRAM (Cacheable)，CPU 写入后数据在 DCache
        // Clean 把 DCache 内容刷到 HyperRAM，NPU 才能读到
        SCB_CleanDCache_by_Addr(
            (uint32_t *)input_buffer,
            CACHE_ALIGN_SIZE(NPU_BLOCK_SAMPLES)
        );
        __DSB();

        // ========== 步骤3：NPU 推理 ==========

        // ========== 步骤3：NPU 推理 ==========
        printf("[AI] NPU run start, pos=%lu/%lu\r\n", pos, len);

        // ★ 改用 HAL_GetTick 测量真实物理时间（不受 WFI 休眠影响）
        uint32_t npu_start_tick = HAL_GetTick();

        stai_return_code ret = stai_streaming_dprnn_int8_stateful_qdq_run(network, STAI_MODE_SYNC);

        uint32_t npu_end_tick = HAL_GetTick();
        uint32_t npu_ms = npu_end_tick - npu_start_tick; // 真实耗时
        printf("[AI] NPU run done, ret=%d, real_time=%lu ms\r\n", ret, npu_ms);




        if (ret != STAI_SUCCESS) {
            printf("[AI] NPU run failed: %d, error=%d\r\n",
                   ret, stai_streaming_dprnn_int8_stateful_qdq_get_error(network));
            return -1;
        }

        // ★★★ 步骤3.5：Cache 维护 —— Invalidate output，确保 CPU 读到 NPU 最新写入 ★★★
        // output1/output2 在 HyperRAM (Cacheable)，NPU 通过 AXI 写入后
        // CPU DCache 可能持旧值，Invalidate 强制从 HyperRAM 重新加载
        SCB_InvalidateDCache_by_Addr(
            (uint32_t *)output1_buffer,
            CACHE_ALIGN_SIZE(NPU_BLOCK_SAMPLES * sizeof(float))
        );
        SCB_InvalidateDCache_by_Addr(
            (uint32_t *)output2_buffer,
            CACHE_ALIGN_SIZE(NPU_BLOCK_SAMPLES * sizeof(float))
        );
        __DSB();

        // ========== 步骤4：拷贝输出到内部 RAM（栈/静态数组）==========
        memcpy(ai_out1, output1_buffer, NPU_BLOCK_SAMPLES * sizeof(float));
        memcpy(ai_out2, output2_buffer, NPU_BLOCK_SAMPLES * sizeof(float));

        // ========== 步骤5：float → int16 反量化 ==========
        for (uint32_t i = 0; i < NPU_BLOCK_SAMPLES; i++) {
            curr_int_out1[i] = (int16_t)(fmaxf(-1.0f, fminf(1.0f, ai_out1[i])) * 32767.0f);
            curr_int_out2[i] = (int16_t)(fmaxf(-1.0f, fminf(1.0f, ai_out2[i])) * 32767.0f);
        }

        // ========== 步骤6：排列不变性检查 ==========
        if (!is_first_block && is_full_block) {
            int16_t *curr_ov1 = &curr_int_out1[NPU_STRIDE_SAMPLES];
            int16_t *curr_ov2 = &curr_int_out2[NPU_STRIDE_SAMPLES];

            int32_t d11 = abs(calc_dot_product(curr_ov1, prev_ov_spk1, NPU_OVERLAP_SAMPLES));
            int32_t d12 = abs(calc_dot_product(curr_ov1, prev_ov_spk2, NPU_OVERLAP_SAMPLES));
            int32_t d21 = abs(calc_dot_product(curr_ov2, prev_ov_spk1, NPU_OVERLAP_SAMPLES));
            int32_t d22 = abs(calc_dot_product(curr_ov2, prev_ov_spk2, NPU_OVERLAP_SAMPLES));

            if ((d12 + d21) > (d11 + d22)) {
                for (uint32_t i = 0; i < NPU_BLOCK_SAMPLES; i++) {
                    int16_t tmp = curr_int_out1[i];
                    curr_int_out1[i] = curr_int_out2[i];
                    curr_int_out2[i] = tmp;
                }
            }
        }

        // ========== 步骤7：Overlap-Add ==========
        for (uint32_t i = 0; i < valid_len; i++) {
            if (i < NPU_STRIDE_SAMPLES) {
                out_spk1[pos + i] = curr_int_out1[i];
                out_spk2[pos + i] = curr_int_out2[i];
            } else {
                out_spk1[pos + i] = (out_spk1[pos + i] / 2) + (curr_int_out1[i] / 2);
                out_spk2[pos + i] = (out_spk2[pos + i] / 2) + (curr_int_out2[i] / 2);
            }
        }

        // ========== 步骤8：更新 overlap 缓存 ==========
        if (is_full_block) {
            memcpy(prev_ov_spk1, &curr_int_out1[NPU_STRIDE_SAMPLES],
                   NPU_OVERLAP_SAMPLES * sizeof(int16_t));
            memcpy(prev_ov_spk2, &curr_int_out2[NPU_STRIDE_SAMPLES],
                   NPU_OVERLAP_SAMPLES * sizeof(int16_t));
            is_first_block = 0;
        }

        pos += NPU_STRIDE_SAMPLES;
    }

    return 0;
}




void HAL_SAI_RxHalfCpltCallback(SAI_HandleTypeDef *hsai)
{
  if(hsai->Instance == SAI1_Block_B) recorded_samples = MAX_RECORD_SAMPLES / 2;
}

void HAL_SAI_RxCpltCallback(SAI_HandleTypeDef *hsai)
{
  if(hsai->Instance == SAI1_Block_B) recorded_samples = MAX_RECORD_SAMPLES;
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
