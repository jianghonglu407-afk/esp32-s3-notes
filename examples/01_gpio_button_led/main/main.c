/*
 * 例程 01：按键控制 LED（GPIO 输入 + 输出）
 *
 * 接线（ESP32-S3）：
 *   - 按键：直接用开发板上的 BOOT 键（GPIO0，按下为低电平），不用额外接线。
 *   - LED ：GPIO4 → 330Ω 电阻 → LED 长脚(+)，LED 短脚(-) → GND。
 *
 * 现象：每按一次 BOOT 键，LED 亮/灭切换一次，串口打印按键次数。
 *
 * 学习要点：
 *   1. gpio_config() 一次配置引脚方向、上拉/下拉。
 *   2. 机械按键会抖动，要“连续几次读到同一个电平”才算真的按下（消抖）。
 *   3. 只在“松开→按下”的那一刻动作（边沿检测），按住不放不会反复切换。
 */
#include <stdbool.h>
#include <stdio.h>

#include "driver/gpio.h"
#include "esp_log.h"
#include "freertos/FreeRTOS.h"
#include "freertos/task.h"

static const char *TAG = "gpio_demo";

/* ---------- 引脚定义：换引脚只改这里 ---------- */
#define BUTTON_GPIO GPIO_NUM_0 /* 开发板 BOOT 键 */
#define LED_GPIO    GPIO_NUM_4 /* 外接 LED */

/* ---------- 消抖参数 ---------- */
#define SCAN_PERIOD_MS  10 /* 每 10ms 读一次按键 */
#define STABLE_COUNT    3  /* 连续 3 次（约 30ms）相同才认为状态稳定 */

/* 配置 LED 为输出，默认熄灭 */
static void led_init(void)
{
    gpio_config_t cfg = {
        .pin_bit_mask = 1ULL << LED_GPIO,
        .mode = GPIO_MODE_OUTPUT,
        .pull_up_en = GPIO_PULLUP_DISABLE,
        .pull_down_en = GPIO_PULLDOWN_DISABLE,
        .intr_type = GPIO_INTR_DISABLE,
    };
    ESP_ERROR_CHECK(gpio_config(&cfg));
    gpio_set_level(LED_GPIO, 0);
}

/* 配置按键为输入，打开内部上拉：没按时读到 1，按下接地读到 0 */
static void button_init(void)
{
    gpio_config_t cfg = {
        .pin_bit_mask = 1ULL << BUTTON_GPIO,
        .mode = GPIO_MODE_INPUT,
        .pull_up_en = GPIO_PULLUP_ENABLE,
        .pull_down_en = GPIO_PULLDOWN_DISABLE,
        .intr_type = GPIO_INTR_DISABLE,
    };
    ESP_ERROR_CHECK(gpio_config(&cfg));
}

/*
 * 消抖读取：返回“稳定后的按键状态”，true 表示按下。
 * 原理：原始电平要连续 STABLE_COUNT 次相同，才更新稳定状态。
 */
static bool button_read_debounced(void)
{
    static bool stable_pressed = false; /* 当前认定的稳定状态 */
    static int same_count = 0;          /* 原始电平与稳定状态不同的连续次数 */

    bool raw_pressed = (gpio_get_level(BUTTON_GPIO) == 0);
    if (raw_pressed != stable_pressed) {
        same_count++;
        if (same_count >= STABLE_COUNT) {
            stable_pressed = raw_pressed;
            same_count = 0;
        }
    } else {
        same_count = 0;
    }
    return stable_pressed;
}

void app_main(void)
{
    led_init();
    button_init();
    ESP_LOGI(TAG, "就绪：按 BOOT 键切换 GPIO%d 上的 LED", LED_GPIO);

    bool last_pressed = false;
    bool led_on = false;
    int press_count = 0;

    while (true) {
        bool pressed = button_read_debounced();

        /* 只在“刚按下”的那一刻动作 */
        if (pressed && !last_pressed) {
            led_on = !led_on;
            gpio_set_level(LED_GPIO, led_on ? 1 : 0);
            press_count++;
            ESP_LOGI(TAG, "第 %d 次按下，LED %s", press_count, led_on ? "亮" : "灭");
        }
        last_pressed = pressed;

        /* 让出 CPU；不要写成空的 while 死循环，否则会触发看门狗 */
        vTaskDelay(pdMS_TO_TICKS(SCAN_PERIOD_MS));
    }
}
