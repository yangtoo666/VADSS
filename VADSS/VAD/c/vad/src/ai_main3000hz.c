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
#include "gpio.h"  // 添加这一行


#ifndef unused
#define unused(x) (void)(x)
#endif

#define VAD_LED_PIN 2  // 根据你的实际开发板接线修改此引脚号


#define TASKS_MCU_AI_STACK_SIZE 0x4000
#define TASKS_MCU_AI_PRIO (osPriority_t)(17)
#define TASKS_MCU_AI_DELAY_MS 10

#define AI_MCU_SAMPLE_FEATURE_DIM 16
// #define AI_MCU_SAMPLE_CONTEXT_FRAMES 4
// #define AI_MCU_SAMPLE_ENCODER_DIM 12
#define AI_MCU_SAMPLE_HIDDEN_DIM        24
#define AI_MCU_SAMPLE_KERNEL_SIZE        3
#define AI_MCU_SAMPLE_CONV_STATE_DIM    (AI_MCU_SAMPLE_HIDDEN_DIM * (AI_MCU_SAMPLE_KERNEL_SIZE - 1))
// #define AI_MCU_INPUT_FEATURE_SIZE (1 * AI_MCU_SAMPLE_FEATURE_DIM)
// #define AI_MCU_INPUT_STATE_SIZE (1 * AI_MCU_SAMPLE_CONTEXT_FRAMES * AI_MCU_SAMPLE_ENCODER_DIM)
// #define AI_MCU_OUTPUT_LOGITS_SIZE (1 * 2)
// #define AI_MCU_OUTPUT_STATE_SIZE AI_MCU_INPUT_STATE_SIZE

// 输入/输出宏更新
#define AI_MCU_INPUT_FEATURE_SIZE       (1 * AI_MCU_SAMPLE_FEATURE_DIM)   // 16
#define AI_MCU_INPUT_STATE_SIZE         (1 * AI_MCU_SAMPLE_CONV_STATE_DIM) // 48
#define AI_MCU_OUTPUT_LOGITS_SIZE       (1 * 2)
#define AI_MCU_OUTPUT_STATE_SIZE        AI_MCU_INPUT_STATE_SIZE           // 48

#define AI_MCU_AUDIO_FRAME_SIZE 48
#define AI_MCU_PCM_WINDOW_SIZE 80

// 1. 宏定义：32 代表位宽，0x1A36E3 代表 8kHz 的 MCLK 分频
#define INMP441_I2S_DIV_NUMBER 32
#define CLDO_CRG_RST_I2S_DIV_CFG_ADDR 0x44001144
#define I2S_MCLK_DIV_FOR_8K 0x1A36E3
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

#define FRAME_INTERVAL_US 6000            // 6 ms
#define FRAME_INTERVAL_TICKS (FRAME_INTERVAL_US * 24)   // 144000 ticks @ 24MHz

// ==================== Global Buffers ====================

static int speech_count = 0;
static int silence_count = 0;
static int led_state = 0;

static float g_pcm_window[AI_MCU_PCM_WINDOW_SIZE] = {0.0f};
static float g_feature[AI_MCU_INPUT_FEATURE_SIZE] = {0.0f};
// static float g_encoder_state[AI_MCU_INPUT_STATE_SIZE] = {0.0f};
static float g_encoder_state[AI_MCU_INPUT_STATE_SIZE] = {0.0f}; // 因果卷积历史状态 (flatten 24x2)
static float g_output_logits[AI_MCU_OUTPUT_LOGITS_SIZE] = {0.0f};

static uint32_t g_i2s_rx_buffer[INMP441_DMA_BUF_FRAMES][AI_MCU_AUDIO_FRAME_SIZE * INMP441_I2S_CHANNEL_NUM];

// 把大小改回 96（跟一帧音频一样大），为 TX 大块传输提供缓冲
static uint32_t g_i2s_tx_dummy_data[AI_MCU_AUDIO_FRAME_SIZE * INMP441_I2S_CHANNEL_NUM] = {0};

// static volatile uint32_t g_tx_irq_count = 0;
// static volatile uint8_t g_rx_cycle_count = 0;

static volatile uint8_t g_dma_write_idx = 0;
static volatile uint8_t g_dma_read_idx = 0;
// static osal_event g_i2s_dma_event;
static volatile bool g_rx_data_ready = false;
static volatile bool g_has_data = false;
static dma_channel_t g_dma_tx_channel = -1;
static dma_channel_t g_dma_rx_channel = -1;  // ★ 添加

// ★ 调试用：TX 完成计数
static volatile uint32_t g_tx_done_count = 0;



// static volatile uint32_t g_rx_irq_count = 0;

// static uint64_t g_last_stat_tick   = 0;   // 上一次统计的时刻
// static uint32_t g_frame_count      = 0;   // 累计帧数
// static uint32_t g_reported_sr      = 0;   // 最近一次统计的采样率

// static uint64_t g_next_frame_tick = 0;

// static void print_float(float f) {
//     if (f < 0.0f) {
//         osal_printk("[-%d.%04d]", (int)(-f), (int)((-f - (int)(-f)) * 10000));
//     } else {
//         osal_printk("[%d.%04d]", (int)f, (int)((f - (int)f) * 10000));
//     }
// }

// ==================== 纯 C 时域特征提取 ====================
static void extract_time_domain_feature(const float* frame, float* feature) {
    for (int i = 0; i < 8; i++) {
        float sum = 0.0f;
        for (int j = 0; j < 10; j++) {
            float val = frame[i * 10 + j];
            sum += val * val;
        }
        feature[i] = sum;
    }
    float f0 = 0.0f, f1 = 0.0f, f2 = 0.0f, f3 = 0.0f;
    float f4 = 0.0f, f5 = 0.0f, f6 = 0.0f, f7 = 0.0f;
    float max_val = -1e9f, min_val = 1e9f;
    for (int i = 0; i < 80; i++) {
        float val = frame[i];
        float abs_val = fabsf(val);
        f0 += val * val; f1 += val; f2 += abs_val;
        if (abs_val > f4) f4 = abs_val;
        if (val > max_val) max_val = val;
        if (val < min_val) min_val = val;
        if (i < 40) { f6 += val * val; if (val > 0) f7 += val * val; }
        else { f6 -= val * val; if (val < 0) f7 -= val * val; }
        if (i < 79 && frame[i] * frame[i+1] < 0.0f) f3 += 1.0f;
    }
    f5 = max_val - min_val;
    feature[8] = f0; feature[9] = f1; feature[10] = f2; feature[11] = f3;
    feature[12] = f4; feature[13] = f5; feature[14] = f6; feature[15] = f7;
}

// ==================== INMP441 I2S & DMA ====================

static void inmp441_dma_rx_callback(uint8_t intr, uint8_t channel, uintptr_t arg) {
    unused(intr);
    unused(channel);
    unused(arg);
    g_rx_data_ready = true;
    
    // 【核心破局】RX 收完一帧，顺手把 RX 自己和 TX 都重启，形成永不死锁的闭环！
    uapi_dma_enable_lli(g_dma_rx_channel, inmp441_dma_rx_callback, 0);
    uapi_dma_enable_lli(g_dma_tx_channel, NULL, 0);
}

// ★ 调试用 TX 回调（只计数，不重启）
static void debug_tx_callback(uint8_t intr, uint8_t channel, uintptr_t arg)
{
    (void)intr;
    (void)channel;
    (void)arg;
    g_tx_done_count++;
}

// 改成单节点配置，永远只往 buffer[0] 里写
static int inmp441_add_dma_lli_node_rx(dma_channel_t dma_channel) {
    dma_ch_user_peripheral_config_t transfer_config = {0};
    transfer_config.src = i2s_porting_rx_merge_data_addr_get(SIO_BUS_0);
    transfer_config.dest = (uint32_t)(uintptr_t)g_i2s_rx_buffer[0]; // 固定写 0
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
    // errcode_t ret = uapi_dma_configure_peripheral_transfer_lli(dma_channel, &transfer_config, inmp441_dma_rx_callback);
    errcode_t ret = uapi_dma_configure_peripheral_transfer_lli(dma_channel, &transfer_config, NULL);
    return (ret == ERRCODE_SUCC) ? 0 : -1;
}

// 恢复 TX 软重启回调
// static void inmp441_dma_tx_callback(uint8_t intr, uint8_t channel, uintptr_t arg) {
//     unused(channel);
//     unused(arg);
//     if (intr == HAL_DMA_INTERRUPT_TFR) {
//         g_tx_irq_count++;
//         osal_printk("[TX] IRQ triggered, count=%lu\n", g_tx_irq_count);
//         // 每 6ms 重启一次，极其安全，不会卡死系统！
//         uapi_dma_enable_lli(g_dma_tx_channel, inmp441_dma_tx_callback, 0);
//     }
// }

static int inmp441_add_dma_lli_node_tx(dma_channel_t dma_channel) {
    dma_ch_user_peripheral_config_t transfer_config = {0};
    transfer_config.src = (uint32_t)(uintptr_t)g_i2s_tx_dummy_data;
    transfer_config.dest = i2s_porting_tx_merge_data_addr_get(SIO_BUS_0);
    // 【关键修改】改为 96，让 TX 变成 6ms 触发一次中断，远离高频死区！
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
    // ★ 调试阶段：临时使用只计数的回调，便于观察 TX 完成次数
    errcode_t ret = uapi_dma_configure_peripheral_transfer_lli(dma_channel, &transfer_config, debug_tx_callback);
    return (ret == ERRCODE_SUCC) ? 0 : -1;
}

static void inmp441_i2s_init(void) {
    uapi_i2s_deinit(SIO_BUS_0);
    uapi_i2s_init(SIO_BUS_0, NULL);
    uapi_pin_init();

    pin_t i2s_pins[] = {I2S_PIN_BCLK, I2S_PIN_WS, I2S_PIN_SDO, I2S_PIN_SDI, I2S_PIN_MCLK};
    for (size_t i = 0; i < sizeof(i2s_pins)/sizeof(i2s_pins[0]); i++) {
        uapi_pin_set_mode(i2s_pins[i], I2S_PIN_MODE);
    }
    uapi_pin_set_pull(I2S_PIN_SDO, I2S_PIN_PULL_DISABLE);
    uapi_pin_set_pull(I2S_PIN_SDI, I2S_PIN_PULL_DISABLE);
    uapi_pin_set_pull(I2S_PIN_MCLK, I2S_PIN_PULL_DISABLE);

    // ★ 第一步：必须先写入这个寄存器，强行把 MCLK 时钟源激活！
    uapi_reg_write32(CLDO_CRG_RST_I2S_DIV_CFG_ADDR, I2S_MCLK_DIV_FOR_8K);

    // 使能 I2S 模块根时钟
    sio_porting_clock_enable(true);

    // // ★ 第二步：在 MCLK 激活后，调用官方函数计算 BCLK 分频
    // uint32_t real_div = sio_porting_get_bclk_div(32, 2, I2S_SAMPLE_RATE_8K);
    // osal_printk("[I2S] Calc real_div = %u\n", real_div);

    // // 如果官方函数还是算出 0（说明它没识别到野路子的时钟），我们就手动兜底填入常见的正确值
    // uint8_t final_div = (real_div == 0) ? 62 : (uint8_t)real_div; // 62 是 160MHz 主频下 8kHz 32bit 的常见分频数

    i2s_config_t config = {
        .drive_mode = MASTER,
        .transfer_mode = STD_MODE,
        .data_width = THIRTY_TWO_BIT,
        .channels_num = TWO_CH,
        .timing = 0, 
        .clk_edge = RISING_EDGE, 
        .div_number = 32, // ★ 使用动态算出的值，或者兜底的手动值
        .number_of_channels = 2,
    };

    uapi_i2s_set_config(SIO_BUS_0, &config);

    // 删掉那个不确定的宏
    // #if defined(CONFIG_I2S_SUPPORT_DYNAMIC_SAMPLE_RATE)
    //     uapi_i2s_set_sample_rate(SIO_BUS_0, I2S_SAMPLE_RATE_8K);
    // #endif

    i2s_dma_attr_t dma_attr = {
        .tx_dma_enable = 1, 
        .tx_int_threshold = 7, 
        .rx_dma_enable = 1, 
        .rx_int_threshold = 1
    };
    uapi_i2s_dma_config(SIO_BUS_0, &dma_attr);

    hal_sio_set_tx_enable(SIO_BUS_0, 0);
    hal_sio_set_rx_enable(SIO_BUS_0, 0);
}

static int inmp441_dma_init(void) {
    uapi_dma_deinit();
    uapi_dma_init();
    uapi_dma_open();

    g_dma_rx_channel = uapi_dma_get_lli_channel(0, HAL_DMA_HANDSHAKING_MAX_NUM);
    if (g_dma_rx_channel < 0) return -1;
    // 只添加一次 RX 节点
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

// static void acquire_audio_frame(short *buffer, int size)
// {
//     g_has_data = false;
    
//     while (!g_rx_data_ready) {
//         osDelay(1);
//     }
    
//     g_rx_data_ready = false;
//     g_has_data = true;

//     // 直接从 buffer[0] 取数据（通道 0 左声道）
//     for (int i = 0; i < size; i++) {
//         buffer[i] = (short)(g_i2s_rx_buffer[0][i * 2] >> 16);
//     }
// }


// 替换掉原来的 acquire_audio_frame 函数
static bool acquire_audio_frame_nonblock(short *buffer, int size)
{
    if (!g_rx_data_ready) {
        return false;   // 没有新数据，立刻返回
    }
    g_rx_data_ready = false;

    for (int i = 0; i < size; i++) {
        buffer[i] = (short)(g_i2s_rx_buffer[0][i * 2] >> 16);
    }
    return true;
}

// ==================== AI Inference ====================
typedef struct { OH_AI_ModelHandle model; OH_AI_ContextHandle context; OH_AI_TensorHandleArray inputs; OH_AI_TensorHandleArray outputs; } vad_ai_param_t;
static int vad_ai_init(vad_ai_param_t *param) {
    param->model = OH_AI_ModelCreate(); param->context = OH_AI_ContextCreate();
    if (param->model == NULL || param->context == NULL) return -1;
    if (OH_AI_ModelBuild(param->model, NULL, 0, param->context) != OH_AI_STATUS_SUCCESS) return -1;
    param->inputs = OH_AI_ModelGetInputs(param->model); param->outputs = OH_AI_ModelGetOutputs(param->model);
    return (param->inputs.handle_num == 2 && param->outputs.handle_num == 2) ? 0 : -1;
}
static int vad_ai_process(vad_ai_param_t *param, uint32_t *inference_time_us) {
    float *in_feat_ptr = (float *)OH_AI_TensorGetMutableData(param->inputs.handle_list[0]);
    float *in_state_ptr = (float *)OH_AI_TensorGetMutableData(param->inputs.handle_list[1]);
    memcpy_s(in_feat_ptr, AI_MCU_INPUT_FEATURE_SIZE * sizeof(float), g_feature, AI_MCU_INPUT_FEATURE_SIZE * sizeof(float));
    memcpy_s(in_state_ptr, AI_MCU_INPUT_STATE_SIZE * sizeof(float), g_encoder_state, AI_MCU_INPUT_STATE_SIZE * sizeof(float));
    uint64_t start_time = uapi_tcxo_get_count();
    OH_AI_Status ret = OH_AI_ModelPredict(param->model, param->inputs, &(param->outputs));
    uint64_t end_time = uapi_tcxo_get_count();
    if (ret != OH_AI_STATUS_SUCCESS) return -1;
    *inference_time_us = (uint32_t)(end_time - start_time) / 24;
    float *out_logits_ptr = (float *)OH_AI_TensorGetMutableData(param->outputs.handle_list[0]);
    float *out_state_ptr = (float *)OH_AI_TensorGetMutableData(param->outputs.handle_list[1]);
    memcpy_s(g_output_logits, AI_MCU_OUTPUT_LOGITS_SIZE * sizeof(float), out_logits_ptr, AI_MCU_OUTPUT_LOGITS_SIZE * sizeof(float));
    memcpy_s(g_encoder_state, AI_MCU_OUTPUT_STATE_SIZE * sizeof(float), out_state_ptr, AI_MCU_OUTPUT_STATE_SIZE * sizeof(float));
    return 0;
}
static void vad_ai_destroy(vad_ai_param_t *param) { 
    if (param->context != NULL) OH_AI_ContextDestroy(&(param->context)); 
    if (param->model != NULL) OH_AI_ModelDestroy(&(param->model)); 
}

// ==================== Main Task ====================


// static void vad_ai_task(const char *arg)
// {
//     unused(arg);

//     // ==================== 【新增：LED 初始化】 ====================
//     uapi_pin_set_mode(VAD_LED_PIN, HAL_PIO_FUNC_GPIO);
//     uapi_gpio_set_dir(VAD_LED_PIN, GPIO_DIRECTION_OUTPUT);
//     uapi_gpio_set_val(VAD_LED_PIN, GPIO_LEVEL_LOW); // 默认熄灭
//     // ============================================================

//     inmp441_i2s_init();
//     if (inmp441_dma_init() != 0) return;

//     vad_ai_param_t ai_param = {0};
//     if (vad_ai_init(&ai_param) != 0) {
//         vad_ai_destroy(&ai_param);
//         return;
//     }

//     memset_s(g_encoder_state, sizeof(g_encoder_state), 0, sizeof(g_encoder_state));
//     short audio_frame[AI_MCU_AUDIO_FRAME_SIZE];

//     while (true) {
//         uapi_watchdog_kick();
//         acquire_audio_frame(audio_frame, AI_MCU_AUDIO_FRAME_SIZE);
        
//         if (!g_has_data) {
//             continue;
//         }

//         uint64_t t1 = uapi_tcxo_get_count();
//         uint32_t volume = 0;
//         float rms = 0.0f;
//         for (int i = 0; i < AI_MCU_AUDIO_FRAME_SIZE; i++) {
//             float sample = (float)audio_frame[i] / 32768.0f;
//             rms += sample * sample;
//         }
//         volume = (uint32_t)(sqrtf(rms / AI_MCU_AUDIO_FRAME_SIZE) * 1000.0f);

//         memcpy_s(g_pcm_window, sizeof(float) * 32, g_pcm_window + 32, sizeof(float) * 32);
//         for (int i = 0; i < AI_MCU_AUDIO_FRAME_SIZE; i++) g_pcm_window[32 + i] = (float)audio_frame[i] / 32768.0f;

//         extract_time_domain_feature(g_pcm_window, g_feature);

//         uint64_t t2 = uapi_tcxo_get_count();
//         uint32_t inference_time_us = 0;
//         if (vad_ai_process(&ai_param, &inference_time_us) != 0) break;

//         float prob_speech = 1.0f / (1.0f + expf(-(g_output_logits[1] - g_output_logits[0])));
//         int prediction = (g_output_logits[1] > g_output_logits[0]) ? 1 : 0;

//         // ==================== 【新增：LED 状态控制】 ====================
//         if (prediction == 1) {
//             uapi_gpio_set_val(VAD_LED_PIN, GPIO_LEVEL_HIGH); // 检测到语音，点亮LED
//         } else {
//             uapi_gpio_set_val(VAD_LED_PIN, GPIO_LEVEL_LOW);  // 检测到静音，熄灭LED
//         }
//         // ==============================================================

//         uint32_t feat_us = (uint32_t)(t2 - t1) / 24;
//         osal_printk("[VAD] Vol:%04u Feat:%04u Inf:%04u us Prob", volume, feat_us, inference_time_us);
//         print_float(prob_speech);
//         osal_printk(" %s\n", prediction ? "Speech" : "Silent");
        
//         osDelay(TASKS_MCU_AI_DELAY_MS);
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
    memset_s(g_encoder_state, sizeof(g_encoder_state), 0, sizeof(g_encoder_state));
    short audio_frame[AI_MCU_AUDIO_FRAME_SIZE];

    // 统计变量
    static uint64_t last_stat_tick = 0;
    static uint32_t frame_count = 0;

    static uint32_t time_sum = 0;        // 新增：累计耗时
    static uint32_t time_max = 0;        // 新增：本秒内最大耗时

    static uint32_t acq_sum = 0, feat_sum = 0, inf_sum = 0;   // 采集、特征、推理的累计 us

    last_stat_tick = uapi_tcxo_get_count();
    frame_count = 0;

    // ★ 不再需要 next_frame_tick

    while (true) {
    uapi_watchdog_kick();

    // 尝试取一帧，没有就睡 1ms
    if (!acquire_audio_frame_nonblock(audio_frame, AI_MCU_AUDIO_FRAME_SIZE)) {
        osDelay(1);
        continue;
    }


    uint64_t t0 = uapi_tcxo_get_count();    // 帧开始

    // acquire_audio_frame(audio_frame, AI_MCU_AUDIO_FRAME_SIZE);
    // if (!g_has_data) continue;

    uint64_t t1 = uapi_tcxo_get_count();    // 音频采集完成

    // 特征提取
    memcpy_s(g_pcm_window, sizeof(float) * 32, g_pcm_window + 32, sizeof(float) * 32);
    for (int i = 0; i < AI_MCU_AUDIO_FRAME_SIZE; i++) {
        g_pcm_window[32 + i] = (float)audio_frame[i] / 32768.0f;
    }
    extract_time_domain_feature(g_pcm_window, g_feature);

    uint64_t t2 = uapi_tcxo_get_count();    // 特征提取完成

    // AI 推理
    uint32_t inference_time_us = 0;
    if (vad_ai_process(&ai_param, &inference_time_us) != 0) break;

    uint64_t t3 = uapi_tcxo_get_count();    // AI 推理完成

    // ... hangover / LED 控制 ...
    int prediction = (g_output_logits[1] > g_output_logits[0]) ? 1 : 0;

if (prediction == 1) {
    speech_count++;
    silence_count = 0;
    if (speech_count >= 10) {
        led_state = 1;
        speech_count = 10;
    }
} else {
    silence_count++;
    speech_count = 0;
    if (silence_count >= 10) {
        led_state = 0;
        silence_count = 10;
    }
}

if (led_state == 1) {
    uapi_gpio_set_val(VAD_LED_PIN, GPIO_LEVEL_HIGH);
} else {
    uapi_gpio_set_val(VAD_LED_PIN, GPIO_LEVEL_LOW);
}

    uint32_t total_us = (uint32_t)(t3 - t0) / 24;
    uint32_t acq_us   = (uint32_t)(t1 - t0) / 24;
    uint32_t feat_us  = (uint32_t)(t2 - t1) / 24;
    uint32_t inf_us   = (uint32_t)(t3 - t2) / 24;    // 也可直接用 inference_time_us

    // 累计
    time_sum += total_us;  if (total_us > time_max) time_max = total_us;
    acq_sum  += acq_us;    feat_sum += feat_us;   inf_sum  += inf_us;

    frame_count++;
    uint64_t now = uapi_tcxo_get_count();
    if (now - last_stat_tick >= 24000000) {
        float fps = (float)frame_count * 24000000.0f / (float)(now - last_stat_tick);
        uint32_t avg_total = time_sum / frame_count;
        uint32_t avg_acq   = acq_sum  / frame_count;
        uint32_t avg_feat  = feat_sum / frame_count;
        uint32_t avg_inf   = inf_sum  / frame_count;
        osal_printk("[STAT] FPS:%d.%02d Total:%u us | Acq:%u Feat:%u Inf:%u | Max:%u us\n",
                    (int)fps, (int)((fps - (int)fps)*100),
                    avg_total, avg_acq, avg_feat, avg_inf, time_max);
        last_stat_tick = now;
        frame_count = 0;
        time_sum = 0; time_max = 0;
        acq_sum = 0; feat_sum = 0; inf_sum = 0;
    }
}

    vad_ai_destroy(&ai_param);
    uapi_pin_deinit();
    uapi_i2s_deinit(SIO_BUS_0);
    uapi_dma_deinit();
}

// static void vad_ai_task(const char *arg)
// {
//     unused(arg);

//     // LED 初始化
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
//     memset_s(g_encoder_state, sizeof(g_encoder_state), 0, sizeof(g_encoder_state));
//     short audio_frame[AI_MCU_AUDIO_FRAME_SIZE];

//     // 统计变量（若不需要可注释掉统计打印）
//     static uint64_t last_stat_tick = 0;
//     static uint32_t frame_count = 0;
//     last_stat_tick = uapi_tcxo_get_count();
//     frame_count = 0;

//     // 帧间隔控制初始化
//     uint64_t next_frame_tick = uapi_tcxo_get_count() + FRAME_INTERVAL_TICKS;

//     while (true) {
//     uapi_watchdog_kick();

//     // ====== 按硬件定时器等待至下一帧起始时刻 ======
//     while (1) {
//         uint64_t now = uapi_tcxo_get_count();
//         if ((int64_t)(now - next_frame_tick) >= 0) break;
//         osDelay(1);
//     }
//     next_frame_tick += FRAME_INTERVAL_TICKS;

//     acquire_audio_frame(audio_frame, AI_MCU_AUDIO_FRAME_SIZE);
//     if (!g_has_data) continue;

//     // 将新到的48个样本转换为浮点并接入滑动窗口（同时完成搬移）
//     memcpy_s(g_pcm_window, sizeof(float) * 32, g_pcm_window + 32, sizeof(float) * 32);
//     for (int i = 0; i < AI_MCU_AUDIO_FRAME_SIZE; i++) {
//         g_pcm_window[32 + i] = (float)audio_frame[i] / 32768.0f;
//     }

//     // 提取16维时域特征
//     extract_time_domain_feature(g_pcm_window, g_feature);

//     // AI 推理
//     uint32_t inference_time_us = 0;
//     if (vad_ai_process(&ai_param, &inference_time_us) != 0) break;

//     int prediction = (g_output_logits[1] > g_output_logits[0]) ? 1 : 0;

//     // LED 控制
//     if (prediction == 1) {
//         uapi_gpio_set_val(VAD_LED_PIN, GPIO_LEVEL_HIGH);
//     } else {
//         uapi_gpio_set_val(VAD_LED_PIN, GPIO_LEVEL_LOW);
//     }

//     // 采样率统计（每秒一次）
//     frame_count++;
//     uint64_t now = uapi_tcxo_get_count();
//     if (now - last_stat_tick >= 24000000) {
//         float fps = (float)frame_count * 24000000.0f / (float)(now - last_stat_tick);
//         uint32_t sr = (uint32_t)(fps * AI_MCU_AUDIO_FRAME_SIZE);
//         osal_printk("[STAT] FPS: %d.%02d, SampleRate: %u Hz\n",
//                     (int)fps, (int)((fps - (int)fps) * 100), sr);
//         last_stat_tick = now;
//         frame_count = 0;
//     }
// }
    
    
//     // while (true) {
//     //     uapi_watchdog_kick();

//     //     // ====== 按硬件定时器等待至下一帧起始时刻 ======
//     //     while (1) {
//     //         uint64_t now = uapi_tcxo_get_count();
//     //         if ((int64_t)(now - next_frame_tick) >= 0) break;
//     //         osDelay(1);   // 让出 CPU
//     //     }
//     //     next_frame_tick += FRAME_INTERVAL_TICKS;
//     //     // =============================================

//     //     acquire_audio_frame(audio_frame, AI_MCU_AUDIO_FRAME_SIZE);
//     //     if (!g_has_data) continue;

//     //     uint64_t t1 = uapi_tcxo_get_count();
//     //     // uint32_t volume = 0;
//     //     float rms = 0.0f;
//     //     for (int i = 0; i < AI_MCU_AUDIO_FRAME_SIZE; i++) {
//     //         float sample = (float)audio_frame[i] / 32768.0f;
//     //         rms += sample * sample;
//     //     }
//     //     volume = (uint32_t)(sqrtf(rms / AI_MCU_AUDIO_FRAME_SIZE) * 1000.0f);

//     //     memcpy_s(g_pcm_window, sizeof(float) * 32, g_pcm_window + 32, sizeof(float) * 32);
//     //     for (int i = 0; i < AI_MCU_AUDIO_FRAME_SIZE; i++) {
//     //         g_pcm_window[32 + i] = (float)audio_frame[i] / 32768.0f;
//     //     }
//     //     extract_time_domain_feature(g_pcm_window, g_feature);

//     //     uint64_t t2 = uapi_tcxo_get_count();
//     //     uint32_t inference_time_us = 0;
//     //     if (vad_ai_process(&ai_param, &inference_time_us) != 0) break;

//     //     // float prob_speech = 1.0f / (1.0f + expf(-(g_output_logits[1] - g_output_logits[0])));
//     //     int prediction = (g_output_logits[1] > g_output_logits[0]) ? 1 : 0;

//     //     // LED 控制
//     //     if (prediction == 1) {
//     //         uapi_gpio_set_val(VAD_LED_PIN, GPIO_LEVEL_HIGH);
//     //     } else {
//     //         uapi_gpio_set_val(VAD_LED_PIN, GPIO_LEVEL_LOW);
//     //     }

//     //     // uint32_t feat_us = (uint32_t)(t2 - t1) / 24;

//     //     // ★ 输出精简的 VAD 结果（可保留）
//     //     // osal_printk("[VAD] Vol:%04u Feat:%04u Inf:%04u us Prob", volume, feat_us, inference_time_us);
//     //     // print_float(prob_speech);
//     //     // osal_printk(" %s\n", prediction ? "Speech" : "Silent");

//     //     // ★ 采样率统计（每秒一次，可选）
//     //     frame_count++;
//     //     uint64_t now = uapi_tcxo_get_count();
//     //     if (now - last_stat_tick >= 24000000) {
//     //         float fps = (float)frame_count * 24000000.0f / (float)(now - last_stat_tick);
//     //         uint32_t sr = (uint32_t)(fps * AI_MCU_AUDIO_FRAME_SIZE);
//     //         osal_printk("[STAT] FPS: %d.%02d, SampleRate: %u Hz\n",
//     //                     (int)fps, (int)((fps - (int)fps) * 100), sr);
//     //         last_stat_tick = now;
//     //         frame_count = 0;
//     //     }

//     //     // ★ 此处绝不可以使用 osDelay(TASKS_MCU_AI_DELAY_MS)
//     // }

//     vad_ai_destroy(&ai_param);
//     uapi_pin_deinit();
//     uapi_i2s_deinit(SIO_BUS_0);
//     uapi_dma_deinit();
// }

void tasks_test_entry(void) {
    osThreadAttr_t attr = {.name = "VAD_AI_Task", .stack_size = TASKS_MCU_AI_STACK_SIZE, .priority = TASKS_MCU_AI_PRIO};
    osThreadNew((osThreadFunc_t)vad_ai_task, NULL, &attr);
}

app_run(tasks_test_entry);