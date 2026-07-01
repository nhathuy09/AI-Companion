#include <driver/i2s.h>
#include <WebSocketsClient.h>
// INMP441
#define MIC_WS    38
#define MIC_SCK   7
#define MIC_SD    15
#define MIC_PORT  I2S_NUM_0
// AMPli
#define SPK_DIN   18
#define SPK_BCLK  3
#define SPK_LRC   16
#define SPK_PORT  I2S_NUM_1
#define SAMPLE_RATE_MIC   16000
#define SAMPLE_RATE_SPK   24000
#define MIC_BUFFER_LEN    512
#define SPK_CHUNK         512   
// I2s Init miccrophone
void init_i2s_microphone() {
    i2s_config_t cfg = {
        .mode             = (i2s_mode_t)(I2S_MODE_MASTER | I2S_MODE_RX),
        .sample_rate      = SAMPLE_RATE_MIC,
        .bits_per_sample  = I2S_BITS_PER_SAMPLE_32BIT,
        .channel_format   = I2S_CHANNEL_FMT_ONLY_LEFT,
        .communication_format = I2S_COMM_FORMAT_STAND_I2S,
        .intr_alloc_flags = ESP_INTR_FLAG_LEVEL1,
        .dma_buf_count    = 8,
        .dma_buf_len      = MIC_BUFFER_LEN,
        .use_apll         = false,
        .tx_desc_auto_clear = false,
        .fixed_mclk       = 0
    };
    i2s_pin_config_t pins = {
        .bck_io_num   = MIC_SCK,
        .ws_io_num    = MIC_WS,
        .data_out_num = I2S_PIN_NO_CHANGE,
        .data_in_num  = MIC_SD
    };
    ESP_ERROR_CHECK(i2s_driver_install(MIC_PORT, &cfg, 0, NULL));
    ESP_ERROR_CHECK(i2s_set_pin(MIC_PORT, &pins));
    Serial.println("[I2S] Khởi tạo thành công MIC");
}
// init Ampli
void init_i2s_amplifier() {
    i2s_config_t cfg = {
        .mode             = (i2s_mode_t)(I2S_MODE_MASTER | I2S_MODE_TX),
        .sample_rate      = SAMPLE_RATE_SPK,
        .bits_per_sample  = I2S_BITS_PER_SAMPLE_16BIT,
        .channel_format   = I2S_CHANNEL_FMT_RIGHT_LEFT,
        .communication_format = I2S_COMM_FORMAT_STAND_I2S,
        .intr_alloc_flags = ESP_INTR_FLAG_LEVEL1,
        .dma_buf_count    = 16,   
        .dma_buf_len      = 512,  
        .use_apll         = false,
        .tx_desc_auto_clear = true,
        .fixed_mclk       = 0
    };
    i2s_pin_config_t pins = {
        .bck_io_num   = SPK_BCLK,
        .ws_io_num    = SPK_LRC,
        .data_out_num = SPK_DIN,
        .data_in_num  = I2S_PIN_NO_CHANGE
    };
    ESP_ERROR_CHECK(i2s_driver_install(SPK_PORT, &cfg, 0, NULL));
    ESP_ERROR_CHECK(i2s_set_pin(SPK_PORT, &pins));
    Serial.println("[AUDIO] Khởi tạo thành công Mạch Loa MAX98357A ");
}
// ================================================
// Khai báo  mic và loa
// ================================================
void init_BD1_Audio_System(){
  init_i2s_microphone();
  init_i2s_amplifier();
}