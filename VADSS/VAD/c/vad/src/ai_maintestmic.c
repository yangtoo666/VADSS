#include "app_init.h"
#include "osal_debug.h"
#include "cmsis_os2.h"
#include "securec.h"
#include "tcxo.h"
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

#ifndef unused
#define unused(x) (void)(x)
#endif

#define TASKS_MCU_AI_STACK_SIZE 0x4000
#define TASKS_MCU_AI_PRIO (osPriority_t)(17)

#define AI_MCU_AUDIO_FRAME_SIZE 48
#define INMP441_I2S_DIV_NUMBER 32
#define CLDO_CRG_RST_I2S_DIV_CFG_ADDR 0x44001144
// #define I2S_MCLK_DIV_FOR_8K 0x1A36E3
#define I2S_MCLK_DIV_FOR_8K 0x00B8000B
#define INMP441_I2S_CHANNEL_NUM 2
#define I2S_PIN_BCLK S_MGPIO10
#define I2S_PIN_WS S_MGPIO11
#define I2S_PIN_SDO S_MGPIO9
#define I2S_PIN_SDI S_MGPIO12
#define I2S_PIN_MCLK S_MGPIO7
#define I2S_PIN_MODE PIN_MODE_4
#define I2S_PIN_PULL_DISABLE PIN_PULL_TYPE_DISABLE

#define RECORD_SAMPLE_RATE 8000
#define RECORD_DURATION_SEC 5
#define RECORD_MAX_SAMPLES (RECORD_SAMPLE_RATE * RECORD_DURATION_SEC + 100)

static uint32_t g_i2s_rx_buffer[AI_MCU_AUDIO_FRAME_SIZE * INMP441_I2S_CHANNEL_NUM];
static uint32_t g_i2s_tx_dummy_data[AI_MCU_AUDIO_FRAME_SIZE * INMP441_I2S_CHANNEL_NUM] = {0};
static volatile bool g_rx_data_ready = false;
static volatile bool g_has_data = false;
static dma_channel_t g_dma_tx_channel = -1;
static dma_channel_t g_dma_rx_channel = -1;
static int16_t g_record_buffer[RECORD_MAX_SAMPLES] = {0};

static void inmp441_dma_rx_callback(uint8_t intr, uint8_t channel, uintptr_t arg) {
    unused(intr); unused(channel); unused(arg);
    g_rx_data_ready = true;
    uapi_dma_enable_lli(g_dma_rx_channel, inmp441_dma_rx_callback, 0);
    uapi_dma_enable_lli(g_dma_tx_channel, NULL, 0);
}

static int inmp441_add_dma_lli_node_rx(dma_channel_t dma_channel) {
    dma_ch_user_peripheral_config_t transfer_config = {0};
    transfer_config.src = i2s_porting_rx_merge_data_addr_get(SIO_BUS_0);
    transfer_config.dest = (uint32_t)(uintptr_t)g_i2s_rx_buffer;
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
    errcode_t ret = uapi_dma_configure_peripheral_transfer_lli(dma_channel, &transfer_config, inmp441_dma_rx_callback);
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
    errcode_t ret = uapi_dma_configure_peripheral_transfer_lli(dma_channel, &transfer_config, NULL);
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
    uapi_reg_write32(CLDO_CRG_RST_I2S_DIV_CFG_ADDR, I2S_MCLK_DIV_FOR_8K);
    sio_porting_clock_enable(true);
    i2s_config_t config = {
        .drive_mode = MASTER, .transfer_mode = STD_MODE, .data_width = THIRTY_TWO_BIT,
        .channels_num = TWO_CH, .timing = 0, .clk_edge = RISING_EDGE,
        .div_number = 12, .number_of_channels = 2,
    };
    uapi_i2s_set_config(SIO_BUS_0, &config);
    i2s_dma_attr_t dma_attr = { .tx_dma_enable = 1, .tx_int_threshold = 7, .rx_dma_enable = 1, .rx_int_threshold = 1 };
    uapi_i2s_dma_config(SIO_BUS_0, &dma_attr);
    hal_sio_set_tx_enable(SIO_BUS_0, 0);
    hal_sio_set_rx_enable(SIO_BUS_0, 0);
}

static int inmp441_dma_init(void) {
    uapi_dma_deinit(); uapi_dma_init(); uapi_dma_open();
    g_dma_rx_channel = uapi_dma_get_lli_channel(0, HAL_DMA_HANDSHAKING_MAX_NUM);
    if (g_dma_rx_channel < 0) return -1;
    if (inmp441_add_dma_lli_node_rx(g_dma_rx_channel) != 0) return -1;
    g_dma_tx_channel = uapi_dma_get_lli_channel(0, HAL_DMA_HANDSHAKING_MAX_NUM);
    if (g_dma_tx_channel < 0) return -1;
    if (inmp441_add_dma_lli_node_tx(g_dma_tx_channel) != 0) return -1;
    hal_sio_set_tx_enable(SIO_BUS_0, 1);
    uapi_dma_enable_lli(g_dma_tx_channel, NULL, 0);
    hal_sio_set_rx_enable(SIO_BUS_0, 1);
    hal_sio_set_crg_clock_enable(SIO_BUS_0, true);
    uapi_dma_enable_lli(g_dma_rx_channel, inmp441_dma_rx_callback, 0);
    return 0;
}

static void acquire_audio_frame(short *buffer, int size) {
    g_has_data = false;
    while (!g_rx_data_ready) { osDelay(1); }
    g_rx_data_ready = false;
    g_has_data = true;
    for (int i = 0; i < size; i++) {
        buffer[i] = (short)(g_i2s_rx_buffer[i * 2] >> 16);
    }
}

// ==================== 纯净 hex 发送（避免换行符污染） ====================
// ==================== 纯净 hex 发送（使用 osal_printk，避免换行符污染） ====================
// ==================== 纯净 hex 发送（彻底避免截断） ====================
static void send_hex(const uint8_t *data, uint32_t len) {
    char hex_buf[17];  // 8字节 → 16 HEX + '\0'
    for (uint32_t i = 0; i < len; i += 8) {
        uint32_t chunk = (len - i > 8) ? 8 : (len - i);
        for (uint32_t j = 0; j < chunk; j++) {
            uint8_t b = data[i + j];
            hex_buf[j * 2]     = (b >> 4) < 10 ? ('0' + (b >> 4)) : ('A' + (b >> 4) - 10);
            hex_buf[j * 2 + 1] = (b & 0xF) < 10 ? ('0' + (b & 0xF)) : ('A' + (b & 0xF) - 10);
        }
        hex_buf[chunk * 2] = '\0';
        osal_printk("%s", hex_buf);
    }
}




static void send_record_to_pc(uint32_t actual_samples) {
    // 构建 44 字节标准 WAV 头
    uint8_t header[44] = {
        0x52,0x49,0x46,0x46, // "RIFF"
        0,0,0,0,             // ChunkSize (后面填)
        0x57,0x41,0x56,0x45, // "WAVE"
        0x66,0x6D,0x74,0x20, // "fmt "
        0x10,0,0,0,          // Subchunk1Size = 16
        0x01,0,              // AudioFormat = 1 (PCM)
        0x01,0,              // NumChannels = 1
        0x40,0x1F,0,0,       // SampleRate = 8000 (0x1F40)
        0x80,0x3E,0,0,       // ByteRate = 16000 (0x3E80)
        0x02,0,              // BlockAlign = 2
        0x10,0,              // BitsPerSample = 16
        0x64,0x61,0x74,0x61, // "data"
        0,0,0,0              // Subchunk2Size (后面填)
    };
    uint32_t data_bytes = actual_samples * 2;
    uint32_t chunk_size = 36 + data_bytes;
    header[4]  = (uint8_t)(chunk_size);
    header[5]  = (uint8_t)(chunk_size >> 8);
    header[6]  = (uint8_t)(chunk_size >> 16);
    header[7]  = (uint8_t)(chunk_size >> 24);
    header[40] = (uint8_t)(data_bytes);
    header[41] = (uint8_t)(data_bytes >> 8);
    header[42] = (uint8_t)(data_bytes >> 16);
    header[43] = (uint8_t)(data_bytes >> 24);

    osal_printk("[WAV_START]\n");
    send_hex(header, 44);
    send_hex((const uint8_t *)g_record_buffer, data_bytes);
    osal_printk("\n[WAV_END]\n");
}

static void vad_ai_task(const char *arg) {
    unused(arg);
    inmp441_i2s_init();
    if (inmp441_dma_init() != 0) return;

    osal_printk("[REC] Recording 5 seconds, please speak...\n");

    short audio_frame[AI_MCU_AUDIO_FRAME_SIZE];
    uint32_t record_idx = 0;
    uint64_t start_time = uapi_tcxo_get_count();
    uint64_t end_time = start_time + 120000000; // 5 秒 @ 24MHz

    while (uapi_tcxo_get_count() < end_time) {
        uapi_watchdog_kick();
        acquire_audio_frame(audio_frame, AI_MCU_AUDIO_FRAME_SIZE);
        if (!g_has_data) continue;
        if (record_idx + AI_MCU_AUDIO_FRAME_SIZE <= RECORD_MAX_SAMPLES) {
            memcpy_s(&g_record_buffer[record_idx],
                     (RECORD_MAX_SAMPLES - record_idx) * sizeof(int16_t),
                     audio_frame,
                     AI_MCU_AUDIO_FRAME_SIZE * sizeof(int16_t));
            record_idx += AI_MCU_AUDIO_FRAME_SIZE;
        }
    }

    osal_printk("[REC] Record done! Sending data...\n");
    send_record_to_pc(record_idx);
    osal_printk("[REC] ALL DONE!\n");

    while (1) { osDelay(1000); }
}

void tasks_test_entry(void) {
    osThreadAttr_t attr = {.name = "Record_Task", .stack_size = TASKS_MCU_AI_STACK_SIZE, .priority = TASKS_MCU_AI_PRIO};
    osThreadNew((osThreadFunc_t)vad_ai_task, NULL, &attr);
}
app_run(tasks_test_entry);
