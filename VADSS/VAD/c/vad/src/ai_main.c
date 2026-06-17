#include "app_init.h"
#include "osal_debug.h"
#include "cmsis_os2.h"
#include "securec.h"
#include "tcxo.h"
#include "ai.h"
#include "i2s.h"
#include "hal_sio.h"
#include "hal_dma.h"
#include "soc_osal.h"
#include "watchdog.h"
#include <stdbool.h>
#include <math.h>
#include <stdlib.h>
#include "sio_porting.h"
#include "pinctrl.h"
#include "pinctrl_porting.h"
#include "gpio.h"

#ifndef unused
#define unused(x) (void)(x)
#endif

#define VAD_LED_PIN 2 // 根据你的实际开发板接线修改此引脚号
#define TASKS_MCU_AI_STACK_SIZE 0x4000
#define TASKS_MCU_AI_PRIO (osPriority_t)(17)

// ==================== 端到端模型维度配置 ====================
// 必须与 Python 导出模型 (CONTEXT_FRAMES=10, HIDDEN_DIM=32) 严格保持一致！
#define AI_MCU_INPUT_PCM_SIZE 80                  // 模型输入0：一帧 80 个原始 PCM 点
#define AI_MCU_CONTEXT_FRAMES 10                  // 模型状态的时间跨度帧数
#define AI_MCU_HIDDEN_DIM 32                      // 模型隐藏层维度
#define AI_MCU_INPUT_STATE_SIZE (1 * AI_MCU_CONTEXT_FRAMES * AI_MCU_HIDDEN_DIM) // 10 * 32 = 320
#define AI_MCU_OUTPUT_LOGITS_SIZE (1 * 2)         // 模型输出0：2个类别的 Logits
#define AI_MCU_OUTPUT_STATE_SIZE AI_MCU_INPUT_STATE_SIZE // 模型输出1：更新后的状态 320

#define AI_MCU_AUDIO_FRAME_SIZE 48
#define AI_MCU_PCM_WINDOW_SIZE 80

// 1. 宏定义：32 代表位宽，0x1A36E3 代表 8kHz 的 MCLK 分频
#define INMP441_I2S_DIV_NUMBER 32
#define CLDO_CRG_RST_I2S_DIV_CFG_ADDR 0x44001144
#define I2S_MCLK_DIV_FOR_8K 0x1A36E3
// #define I2S_MCLK_DIV_FOR_8K 0x15A509
#define INMP441_I2S_CHANNEL_NUM 2
#define INMP441_DMA_BUF_FRAMES 4
#define I2S_DMA_RX_EVENT 0x01

#define I2S_PIN_BCLK S_MGPIO10
#define I2S_PIN_WS S_MGPIO11
#define I2S_PIN_SDO S_MGPIO9
#define I2S_PIN_SDI S_MGPIO12
#define I2S_PIN_MCLK S_MGPIO7
#define I2S_PIN_MODE PIN_MODE_4
#define I2S_PIN_PULL_DISABLE PIN_PULL_TYPE_DISABLE

#define FRAME_INTERVAL_US 6000 // 6 ms
#define FRAME_INTERVAL_TICKS (FRAME_INTERVAL_US * 24) // 144000 ticks @ 24MHz

// ==================== Global Buffers ====================
static float g_pcm_window[AI_MCU_PCM_WINDOW_SIZE] = {0.0f};   // 80点PCM滑窗
// static float g_feature[...] 已删除！不再需要手工提取特征！
static float g_encoder_state[AI_MCU_INPUT_STATE_SIZE] = {0.0f}; // 320维状态缓存
static float g_output_logits[AI_MCU_OUTPUT_LOGITS_SIZE] = {0.0f}; // 2维输出结果

static uint32_t g_i2s_rx_buffer[INMP441_DMA_BUF_FRAMES][AI_MCU_AUDIO_FRAME_SIZE * INMP441_I2S_CHANNEL_NUM];
static uint32_t g_i2s_tx_dummy_data[AI_MCU_AUDIO_FRAME_SIZE * INMP441_I2S_CHANNEL_NUM] = {0};

static volatile uint8_t g_dma_write_idx = 0;
static volatile uint8_t g_dma_read_idx = 0;
static volatile bool g_rx_data_ready = false;
static volatile bool g_has_data = false;
static dma_channel_t g_dma_tx_channel = -1;
static dma_channel_t g_dma_rx_channel = -1;
static volatile uint32_t g_tx_done_count = 0;

// ==================== INMP441 I2S & DMA ====================
static void inmp441_dma_rx_callback(uint8_t intr, uint8_t channel, uintptr_t arg) {
    unused(intr); unused(channel); unused(arg);
    g_rx_data_ready = true;
    uapi_dma_enable_lli(g_dma_rx_channel, inmp441_dma_rx_callback, 0);
    uapi_dma_enable_lli(g_dma_tx_channel, NULL, 0);
}

static void debug_tx_callback(uint8_t intr, uint8_t channel, uintptr_t arg) {
    (void)intr; (void)channel; (void)arg;
    g_tx_done_count++;
}

static int inmp441_add_dma_lli_node_rx(dma_channel_t dma_channel) {
    dma_ch_user_peripheral_config_t transfer_config = {0};
    transfer_config.src = i2s_porting_rx_merge_data_addr_get(SIO_BUS_0);
    transfer_config.dest = (uint32_t)(uintptr_t)g_i2s_rx_buffer[0];
    transfer_config.transfer_num = (uint16_t)(AI_MCU_AUDIO_FRAME_SIZE * INMP441_I2S_CHANNEL_NUM);
    transfer_config.src_handshaking = HAL_DMA_HANDSHAKING_I2S_RX;
    transfer_config.dest_handshaking = 0;
    transfer_config.trans_type = HAL_DMA_TRANS_PERIPHERAL_TO_MEMORY_DMA;
    transfer_config.trans_dir = HAL_DMA_TRANSFER_DIR_PERIPHERAL_TO_MEM;
    transfer_config.priority = 0;
    transfer_config.src_width = HAL_DMA_TRANSFER_WIDTH_32;
    transfer_config.dest_width = HAL_DMA_TRANSFER_WIDTH_32;
    transfer_config.burst_length = 0;
    transfer_config.src_increment = HAL_DMA_ADDRESS_INC_NO_CHANGE;
    transfer_config.dest_increment = HAL_DMA_ADDRESS_INC_INCREMENT;
    transfer_config.protection = HAL_DMA_PROTECTION_CONTROL_BUFFERABLE;
    errcode_t ret = uapi_dma_configure_peripheral_transfer_lli(dma_channel, &transfer_config, NULL);
    return (ret == ERRCODE_SUCC) ? 0 : -1;
}

static int inmp441_add_dma_lli_node_tx(dma_channel_t dma_channel) {
    dma_ch_user_peripheral_config_t transfer_config = {0};
    transfer_config.src = (uint32_t)(uintptr_t)g_i2s_tx_dummy_data;
    transfer_config.dest = i2s_porting_tx_merge_data_addr_get(SIO_BUS_0);
    transfer_config.transfer_num = (uint16_t)(AI_MCU_AUDIO_FRAME_SIZE * INMP441_I2S_CHANNEL_NUM);
    transfer_config.src_handshaking = 0;
    transfer_config.dest_handshaking = HAL_DMA_HANDSHAKING_I2S_TX;
    transfer_config.trans_type = HAL_DMA_TRANS_MEMORY_TO_PERIPHERAL_DMA;
    transfer_config.trans_dir = HAL_DMA_TRANSFER_DIR_MEM_TO_PERIPHERAL;
    transfer_config.priority = 0;
    transfer_config.src_width = HAL_DMA_TRANSFER_WIDTH_32;
    transfer_config.dest_width = HAL_DMA_TRANSFER_WIDTH_32;
    transfer_config.burst_length = 0;
    transfer_config.src_increment = HAL_DMA_ADDRESS_INC_INCREMENT;
    transfer_config.dest_increment = HAL_DMA_ADDRESS_INC_NO_CHANGE;
    transfer_config.protection = HAL_DMA_PROTECTION_CONTROL_BUFFERABLE;
    errcode_t ret = uapi_dma_configure_peripheral_transfer_lli(dma_channel, &transfer_config, debug_tx_callback);
    return (ret == ERRCODE_SUCC) ? 0 : -1;
}

static void inmp441_i2s_init(void)
{
    // 1. 先反初始化再初始化 I2S 驱动
    uapi_i2s_deinit(SIO_BUS_0);
    uapi_i2s_init(SIO_BUS_0, NULL);

    // 2. 初始化引脚管理
    uapi_pin_init();

    // 3. 配置 I2S 所用到的引脚功能和上下拉（与原来相同）
    pin_t i2s_pins[] = {I2S_PIN_BCLK, I2S_PIN_WS, I2S_PIN_SDO, I2S_PIN_SDI, I2S_PIN_MCLK};
    for (size_t i = 0; i < sizeof(i2s_pins)/sizeof(i2s_pins[0]); i++) {
        uapi_pin_set_mode(i2s_pins[i], I2S_PIN_MODE);
    }
    uapi_pin_set_pull(I2S_PIN_SDO, I2S_PIN_PULL_DISABLE);
    uapi_pin_set_pull(I2S_PIN_SDI, I2S_PIN_PULL_DISABLE);
    uapi_pin_set_pull(I2S_PIN_MCLK, I2S_PIN_PULL_DISABLE);

    // 4. 【注意】这里不再写任何时钟寄存器！
    // 不调 uapi_reg_write32(CLDO_CRG_RST_I2S_DIV_CFG_ADDR, ...)
    // 不调 sio_porting_get_bclk_div
    // 不调 sio_porting_clock_enable (因为 uapi_i2s_init 内部已调用)

    // 5. 设置 I2S 配置，其中 div_number 先填一个初始猜测值
    i2s_config_t config = {
        .drive_mode = MASTER,
        .transfer_mode = STD_MODE,
        .data_width = THIRTY_TWO_BIT,       // 对应 INMP441 的 32 位数据
        .channels_num = TWO_CH,             // 双声道
        .timing = 0,
        .clk_edge = RISING_EDGE,
        .div_number = 32,                   // ← 第一次尝试设为 39
        .number_of_channels = 2,
    };
    uapi_i2s_set_config(SIO_BUS_0, &config);

    // 6. DMA 属性配置不变
    i2s_dma_attr_t dma_attr = {
        .tx_dma_enable = 1,
        .tx_int_threshold = 7,
        .rx_dma_enable = 1,
        .rx_int_threshold = 1,
    };
    uapi_i2s_dma_config(SIO_BUS_0, &dma_attr);

    // 7. 先关闭收发，等 DMA 初始化完毕后再打开
    hal_sio_set_tx_enable(SIO_BUS_0, 0);
    hal_sio_set_rx_enable(SIO_BUS_0, 0);
}

// static void inmp441_i2s_init(void) {
//     uapi_i2s_deinit(SIO_BUS_0);
//     uapi_i2s_init(SIO_BUS_0, NULL);
//     uapi_pin_init();
//     pin_t i2s_pins[] = {I2S_PIN_BCLK, I2S_PIN_WS, I2S_PIN_SDO, I2S_PIN_SDI, I2S_PIN_MCLK};
//     for (size_t i = 0; i < sizeof(i2s_pins)/sizeof(i2s_pins[0]); i++) {
//         uapi_pin_set_mode(i2s_pins[i], I2S_PIN_MODE);
//     }
//     uapi_pin_set_pull(I2S_PIN_SDO, I2S_PIN_PULL_DISABLE);
//     uapi_pin_set_pull(I2S_PIN_SDI, I2S_PIN_PULL_DISABLE);
//     uapi_pin_set_pull(I2S_PIN_MCLK, I2S_PIN_PULL_DISABLE);

//     // uapi_reg_write32(CLDO_CRG_RST_I2S_DIV_CFG_ADDR, I2S_MCLK_DIV_FOR_8K);
//     sio_porting_clock_enable(true);

//     // ✅ 使用驱动内置函数，自动写入 MCLK 分频，并计算出 BCLK 分频系数
//     uint32_t bclk_div = sio_porting_get_bclk_div(THIRTY_TWO_BIT, 2, I2S_SAMPLE_RATE_8K);
//     osal_printk("DEBUG: sio_porting_get_bclk_div returned %u\r\n", bclk_div);
//     // 注意：THIRTY_TWO_BIT 来自 sio_porting.h，值为 32；2 是通道数；I2S_SAMPLE_RATE_8K 是采样率枚举

//     i2s_config_t config = {
//         .drive_mode = MASTER, .transfer_mode = STD_MODE, .data_width = THIRTY_TWO_BIT,
//         .channels_num = TWO_CH, .timing = 0, .clk_edge = RISING_EDGE,
//         .div_number = (uint8_t)bclk_div, .number_of_channels = 2,
//     };
//     uapi_i2s_set_config(SIO_BUS_0, &config);

//     i2s_dma_attr_t dma_attr = {.tx_dma_enable = 1, .tx_int_threshold = 7, .rx_dma_enable = 1, .rx_int_threshold = 1};
//     uapi_i2s_dma_config(SIO_BUS_0, &dma_attr);
//     hal_sio_set_tx_enable(SIO_BUS_0, 0);
//     hal_sio_set_rx_enable(SIO_BUS_0, 0);
// }

static int inmp441_dma_init(void) {
    uapi_dma_deinit(); uapi_dma_init(); uapi_dma_open();
    g_dma_rx_channel = uapi_dma_get_lli_channel(0, HAL_DMA_HANDSHAKING_MAX_NUM);
    if (g_dma_rx_channel < 0) return -1;
    if (inmp441_add_dma_lli_node_rx(g_dma_rx_channel) != 0) return -1;
    g_dma_tx_channel = uapi_dma_get_lli_channel(0, HAL_DMA_HANDSHAKING_MAX_NUM);
    if (g_dma_tx_channel < 0) return -1;
    if (inmp441_add_dma_lli_node_tx(g_dma_tx_channel) != 0) return -1;

    osal_printk("[I2S] DMA Ch: RX=%d, TX=%d\r\n", g_dma_rx_channel, g_dma_tx_channel);
    hal_sio_set_tx_enable(SIO_BUS_0, 1);
    uapi_dma_enable_lli(g_dma_tx_channel, NULL, 0);
    hal_sio_set_rx_enable(SIO_BUS_0, 1);
    hal_sio_set_crg_clock_enable(SIO_BUS_0, true);
    uapi_dma_enable_lli(g_dma_rx_channel, inmp441_dma_rx_callback, 0);
    osal_printk("[I2S] Init Success.\r\n");
    return 0;
}

static void acquire_audio_frame(short *buffer, int size) {
    g_has_data = false;
    while (!g_rx_data_ready) { osDelay(1); }
    g_rx_data_ready = false;
    g_has_data = true;
    for (int i = 0; i < size; i++) {
        buffer[i] = (short)(g_i2s_rx_buffer[0][i * 2] >> 16);
    }
}

// ==================== AI Inference (纯端到端版) ====================
typedef struct {
    OH_AI_ModelHandle model;
    OH_AI_ContextHandle context;
    OH_AI_TensorHandleArray inputs;
    OH_AI_TensorHandleArray outputs;
} vad_ai_param_t;

static int vad_ai_init(vad_ai_param_t *param) {
    param->model = OH_AI_ModelCreate();
    param->context = OH_AI_ContextCreate();
    if (param->model == NULL || param->context == NULL) return -1;
    if (OH_AI_ModelBuild(param->model, NULL, 0, param->context) != OH_AI_STATUS_SUCCESS) return -1;
    param->inputs = OH_AI_ModelGetInputs(param->model);
    param->outputs = OH_AI_ModelGetOutputs(param->model);
    // 严格检查输入2个(PCM+State)，输出2个(Logits+State)
    return (param->inputs.handle_num == 2 && param->outputs.handle_num == 2) ? 0 : -1;
}

static int vad_ai_process(vad_ai_param_t *param, uint32_t *inference_time_us) {
    // 获取模型输入输出指针
    float *in_pcm_ptr = (float *)OH_AI_TensorGetMutableData(param->inputs.handle_list[0]);
    float *in_state_ptr = (float *)OH_AI_TensorGetMutableData(param->inputs.handle_list[1]);
    
    // 1. 直接将 80 个原始 PCM 点塞给模型，没有任何特征计算！
    memcpy_s(in_pcm_ptr, AI_MCU_INPUT_PCM_SIZE * sizeof(float), 
             g_pcm_window, AI_MCU_INPUT_PCM_SIZE * sizeof(float));
             
    // 2. 将上一帧的历史状态塞给模型
    memcpy_s(in_state_ptr, AI_MCU_INPUT_STATE_SIZE * sizeof(float), 
             g_encoder_state, AI_MCU_INPUT_STATE_SIZE * sizeof(float));

    uint64_t start_time = uapi_tcxo_get_count();
    OH_AI_Status ret = OH_AI_ModelPredict(param->model, param->inputs, &(param->outputs));
    uint64_t end_time = uapi_tcxo_get_count();
    
    if (ret != OH_AI_STATUS_SUCCESS) return -1;
    *inference_time_us = (uint32_t)(end_time - start_time) / 24;

    // 获取模型输出指针
    float *out_logits_ptr = (float *)OH_AI_TensorGetMutableData(param->outputs.handle_list[0]);
    float *out_state_ptr = (float *)OH_AI_TensorGetMutableData(param->outputs.handle_list[1]);

    // 3. 取出分类结果
    memcpy_s(g_output_logits, AI_MCU_OUTPUT_LOGITS_SIZE * sizeof(float), 
             out_logits_ptr, AI_MCU_OUTPUT_LOGITS_SIZE * sizeof(float));
             
    // 4. 【关键】取出最新状态并覆盖保存，供下一帧使用！
    memcpy_s(g_encoder_state, AI_MCU_OUTPUT_STATE_SIZE * sizeof(float), 
             out_state_ptr, AI_MCU_OUTPUT_STATE_SIZE * sizeof(float));

    return 0;
}

static void vad_ai_destroy(vad_ai_param_t *param) {
    if (param->context != NULL) OH_AI_ContextDestroy(&(param->context));
    if (param->model != NULL) OH_AI_ModelDestroy(&(param->model));
}

// ==================== Main Task ====================
// static void vad_ai_task(const char *arg) {
//     unused(arg);
//     uapi_pin_set_mode(VAD_LED_PIN, HAL_PIO_FUNC_GPIO);
//     uapi_gpio_set_dir(VAD_LED_PIN, GPIO_DIRECTION_OUTPUT);
//     uapi_gpio_set_val(VAD_LED_PIN, GPIO_LEVEL_LOW);

//     inmp441_i2s_init();
//     if (inmp441_dma_init() != 0) return;

//     vad_ai_param_t ai_param = {0};
//     if (vad_ai_init(&ai_param) != 0) {
//         vad_ai_destroy(&ai_param);
//         return;
//     }
    
//     // 初始化全局状态数组为全 0
//     memset_s(g_encoder_state, sizeof(g_encoder_state), 0, sizeof(g_encoder_state));
//     short audio_frame[AI_MCU_AUDIO_FRAME_SIZE];

//     static uint64_t last_stat_tick = 0;
//     static uint32_t frame_count = 0;
//     last_stat_tick = uapi_tcxo_get_count();
//     frame_count = 0;

//     static int speech_cnt = 0;
//     static int silence_cnt = 0;
//     static int led_state = GPIO_LEVEL_LOW;
//     uint64_t next_frame_tick = uapi_tcxo_get_count() + FRAME_INTERVAL_TICKS;

//     while (true) {
//         uapi_watchdog_kick();
//         while (1) {
//             uint64_t now = uapi_tcxo_get_count();
//             if ((int64_t)(now - next_frame_tick) >= 0) break;
//             osDelay(1);
//         }
//         next_frame_tick += FRAME_INTERVAL_TICKS;

//         acquire_audio_frame(audio_frame, AI_MCU_AUDIO_FRAME_SIZE);
//         if (!g_has_data) continue;

//         // 计算音量(仅用于串口打印观察，不参与推理)
//         uint32_t volume = 0;
//         float rms = 0.0f;
//         for (int i = 0; i < AI_MCU_AUDIO_FRAME_SIZE; i++) {
//             float sample = (float)audio_frame[i] / 32768.0f;
//             rms += sample * sample;
//         }
//         volume = (uint32_t)(sqrtf(rms / AI_MCU_AUDIO_FRAME_SIZE) * 1000.0f);

//         // 维护 80 点的滑窗 (每次滑动 48 点，补入新的 48 点)
//         memcpy_s(g_pcm_window, sizeof(float) * 32, g_pcm_window + 32, sizeof(float) * 32);
//         for (int i = 0; i < AI_MCU_AUDIO_FRAME_SIZE; i++) {
//             g_pcm_window[32 + i] = (float)audio_frame[i] / 32768.0f;
//         }

//         // 注意：这里删掉了 extract_time_domain_feature 函数调用！
//         // 直接把 g_pcm_window 扔进模型！
//         uint32_t inference_time_us = 0;
//         if (vad_ai_process(&ai_param, &inference_time_us) != 0) break;

//         int prediction = (g_output_logits[1] > g_output_logits[0]) ? 1 : 0;

//         // ========== 连续帧防抖 LED 控制 ==========
//         if (prediction == 1) {
//             speech_cnt++; silence_cnt = 0;
//             if (speech_cnt >= 10 && led_state == GPIO_LEVEL_LOW) {
//                 uapi_gpio_set_val(VAD_LED_PIN, GPIO_LEVEL_HIGH);
//                 led_state = GPIO_LEVEL_HIGH;
//                 osal_printk("[LED] Turn ON\n");
//             }
//         } else {
//             silence_cnt++; speech_cnt = 0;
//             if (silence_cnt >= 10 && led_state == GPIO_LEVEL_HIGH) {
//                 uapi_gpio_set_val(VAD_LED_PIN, GPIO_LEVEL_LOW);
//                 led_state = GPIO_LEVEL_LOW;
//                 osal_printk("[LED] Turn OFF\n");
//             }
//         }

//         osal_printk("[VAD] Vol:%04u Inf:%04u us %s\n", volume, inference_time_us, prediction ? "Speech" : "Silent");

//         // 采样率统计
//         frame_count++;
//         uint64_t now = uapi_tcxo_get_count();
//         if (now - last_stat_tick >= 24000000) {
//             float fps = (float)frame_count * 24000000.0f / (float)(now - last_stat_tick);
//             uint32_t sr = (uint32_t)(fps * AI_MCU_AUDIO_FRAME_SIZE);
//             osal_printk("[STAT] FPS: %d.%02d, SampleRate: %u Hz\n", (int)fps, (int)((fps - (int)fps) * 100), sr);
//             last_stat_tick = now;
//             frame_count = 0;
//         }
//     }
//     vad_ai_destroy(&ai_param);
//     uapi_pin_deinit();
//     uapi_i2s_deinit(SIO_BUS_0);
//     uapi_dma_deinit();
// }


static void vad_ai_task(const char *arg)
{
    unused(arg);
    
    // LED 初始化
    uapi_pin_set_mode(VAD_LED_PIN, HAL_PIO_FUNC_GPIO);
    uapi_gpio_set_dir(VAD_LED_PIN, GPIO_DIRECTION_OUTPUT);
    uapi_gpio_set_val(VAD_LED_PIN, GPIO_LEVEL_LOW);

    inmp441_i2s_init();
    if (inmp441_dma_init() != 0) return;

    vad_ai_param_t ai_param = {0};
    if (vad_ai_init(&ai_param) != 0) {
        vad_ai_destroy(&ai_param);
        return;
    }

    // 初始化全局状态数组为全 0
    memset_s(g_encoder_state, sizeof(g_encoder_state), 0, sizeof(g_encoder_state));
    short audio_frame[AI_MCU_AUDIO_FRAME_SIZE];

    // 统计变量
    static uint64_t last_stat_tick = 0;
    static uint32_t frame_count = 0;
    last_stat_tick = uapi_tcxo_get_count();
    frame_count = 0;

    // 连续帧防抖变量
    static int speech_cnt = 0;
    static int silence_cnt = 0;
    static int led_state = GPIO_LEVEL_LOW;

    // 【注意】这里彻底删除了 next_frame_tick 和 FRAME_INTERVAL_TICKS 的计算！
    // 我们不再用软件定时器去“猜”音频什么时候来。

    while (true) {
        // 1. 看门狗喂狗必须放在最前面！
        // 如果底层的 I2S/DMA 意外死锁，acquire_audio_frame 会永久阻塞，
        // 此时只有靠看门狗超时来复位系统，这才是安全的兜底逻辑。
        uapi_watchdog_kick();

        // 2. 【核心改变】纯粹由数据驱动！
        // DMA 没填满一帧，这里就会在内部 osDelay(1) 挂起让出 CPU；
        // DMA 一旦填满触发中断改了标志位，这里瞬间唤醒继续往下走。
        acquire_audio_frame(audio_frame, AI_MCU_AUDIO_FRAME_SIZE);
        if (!g_has_data) continue;

        // 计算音量(仅用于串口打印观察，不参与推理)
        uint32_t volume = 0;
        float rms = 0.0f;
        for (int i = 0; i < AI_MCU_AUDIO_FRAME_SIZE; i++) {
            float sample = (float)audio_frame[i] / 32768.0f;
            rms += sample * sample;
        }
        volume = (uint32_t)(sqrtf(rms / AI_MCU_AUDIO_FRAME_SIZE) * 1000.0f);

        // 维护 80 点的滑窗 (每次滑动 48 点，补入新的 48 点)
        memcpy_s(g_pcm_window, sizeof(float) * 32, g_pcm_window + 32, sizeof(float) * 32);
        for (int i = 0; i < AI_MCU_AUDIO_FRAME_SIZE; i++) {
            g_pcm_window[32 + i] = (float)audio_frame[i] / 32768.0f;
        }

        // 端到端推理
        uint32_t inference_time_us = 0;
        if (vad_ai_process(&ai_param, &inference_time_us) != 0) break;

        int prediction = (g_output_logits[1] > g_output_logits[0]) ? 1 : 0;

        // ========== 连续帧防抖 LED 控制 ==========
        if (prediction == 1) {
            speech_cnt++;
            silence_cnt = 0;
            if (speech_cnt >= 10 && led_state == GPIO_LEVEL_LOW) {
                uapi_gpio_set_val(VAD_LED_PIN, GPIO_LEVEL_HIGH);
                led_state = GPIO_LEVEL_HIGH;
                osal_printk("[LED] Turn ON\n");
            }
        } else {
            silence_cnt++;
            speech_cnt = 0;
            if (silence_cnt >= 10 && led_state == GPIO_LEVEL_HIGH) {
                uapi_gpio_set_val(VAD_LED_PIN, GPIO_LEVEL_LOW);
                led_state = GPIO_LEVEL_LOW;
                osal_printk("[LED] Turn OFF\n");
            }
        }

        osal_printk("[VAD] Vol:%04u Inf:%04u us %s\n", volume, inference_time_us, prediction ? "Speech" : "Silent");

        // ========== 采样率统计（测量硬件的真实节奏） ==========
        frame_count++;
        uint64_t now = uapi_tcxo_get_count();
        
        // 计算真实流逝了多久（消除推理耗时带来的误差累积）
        uint64_t elapsed_ticks = now - last_stat_tick;
        
        // 真实流逝时间达到 24,000,000 ticks (即物理上的 1 秒) 时打印
        if (elapsed_ticks >= 24000000) {
            // 这算出来的 FPS 是绝对的物理真理，不受代码执行快慢影响
            float fps = (float)frame_count * 24000000.0f / (float)elapsed_ticks;
            uint32_t sr = (uint32_t)(fps * AI_MCU_AUDIO_FRAME_SIZE);
            osal_printk("[STAT] FPS: %d.%02d, Real HW Sample Rate: %u Hz\n", 
                        (int)fps, (int)((fps - (int)fps) * 100), sr);
            
            // 【关键】用当前的精确时刻作为下一秒的起点，消除误差累积
            last_stat_tick = now; 
            frame_count = 0;
        }
    }

    vad_ai_destroy(&ai_param);
    uapi_pin_deinit();
    uapi_i2s_deinit(SIO_BUS_0);
    uapi_dma_deinit();
}


void tasks_test_entry(void) {
    osThreadAttr_t attr = {.name = "VAD_AI_Task", .stack_size = TASKS_MCU_AI_STACK_SIZE, .priority = TASKS_MCU_AI_PRIO};
    osThreadNew((osThreadFunc_t)vad_ai_task, NULL, &attr);
}

app_run(tasks_test_entry);
