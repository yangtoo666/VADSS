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

static HyperRAM_ObjectTypeDef HyperRAMObject = {0}; // ★ 必须加回这一行！


// ★ 保留原有的指针声明！后续代码还要用！
static stai_network *network = NULL;
static int8_t *input_buffer = NULL;
static float *output1_buffer = NULL;
static float *output2_buffer = NULL;

// ★ NPU 上下文和 IO 缓冲强制放入外部 RAM (.EXTRAM)
__attribute__((aligned(32))) static uint8_t network_context_buffer[STAI_STREAMING_DPRNN_INT8_STATEFUL_QDQ_CONTEXT_SIZE] __attribute__((section(".EXTRAM")));
__attribute__((aligned(32))) static int8_t npu_input_buffer[8000] __attribute__((section(".EXTRAM")));
__attribute__((aligned(32))) static float npu_output1_buffer[8000] __attribute__((section(".EXTRAM")));
__attribute__((aligned(32))) static float npu_output2_buffer[8000] __attribute__((section(".EXTRAM")));


// ★ 大改：移除指针，改为强制分配到外部 RAM (.EXTRAM) 的全局数组
// static uint8_t *activations = NULL;
__attribute__((aligned(32))) static uint8_t activations_buffer[STAI_STREAMING_DPRNN_INT8_STATEFUL_QDQ_ACTIVATIONS_SIZE] __attribute__((section(".EXTRAM")));

// ★ 大改：音频 DMA 和算法缓冲区也非常大，全部强制放入外部 RAM
// static int16_t *record_buffer = NULL;
// static int16_t *mono_in_buffer = NULL;
// static int16_t *out_spk1_buffer = NULL;
// static int16_t *out_spk2_buffer = NULL;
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
static void MX_XSPI1_Init(void);
void MX_XSPI2_Init(void);
static void MX_USART1_UART_Init(void);
static void MX_I2C2_Init(void);
static void MX_SAI1_Init(void);
static void MX_CACHEAXI_Init(void);
void MX_RIF_Init(void);

static void npu_address_space_test(void);

/* USER CODE BEGIN PFP */
static void npu_system_config(void);
static void start_recording(void);
static void stop_recording(void);
static void start_playback(int16_t *buffer, uint32_t size);
int ai_voice_process(const int16_t *in_data, int16_t *out_spk1, int16_t *out_spk2, uint32_t len);
static void MPU_Config_HyperRAM_NoCache(void);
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

//int main(void)
//{
//  /* USER CODE BEGIN 1 */
//  // ★ 2. 【测试用】暂时删掉 while(wait_for_debugger)，先测心跳灯
//  /* USER CODE END 1 */
//	/* 第一行必须重定位向量表 */
//SCB->VTOR = 0x70100400;
//  // ★ 3. 必须先初始化 HAL 和 GPIO，才能用 HAL_Delay 和 点灯
//  SystemCoreClockUpdate();
//  HAL_Init();
//  SystemCoreClockUpdate();
//
//  MX_GPIO_Init();
//  led_init(); // 提前初始化 LED
//
//  // ★ 4. 【新增】心跳灯：快速闪烁 5 次，证明 FSBL 成功跳转！
//  for(int i = 0; i < 5; i++)
//  {
//      LED0(0);  // 亮
//      HAL_Delay(100);
//      LED0(1);  // 灭
//      HAL_Delay(100);
//  }
//  HAL_Delay(2000);
//  for(int i = 0; i < 5; i++)
//   {
//       LED0(0);  // 亮
//       HAL_Delay(100);
//       LED0(1);  // 灭
//       HAL_Delay(100);
//   }
//  /* Initialize all configured peripherals */
//  MX_GPDMA1_Init();
//
//  // ★ 5. 必须先初始化 XSPI 外设
////  MX_XSPI1_Init();
//  // MX_XSPI2_Init(); // 如果需要用外部Flash再开
//
//  // ★ 6. 映射 HyperRAM，让 0x90000000 变成合法地址
////  HyperRAM_Init(&HyperRAMObject, &hxspi1);
////  HyperRAM_EnableMemoryMappedMode(&HyperRAMObject);
//
//  // ★ 7. 手动清零 EXTRAM 段
//  uint32_t extram_size = (uint32_t)&__eextram - (uint32_t)&__sextram;
//  if (extram_size > 0) {
//      memset((void*)&__sextram, 0, extram_size);
//  }
//
//  // ★ 8. 现在 0x90000000 已经安全可用，开启 Cache！
//  SCB_EnableICache();
//  SCB_EnableDCache();
//
//  // ★ 9. 其他外设初始化
//  MX_USART1_UART_Init();
//  MX_I2C2_Init();
//  MX_SAI1_Init();
//  MX_CACHEAXI_Init();
//  MX_RIF_Init();
//
//  /* USER CODE BEGIN 2 */
//  // ★ 关键修复：重新映射 HyperRAM
//  HyperRAM_Init(&HyperRAMObject, &hxspi1);
//  HyperRAM_EnableMemoryMappedMode(&HyperRAMObject);
//
//
//  uart_init(115200);
//  npu_system_config();
//
//  // 3.1 分配网络上下文
//  network = (stai_network*)network_context_buffer; // ★ 改为直接指向 EXTRAM 数组
//
//   // 3.2 分配输入 / 输出缓冲区
//   // input_buffer = (int8_t*)malloc(8000);
//   // output1_buffer = (float*)malloc(8000 * sizeof(float));
//   // output2_buffer = (float*)malloc(8000 * sizeof(float));
//   input_buffer = npu_input_buffer;         // ★ 改为直接指向 EXTRAM 数组
//   output1_buffer = npu_output1_buffer;     // ★ 改为直接指向 EXTRAM 数组
//   output2_buffer = npu_output2_buffer;     // ★ 改为直接指向 EXTRAM 数组
//
//
//  // 3.4 初始化网络
//  if (stai_streaming_dprnn_int8_stateful_qdq_init(network) != STAI_SUCCESS) { printf("Network init fail\r\n"); while(1); }
//
//  // 3.5 设置权重
//  const stai_ptr weights_ptr = (stai_ptr)g_streaming_dprnn_int8_stateful_qdq_weights_array;
//  if (stai_streaming_dprnn_int8_stateful_qdq_set_weights(network, &weights_ptr, 1) != STAI_SUCCESS) { printf("Set weights fail\r\n"); while(1); }
//
//  // 3.6 设置输入 / 输出缓冲区
//  stai_ptr inp_ptrs[] = { (stai_ptr)input_buffer };
//  stai_ptr out_ptrs[] = { (stai_ptr)output1_buffer, (stai_ptr)output2_buffer };
//  if (stai_streaming_dprnn_int8_stateful_qdq_set_inputs(network, inp_ptrs, 1) != STAI_SUCCESS ||
//      stai_streaming_dprnn_int8_stateful_qdq_set_outputs(network, out_ptrs, 2) != STAI_SUCCESS) { printf("Set IO fail\r\n"); while(1); }
//
//  // 3.7 设置激活缓冲区
//  stai_ptr act_ptrs[] = { (stai_ptr)activations_buffer };
//  if (stai_streaming_dprnn_int8_stateful_qdq_set_activations(network, act_ptrs, 1) != STAI_SUCCESS) { printf("Set activations fail\r\n"); while(1); }
//
//  // 3.8 检查错误
//  if (stai_streaming_dprnn_int8_stateful_qdq_get_error(network) != STAI_SUCCESS) { printf("Init error\r\n"); while(1); }
//
//  es8388_init();
//  printf("System Ready (8kHz Mono). Waiting for VAD...\r\n");
//  /* USER CODE END 2 */
//
//  /* Infinite loop */
//  /* USER CODE BEGIN WHILE */
//  while (1)
//  {
//    switch (system_state)
//    {
//      case STATE_IDLE:
//        if (HAL_GPIO_ReadPin(VAD_PORT, VAD_PIN) == VAD_ACTIVE_STATE)
//        {
//          printf("VAD: Speech Detected\r\n");
//          start_recording();
//          system_state = STATE_RECORDING;
//        }
//        break;
//
//      case STATE_RECORDING:
//        if (HAL_GPIO_ReadPin(VAD_PORT, VAD_PIN) != VAD_ACTIVE_STATE || recorded_samples >= MAX_RECORD_SAMPLES)
//        {
//          printf("VAD: Speech Ended. Samples: %lu\r\n", recorded_samples);
//          stop_recording();
//          system_state = STATE_PROCESSING;
//        }
//        break;
//
//      case STATE_PROCESSING:
//        printf("NPU Processing...\r\n");
//        LED0(0);
//        if (recorded_samples < 1000)
//        {
//          printf("Audio too short, skip.\r\n");
//          system_state = STATE_IDLE;
//          break;
//        }
//        ai_voice_process(mono_in_buffer, out_spk1_buffer, out_spk2_buffer, recorded_samples);
//        LED0(1);
//        printf("NPU Done. Playing SPK1...\r\n");
//        start_playback(out_spk1_buffer, recorded_samples);
//        system_state = STATE_PLAYING_SPK1;
//        break;
//
//      case STATE_PLAYING_SPK1:
//        if (play_cplt == 1)
//        {
//          play_cplt = 0;
//          printf("Playing SPK2...\r\n");
//          start_playback(out_spk2_buffer, recorded_samples);
//          system_state = STATE_PLAYING_SPK2;
//        }
//        break;
//
//      case STATE_PLAYING_SPK2:
//        if (play_cplt == 1)
//        {
//          play_cplt = 0;
//          printf("Playback Finished.\r\n");
//          system_state = STATE_IDLE;
//        }
//        break;
//    }
//  }
//    /* USER CODE END WHILE */
//
//    /* USER CODE BEGIN 3 */
//
//  /* USER CODE END 3 */
//}
int main(void)
{
  /* USER CODE BEGIN 1 */
  /* 第一行必须重定位向量表 */
  SCB->VTOR = 0x70100400;

  /* 必须先初始化 HAL 和 GPIO */
  SystemCoreClockUpdate();
  HAL_Init();
  SystemCoreClockUpdate();

  DWT_Init();
  MX_GPIO_Init();
  led_init(); // 提前初始化 LED


  // ★★★ 必须在开启 DCache 前配置 MPU！★★★
     MPU_Config_HyperRAM_NoCache();
  // ★★★ 关键修复1：把串口初始化提前！这样才能尽早看到打印 ★★★
  MX_GPDMA1_Init();
  MX_USART1_UART_Init();
  uart_init(115200);

  printf("\r\n========================================\r\n");
  printf("Appli: VTOR & HAL & UART Init OK!\r\n");
  printf("========================================\r\n");

  // 心跳灯：快速闪烁 5 次，证明 FSBL 成功跳转
  for(int i = 0; i < 5; i++) {
    LED0(0); // 亮
    HAL_Delay(100);
    LED0(1); // 灭
    HAL_Delay(100);
  }
  printf("Appli: Heartbeat 1 Done\r\n");

  HAL_Delay(1000);

  for(int i = 0; i < 5; i++) {
    LED0(0); // 亮
    HAL_Delay(100);
    LED0(1); // 灭
    HAL_Delay(100);
  }
  printf("Appli: Heartbeat 2 Done\r\n");



  // 3. 测试读写
  printf("Appli: Testing HyperRAM R/W at 0x90000000...\r\n");
  *(volatile uint32_t *)0x90000000 = 0xAAAA5555; // 尝试写入
  volatile uint32_t test_val = *(volatile uint32_t *)0x90000000; // 读回
  printf("Appli: HyperRAM R/W value: %08lX (Expect 0xAAAA5555)\r\n", test_val);

//  // 4. 安全清零 EXTRAM 段 (★先只清 1KB 测试！不要一上来就清 24MB★)
//  uint32_t extram_size = (uint32_t)&__eextram - (uint32_t)&__sextram;
//  printf("Appli: Clearing EXTRAM (0x%p, %lu bytes)...\r\n", &__sextram, extram_size);
//
//  // ★ 测试阶段：强制只清前 1KB，防止长时间死机看不到结果
//  uint32_t clear_size = (extram_size > 1024) ? 1024 : extram_size;
//
//  volatile uint32_t *p = (volatile uint32_t *)&__sextram;
//  for (uint32_t i = 0; i < clear_size / 4; i++) {
//    p[i] = 0;
//  }
//  printf("Appli: EXTRAM 1KB Test Cleared OK!\r\n");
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

      // ★ 每块写完强制刷Cache到硬件
      SCB_CleanDCache_by_Addr((uint32_t *)p, clear_words * 4);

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


//  // ★★★ 关键修复2：恢复 XSPI1 初始化，但不碰 XSPI2！ ★★★
//  // XSPI2 正在 XIP 给 CPU 取代码，绝对不能重新初始化它！
//  MX_XSPI1_Init();
//  printf("Appli: XSPI1 Hardware Init OK\r\n");
//
//  // ★★★ 关键修复3：必须映射 HyperRAM，否则 0x90000000 是死区 ★★★
//  if (HyperRAM_Init(&HyperRAMObject, &hxspi1) != HAL_OK) {
//    printf("Appli: HyperRAM Init FAIL!\r\n");
//    Error_Handler();
//  }
//  if (HyperRAM_EnableMemoryMappedMode(&HyperRAMObject) != HAL_OK) {
//    printf("Appli: HyperRAM Map FAIL!\r\n");
//    Error_Handler();
//  }
//  printf("Appli: HyperRAM Mapped to 0x90000000 OK!\r\n");

//  // ★ 现在 0x90000000 安全了，可以清零 EXTRAM 段了
//  uint32_t extram_size = (uint32_t)&__eextram - (uint32_t)&__sextram;
//  printf("Appli: Clearing EXTRAM (0x%p, %lu bytes)...\r\n", &__sextram, extram_size);
//  if (extram_size > 0) {
//    memset((void*)&__sextram, 0, extram_size);
//  }
//  printf("Appli: EXTRAM Cleared OK!\r\n");

  // 开启 Cache
  SCB_EnableICache();
  SCB_EnableDCache();
  MX_CACHEAXI_Init();
  printf("Appli: Cache Enabled\r\n");

  // 其他外设初始化
  MX_I2C2_Init();
  MX_SAI1_Init();
  MX_RIF_Init();
  printf("Appli: Peripherals Init Done\r\n");

  /* USER CODE BEGIN 2 */
  // NPU 配置

  // ★★★ NPU 地址空间一致性测试 ★★★

  npu_system_config();
  npu_address_space_test();
  printf("[DEBUG] Context size: %lu\n", (uint32_t)STAI_STREAMING_DPRNN_INT8_STATEFUL_QDQ_CONTEXT_SIZE);
  printf("[DEBUG] Activations size: %lu\n", (uint32_t)STAI_STREAMING_DPRNN_INT8_STATEFUL_QDQ_ACTIVATIONS_SIZE);
  printf("[DEBUG] sizeof(activations_buffer): %u\n", (unsigned int)sizeof(activations_buffer));
  printf("Appli: NPU Config Done\r\n");

  // 3.1 分配网络上下文

  printf("[NPU_INIT] sizeof(stai_network) = %u\n", (unsigned)sizeof(stai_network));

  void *test_heap = malloc(4096);
  printf("[HEAP_TEST] malloc(4096) = %p\n", test_heap);
  if (test_heap) {
      memset(test_heap, 0xAA, 4096);
      free(test_heap);
      printf("[HEAP_TEST] OK\n");
  } else {
      printf("[HEAP_TEST] FAIL - heap not available!\n");
  }
  network = (stai_network*)network_context_buffer;
  input_buffer = npu_input_buffer;
  output1_buffer = npu_output1_buffer;
  output2_buffer = npu_output2_buffer;



  // ★★★ 新增：NPU 初始化阶段全面体检 ★★★
    printf("\r\n[NPU_INIT] ====== Buffer Layout Check ======\r\n");
    printf("[NPU_INIT] Context      @ %p, size=%u, end=%p\r\n",
           network, (unsigned)STAI_STREAMING_DPRNN_INT8_STATEFUL_QDQ_CONTEXT_SIZE,
           (uint8_t*)network + STAI_STREAMING_DPRNN_INT8_STATEFUL_QDQ_CONTEXT_SIZE);
    printf("[NPU_INIT] Input        @ %p, size=%u\r\n", input_buffer, 8000);
    printf("[NPU_INIT] Output1      @ %p, size=%u\r\n", output1_buffer, (unsigned)(8000*sizeof(float)));
    printf("[NPU_INIT] Output2      @ %p, size=%u\r\n", output2_buffer, (unsigned)(8000*sizeof(float)));
    printf("[NPU_INIT] Activations  @ %p, size=%u\r\n", activations_buffer, (unsigned)sizeof(activations_buffer));
    printf("[NPU_INIT] Weights      @ %p, size=%u\r\n",
           g_streaming_dprnn_int8_stateful_qdq_weights_array,
           (unsigned)sizeof(g_streaming_dprnn_int8_stateful_qdq_weights_array));

    // 检查是否在 HyperRAM 区域 (0x90000000 起，假设 32MB)
    #define HYPERRAM_START 0x90000000
    #define HYPERRAM_SIZE  (32*1024*1024)
    #define HYPERRAM_END   (HYPERRAM_START + HYPERRAM_SIZE)

    uint8_t buf_ok = 1;
    if ((uint32_t)network < HYPERRAM_START || (uint32_t)network >= HYPERRAM_END) {
        printf("[NPU_INIT] ERROR: Context NOT in HyperRAM!\r\n"); buf_ok=0;
    }
    if ((uint32_t)input_buffer < HYPERRAM_START || (uint32_t)input_buffer >= HYPERRAM_END) {
        printf("[NPU_INIT] ERROR: Input NOT in HyperRAM!\r\n"); buf_ok=0;
    }
    if ((uint32_t)output1_buffer < HYPERRAM_START || (uint32_t)output1_buffer >= HYPERRAM_END) {
        printf("[NPU_INIT] ERROR: Output1 NOT in HyperRAM!\r\n"); buf_ok=0;
    }
    if ((uint32_t)activations_buffer < HYPERRAM_START || (uint32_t)activations_buffer >= HYPERRAM_END) {
        printf("[NPU_INIT] ERROR: Activations NOT in HyperRAM!\r\n"); buf_ok=0;
    }
    if (buf_ok) printf("[NPU_INIT] All buffers inside HyperRAM: PASS\r\n");

    // 检查 32 字节对齐（Cache 维护的硬性要求）
    uint8_t align_ok = 1;
    if ((uint32_t)network & 0x1F)       { printf("[NPU_INIT] ERROR: Context align=%u (need 32)\r\n", (unsigned)((uint32_t)network & 0x1F)); align_ok=0; }
    if ((uint32_t)input_buffer & 0x1F)  { printf("[NPU_INIT] ERROR: Input align=%u (need 32)\r\n", (unsigned)((uint32_t)input_buffer & 0x1F)); align_ok=0; }
    if ((uint32_t)output1_buffer & 0x1F){ printf("[NPU_INIT] ERROR: Output1 align=%u (need 32)\r\n", (unsigned)((uint32_t)output1_buffer & 0x1F)); align_ok=0; }
    if ((uint32_t)output2_buffer & 0x1F){ printf("[NPU_INIT] ERROR: Output2 align=%u (need 32)\r\n", (unsigned)((uint32_t)output2_buffer & 0x1F)); align_ok=0; }
    if ((uint32_t)activations_buffer & 0x1F) { printf("[NPU_INIT] ERROR: Activations align=%u (need 32)\r\n", (unsigned)((uint32_t)activations_buffer & 0x1F)); align_ok=0; }
    if (align_ok) printf("[NPU_INIT] All buffers 32-byte aligned: PASS\r\n");



    // 检查权重数组有效性（防止被链接器优化掉或放错段）
        // ✅ 正确的代码：按字节访问，不越界
        const uint8_t *weights_bytes = (const uint8_t *)g_streaming_dprnn_int8_stateful_qdq_weights_array;
        const uint32_t weights_size = sizeof(g_streaming_dprnn_int8_stateful_qdq_weights_array);

        printf("[NPU_INIT] Weights[0..3] = %02X %02X %02X %02X\n",
               weights_bytes[0], weights_bytes[1], weights_bytes[2], weights_bytes[3]);

        printf("[NPU_INIT] Weights last 4 bytes = %02X %02X %02X %02X\n",
               weights_bytes[weights_size-4], weights_bytes[weights_size-3],
               weights_bytes[weights_size-2], weights_bytes[weights_size-1]);

        uint32_t weights_crc = 0;
        for (uint32_t i = 0; i < weights_size; i++) {
            weights_crc += weights_bytes[i];
        }
        printf("[NPU_INIT] Weights checksum: %lu\n", weights_crc);


    // 3.4 初始化网络
    stai_return_code ret = stai_streaming_dprnn_int8_stateful_qdq_init(network);
    printf("[NPU_INIT] init() returned %d (expect %d)\r\n", ret, STAI_SUCCESS);
    if (ret != STAI_SUCCESS) {
        printf("Appli: Network init fail, error=%d\r\n", stai_streaming_dprnn_int8_stateful_qdq_get_error(network));
        while(1);
    }

    // 3.5 设置权重
    const stai_ptr weights_ptr = (stai_ptr)g_streaming_dprnn_int8_stateful_qdq_weights_array;
    ret = stai_streaming_dprnn_int8_stateful_qdq_set_weights(network, &weights_ptr, 1);
    printf("[NPU_INIT] set_weights() returned %d\r\n", ret);
    if (ret != STAI_SUCCESS) { printf("Appli: Set weights fail\r\n"); while(1); }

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
    // 3.8 检查错误
    ret = stai_streaming_dprnn_int8_stateful_qdq_get_error(network);
    printf("[NPU_INIT] get_error() = %d (expect %d)\r\n", ret, STAI_SUCCESS);
    if (ret != STAI_SUCCESS) {
        printf("Appli: NPU Init error\r\n");
        while(1);
    }

    // ★★★ 关键：初始化阶段 Clean 所有配置缓冲区 ★★★
    // init/set_weights/set_inputs/set_outputs/set_activations 这些函数
    // 通过 CPU 写入了 network_context_buffer 中的张量描述符（含地址/维度等）
    // 必须把这些数据从 DCache 推到 HyperRAM，NPU 才能正确读取！


    // 1) Clean context buffer（张量描述符、运行状态都在这里）
    SCB_CleanDCache_by_Addr(
        (uint32_t *)network_context_buffer,
        CACHE_ALIGN_SIZE(STAI_STREAMING_DPRNN_INT8_STATEFUL_QDQ_CONTEXT_SIZE)
    );

    // 2) Clean activations buffer（初始状态全零，但 NPU 可能依赖初始值）
    SCB_CleanDCache_by_Addr(
        (uint32_t *)activations_buffer,
        CACHE_ALIGN_SIZE(STAI_STREAMING_DPRNN_INT8_STATEFUL_QDQ_ACTIVATIONS_SIZE)
    );

    // 3) Clean input buffer（虽然此时内容无意义，但确保一致性）
    SCB_CleanDCache_by_Addr(
        (uint32_t *)npu_input_buffer,
        CACHE_ALIGN_SIZE(8000)
    );

    // 4) Clean output buffer（确保 NPU 写入前是干净状态）
    SCB_CleanDCache_by_Addr(
        (uint32_t *)npu_output1_buffer,
        CACHE_ALIGN_SIZE(8000 * sizeof(float))
    );
    SCB_CleanDCache_by_Addr(
        (uint32_t *)npu_output2_buffer,
        CACHE_ALIGN_SIZE(8000 * sizeof(float))
    );

    // 内存屏障：确保以上所有 Clean 操作真正完成
    __DSB();
    __ISB();
    printf("[NPU_INIT] All setup done. Full Cache Clean + DSB/ISB executed.\r\n");


  es8388_init();
  printf("Appli: ES8388 Codec Init OK\r\n");



  printf("\r\n=== System Ready (8kHz Mono). Waiting for VAD... ===\r\n");
  /* USER CODE END 2 */

  /* Infinite loop */
  /* USER CODE BEGIN WHILE */

  // 在 main() 初始化最后、while(1) 之前：
  printf("[NPU_TEST] Running single block with zeros...\r\n");
  memset(input_buffer, 0, 8000);

  // ★★★ run() 前：Clean 所有 CPU 写过、NPU 要读的缓冲区 ★★★

  // 1) 输入数据
  SCB_CleanDCache_by_Addr((uint32_t *)npu_input_buffer, CACHE_ALIGN_SIZE(8000));

  // 2) 网络上下文（NPU 从中读取当前运行状态/张量指针）
  SCB_CleanDCache_by_Addr(
      (uint32_t *)network_context_buffer,
      CACHE_ALIGN_SIZE(STAI_STREAMING_DPRNN_INT8_STATEFUL_QDQ_CONTEXT_SIZE)
  );

  // 3) 激活缓冲区（stateful 模型会读取上一帧的激活状态）
  SCB_CleanDCache_by_Addr(
      (uint32_t *)activations_buffer,
      CACHE_ALIGN_SIZE(STAI_STREAMING_DPRNN_INT8_STATEFUL_QDQ_ACTIVATIONS_SIZE)
  );

  __DSB();  // 确保 Clean 全部完成

  ret = stai_streaming_dprnn_int8_stateful_qdq_run(network, STAI_MODE_SYNC);

  __DSB();  // 确保 NPU 写入完成
  __ISB();

  if (ret != STAI_SUCCESS) {
      printf("[NPU_TEST] run() ERROR: %d\r\n", stai_streaming_dprnn_int8_stateful_qdq_get_error(network));
      while(1);
  }

  // ★★★ run() 后：Invalidate 所有 NPU 写过、CPU 要读的缓冲区 ★★★

  // 1) 输出缓冲区（CPU 要读取推理结果）
  SCB_InvalidateDCache_by_Addr(
      (uint32_t *)npu_output1_buffer,
      CACHE_ALIGN_SIZE(8000 * sizeof(float))
  );
  SCB_InvalidateDCache_by_Addr(
      (uint32_t *)npu_output2_buffer,
      CACHE_ALIGN_SIZE(8000 * sizeof(float))
  );

  // 2) 网络上下文（NPU 运行后更新了 stateful 状态，下一帧要用）
  SCB_InvalidateDCache_by_Addr(
      (uint32_t *)network_context_buffer,
      CACHE_ALIGN_SIZE(STAI_STREAMING_DPRNN_INT8_STATEFUL_QDQ_CONTEXT_SIZE)
  );

  // 3) 激活缓冲区（NPU 运行后写入了新的激活值，下一帧要用）
  SCB_InvalidateDCache_by_Addr(
      (uint32_t *)activations_buffer,
      CACHE_ALIGN_SIZE(STAI_STREAMING_DPRNN_INT8_STATEFUL_QDQ_ACTIVATIONS_SIZE)
  );

  __DSB();  // 确保 Invalidate 全部完成


  printf("[NPU_TEST] Output1[0]=%f, Output2[0]=%f\r\n",
         output1_buffer[0], output2_buffer[0]);
  printf("[NPU_TEST] Single block OK!\r\n");

  while (1)
  {
    switch (system_state)
    {
      case STATE_IDLE:
        if (HAL_GPIO_ReadPin(VAD_PORT, VAD_PIN) == VAD_ACTIVE_STATE) {
          printf("VAD: Speech Detected\r\n");
          start_recording();
          system_state = STATE_RECORDING;
        }
        break;

      case STATE_RECORDING:
        if (HAL_GPIO_ReadPin(VAD_PORT, VAD_PIN) != VAD_ACTIVE_STATE || recorded_samples >= MAX_RECORD_SAMPLES) {
          printf("VAD: Speech Ended. Samples: %lu\r\n", recorded_samples);
          stop_recording();
          system_state = STATE_PROCESSING;
        }
        break;

      case STATE_PROCESSING:
        printf("NPU Processing...\r\n");
        LED0(0);
        if (recorded_samples < 1000) {
          printf("Audio too short, skip.\r\n");
          system_state = STATE_IDLE;
          break;
        }
        ai_voice_process(mono_in_buffer, out_spk1_buffer, out_spk2_buffer, recorded_samples);
        LED0(1);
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
        }
        break;

      case STATE_PLAYING_SPK2:
        if (play_cplt == 1) {
          play_cplt = 0;
          printf("Playback Finished.\r\n");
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
  HAL_RIF_RISC_SetSlaveSecureAttributes(RIF_RISC_PERIPH_INDEX_XSPI1,
                                        RIF_ATTRIBUTE_SEC | RIF_ATTRIBUTE_PRIV);

  // ★★★ 关键修复：XSPI2 必须允许 NPU 访问，否则权重读取会总线错误 ★★★
  HAL_RIF_RISC_SetSlaveSecureAttributes(RIF_RISC_PERIPH_INDEX_XSPI2,
                                        RIF_ATTRIBUTE_SEC | RIF_ATTRIBUTE_PRIV);

  // ★★★ 还需要检查：HyperRAM 内存区域本身的 RIF 配置 ★★★
      // 在 STM32N6 上，某些内存区域有专门的 RIF 控制
      // 如果 HyperRAM 地址范围 (0x90000000~0x91FFFFFF) 被配置为仅 CPU 可访问，
      // NPU 的 DMA 请求会被拒绝 → 总线错误 → HardFault！

      // ★★★ 新增：确保 NPU 作为 master 可以发起对外部存储器的访问 ★★★
      // 检查 RIMC (Resource Isolation Master Controller) 配置
      // NPU master 的 CID 和安全属性必须与 XSPI1 slave 允许的匹配
      RIMC_MasterConfig_t npu_master_cfg = {0};
      npu_master_cfg.MasterCID = RIF_CID_1;     // 与 XSPI1 slave 的 CID 匹配
      npu_master_cfg.SecPriv = RIF_ATTRIBUTE_SEC | RIF_ATTRIBUTE_PRIV;  // 安全+特权
      HAL_RIF_RIMC_ConfigMasterAttributes(RIF_MASTER_INDEX_NPU, &npu_master_cfg);

//      // ★★★ 新增：检查 DMA master 的 RIF 配置 ★★★
//      // GPDMA1 Channel1/2 也需要访问 HyperRAM（音频DMA）
//      RIMC_MasterConfig_t dma_master_cfg = {0};
//      dma_master_cfg.MasterCID = RIF_CID_1;
//      dma_master_cfg.SecPriv = RIF_ATTRIBUTE_SEC | RIF_ATTRIBUTE_PRIV;
//      HAL_RIF_RIMC_ConfigMasterAttributes(RIF_MASTER_INDEX_GPDMA1, &dma_master_cfg);

  /* USER CODE END RIF_Init 1 */
  /* USER CODE BEGIN RIF_Init 2 */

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
  /* USER CODE END SAI1_Init 1 */
  hsai_BlockA1.Instance = SAI1_Block_A;
  hsai_BlockA1.Init.Protocol = SAI_FREE_PROTOCOL;
  hsai_BlockA1.Init.AudioMode = SAI_MODEMASTER_TX;
  hsai_BlockA1.Init.DataSize = SAI_DATASIZE_16;
  hsai_BlockA1.Init.FirstBit = SAI_FIRSTBIT_MSB;
  hsai_BlockA1.Init.ClockStrobing = SAI_CLOCKSTROBING_FALLINGEDGE;
  hsai_BlockA1.Init.Synchro = SAI_ASYNCHRONOUS;
  hsai_BlockA1.Init.OutputDrive = SAI_OUTPUTDRIVE_ENABLE;
  hsai_BlockA1.Init.NoDivider = SAI_MASTERDIVIDER_ENABLE;
  hsai_BlockA1.Init.FIFOThreshold = SAI_FIFOTHRESHOLD_1QF;
  hsai_BlockA1.Init.AudioFrequency = SAI_AUDIO_FREQUENCY_44K;
  hsai_BlockA1.Init.SynchroExt = SAI_SYNCEXT_DISABLE;
  hsai_BlockA1.Init.MckOutput = SAI_MCK_OUTPUT_ENABLE;
  hsai_BlockA1.Init.MonoStereoMode = SAI_STEREOMODE;
  hsai_BlockA1.Init.CompandingMode = SAI_NOCOMPANDING;
  hsai_BlockA1.Init.TriState = SAI_OUTPUT_NOTRELEASED;
  hsai_BlockA1.Init.PdmInit.Activation = DISABLE;
  hsai_BlockA1.Init.PdmInit.MicPairsNbr = 1;
  hsai_BlockA1.Init.PdmInit.ClockEnable = SAI_PDM_CLOCK1_ENABLE;
  hsai_BlockA1.FrameInit.FrameLength = 32;
  hsai_BlockA1.FrameInit.ActiveFrameLength = 16;
  hsai_BlockA1.FrameInit.FSDefinition = SAI_FS_CHANNEL_IDENTIFICATION;
  hsai_BlockA1.FrameInit.FSPolarity = SAI_FS_ACTIVE_LOW;
  hsai_BlockA1.FrameInit.FSOffset = SAI_FS_BEFOREFIRSTBIT;
  hsai_BlockA1.SlotInit.FirstBitOffset = 0;
  hsai_BlockA1.SlotInit.SlotSize = SAI_SLOTSIZE_16B;
  hsai_BlockA1.SlotInit.SlotNumber = 2;
  hsai_BlockA1.SlotInit.SlotActive = 0x00000003;
  if (HAL_SAI_Init(&hsai_BlockA1) != HAL_OK)
  {
    Error_Handler();
  }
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
  hsai_BlockB1.FrameInit.ActiveFrameLength = 1;
  hsai_BlockB1.FrameInit.FSDefinition = SAI_FS_STARTFRAME;
  hsai_BlockB1.FrameInit.FSPolarity = SAI_FS_ACTIVE_LOW;
  hsai_BlockB1.FrameInit.FSOffset = SAI_FS_FIRSTBIT;
  hsai_BlockB1.SlotInit.FirstBitOffset = 0;
  hsai_BlockB1.SlotInit.SlotSize = SAI_SLOTSIZE_16B;
  hsai_BlockB1.SlotInit.SlotNumber = 2;
  hsai_BlockB1.SlotInit.SlotActive = 0x00000003;
  if (HAL_SAI_Init(&hsai_BlockB1) != HAL_OK)
  {
    Error_Handler();
  }
  /* USER CODE BEGIN SAI1_Init 2 */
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

static void npu_address_space_test(void)
  {
      printf("\r\n[NPU_ADDR_TEST] ====== Address Space Consistency Test ======\r\n");

      // 测试1：CPU 和 NPU 是否都能看到 HyperRAM
      // 方法：通过 NPU 读取已知值，看输出是否一致
      // 先在 input_buffer 写入已知的量化值
      for (int i = 0; i < NPU_BLOCK_SAMPLES; i++) {
          npu_input_buffer[i] = (int8_t)(i & 0xFF);
      }
      SCB_CleanDCache_by_Addr((uint32_t *)npu_input_buffer, CACHE_ALIGN_SIZE(NPU_BLOCK_SAMPLES));
      __DSB();

      // CPU 侧读回验证
      SCB_InvalidateDCache_by_Addr((uint32_t *)npu_input_buffer, CACHE_ALIGN_SIZE(NPU_BLOCK_SAMPLES));
      __DSB();

      uint32_t cpu_sum = 0;
      for (int i = 0; i < NPU_BLOCK_SAMPLES; i++) {
          cpu_sum += (uint8_t)npu_input_buffer[i];
      }
      printf("[NPU_ADDR_TEST] CPU readback sum of input: 0x%08lX\r\n", cpu_sum);

      // 测试2：检查 NPU 的 RIF 权限 —— 读取 RISC 配置
      // NPU 作为 master 和 slave 的 RIF 属性
      printf("[NPU_ADDR_TEST] RIF config for NPU: SEC|PRIV (set in MX_RIF_Init)\r\n");

      // 测试3：检查 HyperRAM (XSPI1) 的 RIF 权限
      // ★★★ 这是最容易遗漏的！XSPI1 的 RIF slave 必须允许 NPU 访问！★★★
      printf("[NPU_ADDR_TEST] ⚠️ Checking XSPI1 RIF config...\r\n");
      printf("[NPU_ADDR_TEST] Current RIF for XSPI1: set in MX_RIF_Init as SEC|PRIV\r\n");
      // 如果 NPU master 的 CID 与 XSPI1 slave 允许的 CID 不匹配，NPU 无法访问 HyperRAM！

      // 测试4：直接在 HyperRAM 上做 NPU 可见的写入测试
      // 在 activations_buffer 的特定位置写入魔数
      uint32_t *act_words = (uint32_t *)activations_buffer;
      act_words[0] = 0xDEADBEEF;
      act_words[1] = 0xCAFEBABE;
      SCB_CleanDCache_by_Addr((uint32_t *)activations_buffer, 64);
      __DSB();

      // 立即从同一地址读回（绕过Cache）
      SCB_InvalidateDCache_by_Addr((uint32_t *)activations_buffer, 64);
      __DSB();

      printf("[NPU_ADDR_TEST] HyperRAM write/read: 0x%08lX 0x%08lX (expect DEADBEEF CAFEBABE)\r\n",
             act_words[0], act_words[1]);

      if (act_words[0] != 0xDEADBEEF || act_words[1] != 0xCAFEBABE) {
          printf("[NPU_ADDR_TEST] ❌ HyperRAM write/read MISMATCH! RAM is unreliable!\r\n");
      } else {
          printf("[NPU_ADDR_TEST] ✅ HyperRAM write/read OK\r\n");
      }

      // 测试5：检查链接器分配的所有 .EXTRAM 缓冲区是否都在合法范围
      printf("[NPU_ADDR_TEST] Buffer address range check:\r\n");
      #define CHECK_ADDR(name, ptr, size) do { \
          uint32_t _s = (uint32_t)(ptr); \
          uint32_t _e = _s + (size) - 1; \
          uint8_t _in_ram = (_s >= 0x90000000 && _e < 0x92000000); \
          uint8_t _aligned = ((_s & 0x1F) == 0); \
          printf("[NPU_ADDR_TEST]   %-25s: 0x%08lX~0x%08lX  RAM=%s  Align32=%s\r\n", \
                 name, _s, _e, _in_ram?"✅":"❌", _aligned?"✅":"❌"); \
      } while(0)

      CHECK_ADDR("network_context", network_context_buffer, STAI_STREAMING_DPRNN_INT8_STATEFUL_QDQ_CONTEXT_SIZE);
      CHECK_ADDR("npu_input", npu_input_buffer, 8000);
      CHECK_ADDR("npu_output1", npu_output1_buffer, 8000*sizeof(float));
      CHECK_ADDR("npu_output2", npu_output2_buffer, 8000*sizeof(float));
      CHECK_ADDR("activations", activations_buffer, STAI_STREAMING_DPRNN_INT8_STATEFUL_QDQ_ACTIVATIONS_SIZE);
      CHECK_ADDR("record_buf", record_buffer, sizeof(record_buffer));
      CHECK_ADDR("mono_in", mono_in_buffer, sizeof(mono_in_buffer));
      CHECK_ADDR("out_spk1", out_spk1_buffer, sizeof(out_spk1_buffer));
      CHECK_ADDR("out_spk2", out_spk2_buffer, sizeof(out_spk2_buffer));

      // 测试6：★★★ 检查 Weights 所在的 Flash 区域 NPU 是否可访问 ★★★
      uint32_t w_addr = (uint32_t)g_streaming_dprnn_int8_stateful_qdq_weights_array;
      printf("[NPU_ADDR_TEST] Weights at 0x%08lX\r\n", w_addr);
      if ((w_addr & 0xFF000000) == 0x70000000) {
          printf("[NPU_ADDR_TEST] Weights in XIP Flash (0x7xxxxxxx) - NPU can access via XSPI2\r\n");
      } else if ((w_addr & 0xFF000000) == 0x90000000) {
          printf("[NPU_ADDR_TEST] Weights in HyperRAM - NPU can access via XSPI1\r\n");
      } else {
          printf("[NPU_ADDR_TEST] ⚠️ Weights in unexpected region! NPU may not reach it!\r\n");
      }

      printf("[NPU_ADDR_TEST] ====== Test Complete ======\r\n\r\n");
  }



// 设为 1 可完全跳过 NPU，直接把输入复制到输出1，输出2静音
// 如果 Bypass 不崩溃而 NPU 崩溃，说明问题在 NPU 运行时/内存权限
#define NPU_BYPASS_TEST 0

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
}

static void start_recording(void)
{
  recorded_samples = 0;
  es8388_adda_cfg(1, 0);
  es8388_input_cfg(0);
  es8388_mic_gain(8);
  es8388_alc_ctrl(3, 4, 4);

  HAL_SAI_DeInit(&hsai_BlockA1);
  HAL_SAI_DeInit(&hsai_BlockB1);
  es8388_sai_clock_config(AUDIO_SAMPLE_RATE);

  // 底层I2S依然配成双通道保证时钟正常
  es8388_sai_init_rx(2, AUDIO_SAMPLE_RATE, BITS_PER_SAMPLE);
  HAL_SAI_Receive_DMA(&hsai_BlockB1, (uint8_t*)record_buffer, MAX_RECORD_SAMPLES * 2);
}

//static void stop_recording(void)
//{
//  HAL_SAI_Abort(&hsai_BlockB1);
//  es8388_adda_cfg(0, 0);
//
//  uint32_t record_size = recorded_samples * 2 * sizeof(int16_t);
//  SCB_InvalidateDCache_by_Addr((uint32_t *)record_buffer, record_size);
//
//  // 从双声道中提取单声道 (取左声道)
//  for (uint32_t i = 0; i < recorded_samples; i++)
//  {
//    mono_in_buffer[i] = record_buffer[i * 2];
//  }
//}

static void stop_recording(void) {
    HAL_SAI_Abort(&hsai_BlockB1);
    es8388_adda_cfg(0, 0);

    // ★ 核心修复：通过 DMA 计数器计算真实录音长度
    // 总共要传输 MAX_RECORD_SAMPLES * 2 个半字
    uint32_t total_dma_items = MAX_RECORD_SAMPLES * 2;
    // 获取 DMA 还剩下多少未传输
    uint32_t remaining_items = __HAL_DMA_GET_COUNTER(&handle_GPDMA1_Channel2);
    // 计算已经传输的半字数
    uint32_t transferred_items = total_dma_items - remaining_items;
    // 双声道转单声道，除以2
    recorded_samples = transferred_items / 2;

    uint32_t record_size = recorded_samples * 2 * sizeof(int16_t);

    if (record_size > 0) {
        SCB_InvalidateDCache_by_Addr((uint32_t *)record_buffer, record_size);
        // 从双声道中提取单声道 (取左声道)
        for (uint32_t i = 0; i < recorded_samples; i++) {
            mono_in_buffer[i] = record_buffer[i * 2];
        }
    }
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
int ai_voice_process(const int16_t *in_data, int16_t *out_spk1, int16_t *out_spk2, uint32_t len)
{
    printf("[AI_PROC] >>> Enter. len=%lu\r\n", len);

    memset(out_spk1, 0, len * sizeof(int16_t));
    memset(out_spk2, 0, len * sizeof(int16_t));
    memset(prev_ov_spk1, 0, sizeof(prev_ov_spk1));
    memset(prev_ov_spk2, 0, sizeof(prev_ov_spk2));
    printf("[AI_PROC] Step 1: Memset OK\r\n");

    uint32_t pos = 0;
    uint8_t is_first_block = 1;
    int block_idx = 0;

    while (pos < len) {
        uint32_t valid_len = (pos + NPU_BLOCK_SAMPLES <= len) ? NPU_BLOCK_SAMPLES : (len - pos);
        uint8_t is_full_block = (valid_len == NPU_BLOCK_SAMPLES) ? 1 : 0;

        printf("[AI_PROC] Block %d: pos=%lu, valid_len=%lu, is_full=%d\r\n",
               block_idx, pos, valid_len, is_full_block);

        // 1. 截取数据并转 float
        for (uint32_t i = 0; i < NPU_BLOCK_SAMPLES; i++) {
            ai_input[i] = (pos + i < len) ? ((float)in_data[pos + i] / 32768.0f) : 0.0f;
        }
        printf("[AI_PROC] Block %d: Step 2 - Float OK. ai_input[0]=%f\r\n", block_idx, ai_input[0]);

        // 2.1 量化为 int8
        for (uint32_t i = 0; i < NPU_BLOCK_SAMPLES; i++) {
            float val = ai_input[i];
            float qf = val / STAI_STREAMING_DPRNN_INT8_STATEFUL_QDQ_IN_1_SCALE;
            int32_t q = (int32_t)(qf + 0.5f);
            if (q > 127) q = 127;
            else if (q < -128) q = -128;
            input_buffer[i] = (int8_t)q;
        }
        printf("[AI_PROC] Block %d: Step 3 - Quantize OK. input_buffer[0..3]=%d %d %d %d\r\n",
               block_idx, input_buffer[0], input_buffer[1], input_buffer[2], input_buffer[3]);

//        // ★★★ 关键：写入 NPU 前清理 DCache，确保 NPU 读到最新数据
//        // 注意：地址和大小必须 32 字节对齐（前面已修复 aligned(32)）
//        SCB_CleanDCache_by_Addr((uint32_t *)input_buffer, NPU_BLOCK_SAMPLES * sizeof(int8_t));
//        __DSB();  // 确保 Cache Clean 完成

        printf("[AI_PROC] Block %d: Step 4 - Before NPU Run. input_buffer=%p, network=%p\r\n",
               block_idx, input_buffer, network);

        // 2.2 执行推理（同步模式）
#if NPU_BYPASS_TEST
        // 完全绕过 NPU，模拟直通
        for (int i = 0; i < NPU_BLOCK_SAMPLES; i++) {
            ai_out1[i] = ai_input[i];   // 输出1 = 输入
            ai_out2[i] = 0.0f;          // 输出2 = 静音
        }
        printf("[AI_PROC] Block %d: BYPASS MODE (no NPU run)\r\n", block_idx);
        __DSB();
#else
// ★★★ 真正的 NPU 推理 + 边界调试 ★★★

// ──────────────────────────────────────────────
// 阶段1：NPU运行前 —— 检查 NPU 要读的所有地址是否可访问
// ──────────────────────────────────────────────
printf("\r\n[NPU_BOUNDARY] ===== PRE-RUN CHECK =====\r\n");

// 1.1 检查关键缓冲区地址范围
printf("[NPU_BOUNDARY] Input      : %p ~ %p\r\n",
       input_buffer, (uint8_t*)input_buffer + NPU_BLOCK_SAMPLES - 1);
printf("[NPU_BOUNDARY] Output1    : %p ~ %p\r\n",
       output1_buffer, (uint8_t*)output1_buffer + NPU_BLOCK_SAMPLES*sizeof(float) - 1);
printf("[NPU_BOUNDARY] Output2    : %p ~ %p\r\n",
       output2_buffer, (uint8_t*)output2_buffer + NPU_BLOCK_SAMPLES*sizeof(float) - 1);
printf("[NPU_BOUNDARY] Context    : %p ~ %p\r\n",
       network, (uint8_t*)network + STAI_STREAMING_DPRNN_INT8_STATEFUL_QDQ_CONTEXT_SIZE - 1);
printf("[NPU_BOUNDARY] Activations: %p ~ %p\r\n",
       activations_buffer, (uint8_t*)activations_buffer + STAI_STREAMING_DPRNN_INT8_STATEFUL_QDQ_ACTIVATIONS_SIZE - 1);
printf("[NPU_BOUNDARY] Weights    : %p ~ %p\r\n",
       g_streaming_dprnn_int8_stateful_qdq_weights_array,
       (uint8_t*)g_streaming_dprnn_int8_stateful_qdq_weights_array +
       sizeof(g_streaming_dprnn_int8_stateful_qdq_weights_array) - 1);

// 1.2 ★★★ 核心：从网络上下文中提取所有张量描述符，看 NPU 内部用了什么地址 ★★★
// STAI 网络上下文的前面部分通常包含一个张量表，每个条目包含 {地址, 大小, 维度...}
// 这里我们暴力扫描，寻找看起来像 HyperRAM 地址 (0x90xxxxxx) 的指针
{
    uint32_t *ctx_words = (uint32_t *)network;
    uint32_t ctx_size_words = STAI_STREAMING_DPRNN_INT8_STATEFUL_QDQ_CONTEXT_SIZE / 4;
    uint32_t hyperram_ptrs_found = 0;
    uint32_t flash_ptrs_found = 0;
    uint32_t sram_ptrs_found = 0;

    printf("[NPU_BOUNDARY] --- Scanning context for embedded pointers ---\r\n");
    for (uint32_t i = 0; i < ctx_size_words; i++) {
        uint32_t val = ctx_words[i];
        // 检查是否看起来像 HyperRAM 指针
        if ((val & 0xFF000000) == 0x90000000) {
            printf("[NPU_BOUNDARY]   ctx[%lu] = 0x%08lX  (HyperRAM ptr!)\r\n", i, val);
            hyperram_ptrs_found++;
        }
        // 检查是否看起来像 Flash 指针 (XIP区域)
        else if ((val & 0xFF000000) == 0x70000000 ||
                 (val & 0xFF000000) == 0x60000000) {
            if (flash_ptrs_found < 5) {  // 只打印前5个，避免刷屏
                printf("[NPU_BOUNDARY]   ctx[%lu] = 0x%08lX  (Flash/XIP ptr)\r\n", i, val);
            }
            flash_ptrs_found++;
        }
        // 检查是否看起来像 SRAM 指针
        else if ((val & 0xFF000000) == 0x20000000 ||
                 (val & 0xFF000000) == 0x30000000) {
            printf("[NPU_BOUNDARY]   ctx[%lu] = 0x%08lX  (SRAM ptr! ← NPU能访问吗?)\r\n", i, val);
            sram_ptrs_found++;
        }
    }
    printf("[NPU_BOUNDARY] Scan done: %lu HyperRAM, %lu Flash, %lu SRAM pointers found\r\n",
           hyperram_ptrs_found, flash_ptrs_found, sram_ptrs_found);

    // ★★★ 关键警告：如果 NPU 内部张量地址指向 SRAM，而 NPU 无权访问 SRAM → 崩溃！
    if (sram_ptrs_found > 0) {
        printf("[NPU_BOUNDARY] ⚠️ WARNING: NPU context has SRAM pointers! NPU may not have access!\r\n");
    }
}

// 1.3 ★ 测试 NPU 是否真的能访问 HyperRAM：在关键地址写入魔数，然后让 NPU 读取验证
{
    // 在 input_buffer 写入特殊模式
    for (int i = 0; i < 8; i++) {
        input_buffer[i] = (int8_t)(0x5A + i);  // 写入可识别的模式
    }
    SCB_CleanDCache_by_Addr((uint32_t *)input_buffer, CACHE_ALIGN_SIZE(NPU_BLOCK_SAMPLES));
    __DSB();

    // 从 HyperRAM 物理地址直接读回（绕过Cache验证）
    // 注意：这只能验证CPU侧，NPU侧需要通过推理结果间接验证
    volatile int8_t *check_ptr = (volatile int8_t *)input_buffer;
    printf("[NPU_BOUNDARY] Input RAM verify: ");
    for (int i = 0; i < 8; i++) {
        printf("%02X ", (unsigned)(uint8_t)check_ptr[i]);
    }
    printf("\r\n");
}

// ──────────────────────────────────────────────
// 阶段2：Cache 维护 —— NPU运行前
// ──────────────────────────────────────────────
printf("[NPU_BOUNDARY] Cache maintenance BEFORE run...\r\n");

// Clean: CPU写过的数据推到RAM，让NPU能读到
SCB_CleanDCache_by_Addr((uint32_t *)input_buffer,
                        CACHE_ALIGN_SIZE(NPU_BLOCK_SAMPLES));

// ★★★ 关键修复：对 context 和 activations，必须先 Invalidate 再 Clean ★★★
// 原因：如果上一帧NPU写入了新值到RAM，但DCache里还有旧的脏行，
// Clean会把旧值覆盖掉NPU的新值！
// 正确顺序：Invalidate(丢弃CPU旧缓存) → 此时CPU读会从RAM取新值 → Clean(写回)

// Context buffer
SCB_InvalidateDCache_by_Addr(
    (uint32_t *)network_context_buffer,
    CACHE_ALIGN_SIZE(STAI_STREAMING_DPRNN_INT8_STATEFUL_QDQ_CONTEXT_SIZE)
);
SCB_CleanDCache_by_Addr(
    (uint32_t *)network_context_buffer,
    CACHE_ALIGN_SIZE(STAI_STREAMING_DPRNN_INT8_STATEFUL_QDQ_CONTEXT_SIZE)
);

// Activations buffer（★这是NPU→CPU边界的关键！）
SCB_InvalidateDCache_by_Addr(
    (uint32_t *)activations_buffer,
    CACHE_ALIGN_SIZE(STAI_STREAMING_DPRNN_INT8_STATEFUL_QDQ_ACTIVATIONS_SIZE)
);
SCB_CleanDCache_by_Addr(
    (uint32_t *)activations_buffer,
    CACHE_ALIGN_SIZE(STAI_STREAMING_DPRNN_INT8_STATEFUL_QDQ_ACTIVATIONS_SIZE)
);

// ★★★ 新增：Clean output buffers（确保NPU写入前是干净状态）★★★
SCB_CleanDCache_by_Addr(
    (uint32_t *)npu_output1_buffer,
    CACHE_ALIGN_SIZE(NPU_BLOCK_SAMPLES * sizeof(float))
);
SCB_CleanDCache_by_Addr(
    (uint32_t *)npu_output2_buffer,
    CACHE_ALIGN_SIZE(NPU_BLOCK_SAMPLES * sizeof(float))
);

__DSB();
printf("[NPU_BOUNDARY] Cache Clean done. DSB executed.\r\n");

// ──────────────────────────────────────────────
// 阶段3：执行 NPU 推理
// ──────────────────────────────────────────────
printf("[NPU_BOUNDARY] Calling run()...\r\n");

// ★ 记录运行前的 NPU 状态寄存器（如果可访问）
volatile uint32_t npu_status_before = 0;
// 如果有NPU寄存器头文件: npu_status_before = NPU->ISR;
printf("[NPU_BOUNDARY] Pre-run state logged.\r\n");

stai_return_code ret = stai_streaming_dprnn_int8_stateful_qdq_run(network, STAI_MODE_SYNC);

__DSB();  // 确保NPU写入完成
__ISB();

printf("[NPU_BOUNDARY] run() returned %d\r\n", ret);

if (ret != STAI_SUCCESS) {
    printf("[NPU_BOUNDARY] run() FAILED! get_error=%d\r\n",
           stai_streaming_dprnn_int8_stateful_qdq_get_error(network));

    // ★★★ 错误时 dump context 前64字节 ★★★
    printf("[NPU_BOUNDARY] Context dump (first 64 bytes):\r\n");
    uint8_t *ctx_bytes = (uint8_t *)network;
    for (int i = 0; i < 64; i++) {
        printf("%02X ", ctx_bytes[i]);
        if ((i + 1) % 16 == 0) printf("\r\n");
    }
    return -1;
}

// ──────────────────────────────────────────────
// 阶段4：NPU运行后 —— 检查中间激活是否一致
// ──────────────────────────────────────────────
printf("[NPU_BOUNDARY] ===== POST-RUN CHECK =====\r\n");

// ★★★ 必须先 Invalidate！否则CPU读的是DCache里的旧数据 ★★★
SCB_InvalidateDCache_by_Addr(
    (uint32_t *)npu_output1_buffer,
    CACHE_ALIGN_SIZE(NPU_BLOCK_SAMPLES * sizeof(float))
);
SCB_InvalidateDCache_by_Addr(
    (uint32_t *)npu_output2_buffer,
    CACHE_ALIGN_SIZE(NPU_BLOCK_SAMPLES * sizeof(float))
);
SCB_InvalidateDCache_by_Addr(
    (uint32_t *)network_context_buffer,
    CACHE_ALIGN_SIZE(STAI_STREAMING_DPRNN_INT8_STATEFUL_QDQ_CONTEXT_SIZE)
);
SCB_InvalidateDCache_by_Addr(
    (uint32_t *)activations_buffer,
    CACHE_ALIGN_SIZE(STAI_STREAMING_DPRNN_INT8_STATEFUL_QDQ_ACTIVATIONS_SIZE)
);
__DSB();

// 检查输出是否合理（全零/NaN 说明 NPU 没有真正写入）
printf("[NPU_BOUNDARY] Output1[0..4] = %f %f %f %f %f\r\n",
       output1_buffer[0], output1_buffer[1], output1_buffer[2],
       output1_buffer[3], output1_buffer[4]);
printf("[NPU_BOUNDARY] Output2[0..4] = %f %f %f %f %f\r\n",
       output2_buffer[0], output2_buffer[1], output2_buffer[2],
       output2_buffer[3], output2_buffer[4]);

// ★★★ 核心：检查 activations 中是否有 NaN 或全零（指示NPU未正确写入）★★★
{
    float *act_floats = (float *)activations_buffer;
    uint32_t act_float_count = STAI_STREAMING_DPRNN_INT8_STATEFUL_QDQ_ACTIVATIONS_SIZE / 4;
    uint32_t nan_count = 0;
    uint32_t zero_count = 0;
    uint32_t nonzero_count = 0;

    // 采样检查（不全扫，太慢）
    uint32_t sample_step = (act_float_count > 1000) ? act_float_count / 100 : 1;
    for (uint32_t i = 0; i < act_float_count; i += sample_step) {
        if (isnan(act_floats[i])) nan_count++;
        else if (act_floats[i] == 0.0f) zero_count++;
        else nonzero_count++;
    }

    printf("[NPU_BOUNDARY] Activations stats (sampled): nonzero=%lu, zero=%lu, nan=%lu\r\n",
           nonzero_count, zero_count, nan_count);

    if (nan_count > 0) {
        printf("[NPU_BOUNDARY] ⚠️ NaN in activations! NPU computation is corrupted!\r\n");
    }
    if (nonzero_count == 0) {
        printf("[NPU_BOUNDARY] ⚠️ All activations zero! NPU may not have written to HyperRAM!\r\n");
        // 这意味着NPU写了，但CPU没看到 → 地址空间不一致或Cache问题
    }
}

// ★★★ 再次扫描 context 中的指针，看NPU是否修改了内部地址 ★★★
{
    uint32_t *ctx_words = (uint32_t *)network;
    printf("[NPU_BOUNDARY] Context first 16 words after run:\r\n");
    for (int i = 0; i < 16; i++) {
        printf("  ctx[%d] = 0x%08lX\r\n", i, ctx_words[i]);
    }
}

// 拷贝到内部 RAM
memcpy(ai_out1, output1_buffer, NPU_BLOCK_SAMPLES * sizeof(float));
memcpy(ai_out2, output2_buffer, NPU_BLOCK_SAMPLES * sizeof(float));
printf("[NPU_BOUNDARY] Copy to internal RAM OK. ai_out1[0]=%f\r\n", ai_out1[0]);
#endif

        // ==== 以下代码 Bypass 和正常模式共用 ====

        // 3. float 转 int16
        for (uint32_t i = 0; i < NPU_BLOCK_SAMPLES; i++) {
            curr_int_out1[i] = (int16_t)(fmaxf(-1.0f, fminf(1.0f, ai_out1[i])) * 32767.0f);
            curr_int_out2[i] = (int16_t)(fmaxf(-1.0f, fminf(1.0f, ai_out2[i])) * 32767.0f);
        }
        printf("[AI_PROC] Block %d: Step 7 - int16 conversion OK\r\n", block_idx);

        // 4. 排列不变性检查
        if (!is_first_block && is_full_block) {
            int16_t *curr_ov1 = &curr_int_out1[NPU_STRIDE_SAMPLES];
            int16_t *curr_ov2 = &curr_int_out2[NPU_STRIDE_SAMPLES];

            int32_t d11 = abs(calc_dot_product(curr_ov1, prev_ov_spk1, NPU_OVERLAP_SAMPLES));
            int32_t d12 = abs(calc_dot_product(curr_ov1, prev_ov_spk2, NPU_OVERLAP_SAMPLES));
            int32_t d21 = abs(calc_dot_product(curr_ov2, prev_ov_spk1, NPU_OVERLAP_SAMPLES));
            int32_t d22 = abs(calc_dot_product(curr_ov2, prev_ov_spk2, NPU_OVERLAP_SAMPLES));

            int32_t trace_sim = d11 + d22;
            int32_t cross_sim = d12 + d21;
            printf("[AI_PROC] Block %d: Step 8 - Permutation. trace=%ld, cross=%ld\r\n",
                   block_idx, trace_sim, cross_sim);
            if (cross_sim > trace_sim) {
                printf("[AI_PROC] Block %d: Swapping outputs!\r\n", block_idx);
                for (uint32_t i = 0; i < NPU_BLOCK_SAMPLES; i++) {
                    int16_t tmp = curr_int_out1[i];
                    curr_int_out1[i] = curr_int_out2[i];
                    curr_int_out2[i] = tmp;
                }
            }
        }

        // 5. Overlap-Add
        for (uint32_t i = 0; i < valid_len; i++) {
            if (i < NPU_STRIDE_SAMPLES) {
                out_spk1[pos + i] = curr_int_out1[i];
                out_spk2[pos + i] = curr_int_out2[i];
            } else {
                out_spk1[pos + i] = (out_spk1[pos + i] / 2) + (curr_int_out1[i] / 2);
                out_spk2[pos + i] = (out_spk2[pos + i] / 2) + (curr_int_out2[i] / 2);
            }
        }
        printf("[AI_PROC] Block %d: Step 9 - Overlap-Add OK\r\n", block_idx);

        // 6. 更新上一块的 overlap 缓存 (为下一块准备)
        if (is_full_block) {
            memcpy(prev_ov_spk1, &curr_int_out1[NPU_STRIDE_SAMPLES], NPU_OVERLAP_SAMPLES * sizeof(int16_t));
            memcpy(prev_ov_spk2, &curr_int_out2[NPU_STRIDE_SAMPLES], NPU_OVERLAP_SAMPLES * sizeof(int16_t));
            is_first_block = 0;
        }

        pos += NPU_STRIDE_SAMPLES;
        block_idx++;
    }

    printf("[AI_PROC] <<< Exit. Success.\r\n");
    return 0;
}

//int ai_voice_process(const int16_t *in_data, int16_t *out_spk1, int16_t *out_spk2, uint32_t len)
//{
//  memset(out_spk1, 0, len * sizeof(int16_t));
//  memset(out_spk2, 0, len * sizeof(int16_t));
//
//  // 清空历史 overlap 缓存
//  memset(prev_ov_spk1, 0, sizeof(prev_ov_spk1));
//  memset(prev_ov_spk2, 0, sizeof(prev_ov_spk2));
//
//  uint32_t pos = 0;
//  uint8_t is_first_block = 1;
//
//  while (pos < len)
//  {
//    uint32_t valid_len = (pos + NPU_BLOCK_SAMPLES <= len) ? NPU_BLOCK_SAMPLES : (len - pos);
//    uint8_t is_full_block = (valid_len == NPU_BLOCK_SAMPLES) ? 1 : 0;
//
//    // 1. 截取数据并转 float (不足一块补零)
//    for (uint32_t i = 0; i < NPU_BLOCK_SAMPLES; i++)
//    {
//      ai_input[i] = (pos + i < len) ? ((float)in_data[pos + i] / 32768.0f) : 0.0f;
//    }
//
//    // -------------------------------------------------
//    // -------------------------------------------------
//    // 2. 真正的 NPU 推理
//
//    // 2.1 将 float 输入量化为 int8
//    for (uint32_t i = 0; i < NPU_BLOCK_SAMPLES; i++)
//    {
//      float val = ai_input[i];
//      // 量化：round(val / scale) + zero_point
//      float qf = val / STAI_STREAMING_DPRNN_INT8_STATEFUL_QDQ_IN_1_SCALE;
//      int32_t q = (int32_t)(qf + 0.5f); // 对称量化，zero_point = 0
//      if (q > 127) q = 127;
//      else if (q < -128) q = -128;
//      input_buffer[i] = (int8_t)q;
//    }
//
//    // 2.2 执行推理（同步模式）
//    if (stai_streaming_dprnn_int8_stateful_qdq_run(network, STAI_MODE_SYNC) != STAI_SUCCESS)
//    {
//      printf("NPU run error\r\n");
//      return -1;
//    }
//
//    // 2.3 推理结果直接写入 ai_out1 / ai_out2（float 格式）
//    memcpy(ai_out1, output1_buffer, NPU_BLOCK_SAMPLES * sizeof(float));
//    memcpy(ai_out2, output2_buffer, NPU_BLOCK_SAMPLES * sizeof(float));
//
//    // -------------------------------------------------
//    // -------------------------------------------------
//
//    // 3. 将 float 转回 int16 用于缓存和相似度计算
//    for (uint32_t i = 0; i < NPU_BLOCK_SAMPLES; i++)
//    {
//      curr_int_out1[i] = (int16_t)(fmaxf(-1.0f, fminf(1.0f, ai_out1[i])) * 32767.0f);
//      curr_int_out2[i] = (int16_t)(fmaxf(-1.0f, fminf(1.0f, ai_out2[i])) * 32767.0f);
//    }
//
//    // 4. 排列不变性检查 (仅在完整块时进行)
//    if (!is_first_block && is_full_block)
//    {
//      int16_t *curr_ov1 = &curr_int_out1[NPU_STRIDE_SAMPLES];
//      int16_t *curr_ov2 = &curr_int_out2[NPU_STRIDE_SAMPLES];
//
//      // 计算点积相似度 (使用绝对值防止相位反转导致负相关)
//      int32_t d11 = abs(calc_dot_product(curr_ov1, prev_ov_spk1, NPU_OVERLAP_SAMPLES));
//      int32_t d12 = abs(calc_dot_product(curr_ov1, prev_ov_spk2, NPU_OVERLAP_SAMPLES));
//      int32_t d21 = abs(calc_dot_product(curr_ov2, prev_ov_spk1, NPU_OVERLAP_SAMPLES));
//      int32_t d22 = abs(calc_dot_product(curr_ov2, prev_ov_spk2, NPU_OVERLAP_SAMPLES));
//
//      int32_t trace_sim = d11 + d22;
//      int32_t cross_sim = d12 + d21;
//
//      // 如果交叉相似度大于对角相似度，说明顺序反了，翻转！
//      if (cross_sim > trace_sim)
//      {
//        for (uint32_t i = 0; i < NPU_BLOCK_SAMPLES; i++)
//        {
//          int16_t tmp = curr_int_out1[i];
//          curr_int_out1[i] = curr_int_out2[i];
//          curr_int_out2[i] = tmp;
//        }
//      }
//    }
//
//    // 5. Overlap-Add 拼接
//    for (uint32_t i = 0; i < valid_len; i++)
//    {
//      if (i < NPU_STRIDE_SAMPLES)
//      {
//        // 非重叠区直接写
//        out_spk1[pos + i] = curr_int_out1[i];
//        out_spk2[pos + i] = curr_int_out2[i];
//      }
//      else
//      {
//        // 重叠区相加除以2 (均值平滑)
//        out_spk1[pos + i] = (out_spk1[pos + i] / 2) + (curr_int_out1[i] / 2);
//        out_spk2[pos + i] = (out_spk2[pos + i] / 2) + (curr_int_out2[i] / 2);
//      }
//    }
//
//    // 6. 更新上一块的 overlap 缓存 (为下一块准备)
//    if (is_full_block)
//    {
//      memcpy(prev_ov_spk1, &curr_int_out1[NPU_STRIDE_SAMPLES], NPU_OVERLAP_SAMPLES * sizeof(int16_t));
//      memcpy(prev_ov_spk2, &curr_int_out2[NPU_STRIDE_SAMPLES], NPU_OVERLAP_SAMPLES * sizeof(int16_t));
//      is_first_block = 0;
//    }
//
//    pos += NPU_STRIDE_SAMPLES;
//  }
//  return 0;
//}

static void start_playback(int16_t *buffer, uint32_t size)
{
  play_cplt = 0;
  es8388_adda_cfg(0, 1);
  es8388_output_cfg(1, 1);
  es8388_hpvol_set(15);
  es8388_spkvol_set(0);

  HAL_SAI_DeInit(&hsai_BlockA1);
  HAL_SAI_DeInit(&hsai_BlockB1);
  es8388_sai_clock_config(AUDIO_SAMPLE_RATE);
  es8388_sai_init_tx(2, AUDIO_SAMPLE_RATE, BITS_PER_SAMPLE);

  // 单声道转双声道给硬件DMA
  for (uint32_t i = 0; i < size; i++)
  {
    record_buffer[i * 2] = buffer[i];
    record_buffer[i * 2 + 1] = buffer[i];
  }

  uint32_t play_size = size * 2 * sizeof(int16_t);
  SCB_CleanDCache_by_Addr((uint32_t *)record_buffer, play_size);
  HAL_SAI_Transmit_DMA(&hsai_BlockA1, (uint8_t*)record_buffer, size * 2);
}

//void HAL_SAI_RxHalfCpltCallback(SAI_HandleTypeDef *hsai)
//{
//  if(hsai->Instance == SAI1_Block_B) recorded_samples = MAX_RECORD_SAMPLES / 2;
//}

//void HAL_SAI_RxCpltCallback(SAI_HandleTypeDef *hsai)
//{
//  if(hsai->Instance == SAI1_Block_B) recorded_samples = MAX_RECORD_SAMPLES;
//}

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
