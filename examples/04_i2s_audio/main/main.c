/*
 * 例程 04：I2S 数字麦克风 + 功放（共用时钟的双工模式）
 *
 * 适用硬件：常见的“INMP441 类数字麦克风 + MAX98357 类 I2S 功放”，
 *          或者把两者做在一块板上、共用 BCLK/WS 的音频一体板。
 *
 * 接线（ESP32-S3）：
 *   BCLK（板上可能叫 SCK/BCLK）→ GPIO10    WS（可能叫 LRCLK/WS）→ GPIO11
 *   功放数据输入 DIN            → GPIO12    麦克风数据输出 SD      → GPIO13
 *   麦克风 L/R 脚接 GND（选左声道）；音频板供电按模块要求（功放常用 5V），并与开发板共地。
 *
 * 现象：
 *   1. 开机喇叭响约 1 秒的 1kHz 提示音（音量故意调得很小）。
 *   2. 之后每 0.5 秒打印一次麦克风的平均幅度和峰值；对着麦克风说话，数字明显变大。
 *
 * 学习要点：
 *   1. 麦克风和功放共用 BCLK/WS 时，必须用“同一个 I2S 控制器、同一个采样率”的双工模式。
 *   2. INMP441 输出 24 位数据放在 32 位格子里，读到的是 int32，要缩放后才是常用的 16 位幅度。
 *   3. 读到的数一直是 0：先查 SD/DIN 有没有接反、L/R 脚、麦克风供电，不要先怀疑代码。
 */
#include <math.h>
#include <stdbool.h>
#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>

#include "driver/i2s_std.h"
#include "esp_log.h"
#include "freertos/FreeRTOS.h"
#include "freertos/task.h"

static const char *TAG = "audio_demo";

/* ---------- 引脚与音频参数 ---------- */
#define I2S_BCLK_GPIO 10
#define I2S_WS_GPIO   11
#define I2S_DOUT_GPIO 12 /* ESP32 → 功放 */
#define I2S_DIN_GPIO  13 /* 麦克风 → ESP32 */

#define SAMPLE_RATE   16000 /* 麦克风和功放共用时钟，只能用同一个采样率 */
#define TONE_HZ       1000
#define TONE_MS       1000
#define TONE_AMPLITUDE 2000 /* 16 位满幅是 32767，这里约 6%，第一次测试宁小勿大 */

#define FRAME_SAMPLES 256

static i2s_chan_handle_t s_tx; /* 发送通道：播放 */
static i2s_chan_handle_t s_rx; /* 接收通道：录音 */

/* 创建双工 I2S：一个控制器同时拿到 TX 和 RX 两个通道 */
static void audio_init(void)
{
    i2s_chan_config_t chan_cfg = I2S_CHANNEL_DEFAULT_CONFIG(I2S_NUM_0, I2S_ROLE_MASTER);
    chan_cfg.auto_clear = true; /* 没数据可播时自动输出静音，避免喇叭重复播放残留数据 */
    ESP_ERROR_CHECK(i2s_new_channel(&chan_cfg, &s_tx, &s_rx));

    i2s_std_config_t std_cfg = {
        .clk_cfg = I2S_STD_CLK_DEFAULT_CONFIG(SAMPLE_RATE),
        /* 32 位、单声道、只用左声道（麦克风 L/R 接地时数据在左声道） */
        .slot_cfg = I2S_STD_PHILIPS_SLOT_DEFAULT_CONFIG(I2S_DATA_BIT_WIDTH_32BIT, I2S_SLOT_MODE_MONO),
        .gpio_cfg = {
            .mclk = I2S_GPIO_UNUSED,
            .bclk = I2S_BCLK_GPIO,
            .ws = I2S_WS_GPIO,
            .dout = I2S_DOUT_GPIO,
            .din = I2S_DIN_GPIO,
            .invert_flags = {
                .mclk_inv = false,
                .bclk_inv = false,
                .ws_inv = false,
            },
        },
    };
    std_cfg.slot_cfg.slot_mask = I2S_STD_SLOT_LEFT;

    ESP_ERROR_CHECK(i2s_channel_init_std_mode(s_tx, &std_cfg));
    ESP_ERROR_CHECK(i2s_channel_init_std_mode(s_rx, &std_cfg));
    ESP_ERROR_CHECK(i2s_channel_enable(s_tx));
    ESP_ERROR_CHECK(i2s_channel_enable(s_rx));
}

/* 播放一段正弦提示音；16 位幅度左移 16 位放进 32 位格子 */
static void play_tone(void)
{
    static int32_t buf[FRAME_SAMPLES];
    const int total = SAMPLE_RATE * TONE_MS / 1000;
    const float step = 2.0f * (float)M_PI * TONE_HZ / SAMPLE_RATE;
    float phase = 0.0f;

    for (int done = 0; done < total; done += FRAME_SAMPLES) {
        for (int i = 0; i < FRAME_SAMPLES; i++) {
            int16_t s = (int16_t)(TONE_AMPLITUDE * sinf(phase));
            buf[i] = (int32_t)s << 16;
            phase += step;
            if (phase > 2.0f * (float)M_PI) {
                phase -= 2.0f * (float)M_PI;
            }
        }
        size_t written = 0;
        i2s_channel_write(s_tx, buf, sizeof(buf), &written, 1000);
    }
    ESP_LOGI(TAG, "提示音播放完毕");
}

/* 32 位原始值 → 16 位幅度（右移 16 位，与 INMP441 的 24 位有效数据对齐后取高位） */
static inline int16_t raw_to_pcm16(int32_t raw)
{
    return (int16_t)(raw >> 16);
}

void app_main(void)
{
    audio_init();
    ESP_LOGI(TAG, "I2S 双工已启动：%d Hz，BCLK=%d WS=%d DOUT=%d DIN=%d",
             SAMPLE_RATE, I2S_BCLK_GPIO, I2S_WS_GPIO, I2S_DOUT_GPIO, I2S_DIN_GPIO);

    play_tone();

    static int32_t rx_buf[FRAME_SAMPLES];
    uint32_t sum = 0;
    uint32_t peak = 0;
    uint32_t count = 0;
    uint32_t all_zero_frames = 0;
    TickType_t last_print = xTaskGetTickCount();

    while (1) {
        size_t bytes = 0;
        if (i2s_channel_read(s_rx, rx_buf, sizeof(rx_buf), &bytes, 1000) != ESP_OK) {
            ESP_LOGW(TAG, "读取超时：检查 BCLK/WS 是否接好");
            continue;
        }

        int n = (int)(bytes / sizeof(int32_t));
        bool frame_all_zero = true;
        for (int i = 0; i < n; i++) {
            if (rx_buf[i] != 0) {
                frame_all_zero = false;
            }
            uint32_t mag = (uint32_t)abs(raw_to_pcm16(rx_buf[i]));
            sum += mag;
            if (mag > peak) {
                peak = mag;
            }
        }
        count += (uint32_t)n;
        if (frame_all_zero) {
            all_zero_frames++;
        }

        /* 每 0.5 秒汇总打印一次 */
        if (xTaskGetTickCount() - last_print >= pdMS_TO_TICKS(500)) {
            ESP_LOGI(TAG, "麦克风 平均=%lu 峰值=%lu%s",
                     (unsigned long)(count ? sum / count : 0), (unsigned long)peak,
                     all_zero_frames ? "（有整帧全 0，检查 SD 接线/L-R 脚/麦克风供电）" : "");
            sum = peak = count = all_zero_frames = 0;
            last_print = xTaskGetTickCount();
        }
    }
}
