/*
 * 例程 02：用 LEDC 输出 PWM 控制 SG90 舵机
 *
 * 接线（ESP32-S3）：
 *   - 舵机橙/黄线（信号） → GPIO14
 *   - 舵机红线（电源）     → 外部 5V 电源正极（不要接 3V3，也不建议直接吃开发板 5V 脚）
 *   - 舵机棕/黑线（地）   → 外部电源 GND，并且和开发板 GND 连在一起（共地）
 *
 * 现象：舵机在 SERVO_MIN_DEG 和 SERVO_MAX_DEG 之间慢慢来回摆动，串口打印角度和脉宽。
 *
 * 学习要点：
 *   1. 舵机要的是 50Hz（周期 20ms）的脉冲，脉宽决定角度，常见 500~2500us 对应 0~180 度。
 *   2. LEDC 的“占空比”是计数值：14 位分辨率时一个周期是 16384 个计数。
 *   3. 第一次上电先在中间小范围摆动，确认方向和有无卡死，再慢慢放大范围。
 */
#include <math.h>
#include <stdio.h>

#include "driver/ledc.h"
#include "esp_log.h"
#include "freertos/FreeRTOS.h"
#include "freertos/task.h"

static const char *TAG = "servo_demo";

/* ---------- 引脚与 PWM 参数 ---------- */
#define SERVO_GPIO       14
#define SERVO_FREQ_HZ    50                 /* 20ms 周期 */
#define SERVO_RESOLUTION LEDC_TIMER_14_BIT  /* 一个周期 16384 个计数 */
#define SERVO_PERIOD_US  (1000000 / SERVO_FREQ_HZ)

/* 脉宽范围：不同舵机不完全一样。听到持续“嗡嗡”顶住时，要缩小范围 */
#define SERVO_PULSE_MIN_US 500.0f  /* 对应 0 度 */
#define SERVO_PULSE_MAX_US 2500.0f /* 对应 180 度 */

/* 本例摆动范围：先只在中间 60 度内动，确认正常后再放大 */
#define SERVO_MIN_DEG 60.0f
#define SERVO_MAX_DEG 120.0f
#define SERVO_STEP_DEG 1.0f
#define SERVO_STEP_MS  20

/* 角度 → 脉宽（微秒） */
static float angle_to_pulse_us(float degrees)
{
    if (degrees < 0.0f) {
        degrees = 0.0f;
    }
    if (degrees > 180.0f) {
        degrees = 180.0f;
    }
    return SERVO_PULSE_MIN_US + degrees * (SERVO_PULSE_MAX_US - SERVO_PULSE_MIN_US) / 180.0f;
}

/* 脉宽（微秒） → LEDC 占空比计数值 */
static uint32_t pulse_to_duty(float pulse_us)
{
    const uint32_t full_scale = 1u << SERVO_RESOLUTION;
    return (uint32_t)lroundf(pulse_us * full_scale / SERVO_PERIOD_US);
}

/* 初始化 LEDC 定时器和通道，开机先转到中间 90 度 */
static void servo_init(void)
{
    ledc_timer_config_t timer = {
        .speed_mode = LEDC_LOW_SPEED_MODE,
        .duty_resolution = SERVO_RESOLUTION,
        .timer_num = LEDC_TIMER_0,
        .freq_hz = SERVO_FREQ_HZ,
        .clk_cfg = LEDC_AUTO_CLK,
    };
    ESP_ERROR_CHECK(ledc_timer_config(&timer));

    ledc_channel_config_t channel = {
        .gpio_num = SERVO_GPIO,
        .speed_mode = LEDC_LOW_SPEED_MODE,
        .channel = LEDC_CHANNEL_0,
        .timer_sel = LEDC_TIMER_0,
        .duty = pulse_to_duty(angle_to_pulse_us(90.0f)),
        .hpoint = 0,
    };
    ESP_ERROR_CHECK(ledc_channel_config(&channel));
}

/* 设置舵机角度 */
static void servo_set_angle(float degrees)
{
    float pulse = angle_to_pulse_us(degrees);
    ESP_ERROR_CHECK(ledc_set_duty(LEDC_LOW_SPEED_MODE, LEDC_CHANNEL_0, pulse_to_duty(pulse)));
    ESP_ERROR_CHECK(ledc_update_duty(LEDC_LOW_SPEED_MODE, LEDC_CHANNEL_0));
}

void app_main(void)
{
    servo_init();
    ESP_LOGI(TAG, "舵机已居中(90 度)，2 秒后开始在 %.0f~%.0f 度之间摆动",
             SERVO_MIN_DEG, SERVO_MAX_DEG);
    vTaskDelay(pdMS_TO_TICKS(2000));

    float angle = 90.0f;
    float step = SERVO_STEP_DEG;
    int print_divider = 0;

    while (1) {
        angle += step;
        if (angle >= SERVO_MAX_DEG || angle <= SERVO_MIN_DEG) {
            step = -step; /* 到头就换方向 */
        }
        servo_set_angle(angle);

        /* 每 10 步打印一次，避免刷屏 */
        if (++print_divider >= 10) {
            print_divider = 0;
            ESP_LOGI(TAG, "角度 %.0f 度，脉宽 %.0f us", angle, angle_to_pulse_us(angle));
        }
        vTaskDelay(pdMS_TO_TICKS(SERVO_STEP_MS));
    }
}
