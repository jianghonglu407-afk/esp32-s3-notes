/*
 * 例程 03：I2C 驱动 0.96 寸 128x64 OLED（SSD1306）
 *
 * 接线（ESP32-S3）：
 *   OLED VCC → 3V3      OLED GND → GND
 *   OLED SDA → GPIO8    OLED SCL（有的标 SCK）→ GPIO9
 *
 * 现象：串口先打印扫描到的 I2C 地址；屏幕显示边框、“ESP32-S3 OLED”和一个每秒加 1 的计数。
 *
 * 学习要点：
 *   1. 新版 I2C 驱动是“先建总线(bus)，再往总线上挂设备(device)”。
 *   2. 先 probe 扫地址，屏不亮时能马上分清是“没接通”还是“初始化不对”。
 *   3. SSD1306 显存按“页”组织：64 行分成 8 页，每页 8 行；一个字节竖着管 8 个像素。
 */
#include <stdbool.h>
#include <stdio.h>
#include <string.h>

#include "driver/i2c_master.h"
#include "esp_log.h"
#include "freertos/FreeRTOS.h"
#include "freertos/task.h"
#include "font5x7.h"

static const char *TAG = "oled_demo";

/* ---------- 引脚与屏幕参数 ---------- */
#define OLED_SDA_GPIO 8
#define OLED_SCL_GPIO 9
#define OLED_I2C_HZ   400000
#define OLED_WIDTH    128
#define OLED_HEIGHT   64
#define OLED_PAGES    (OLED_HEIGHT / 8)

static i2c_master_bus_handle_t s_bus;
static i2c_master_dev_handle_t s_oled;
static uint8_t s_frame[OLED_WIDTH * OLED_PAGES]; /* 1024 字节显存，在内存里画好再整屏发送 */

/* ---------- 底层：发命令 ---------- */
/* SSD1306 规定：第一个字节 0x00 表示后面是命令，0x40 表示后面是像素数据 */
static esp_err_t oled_command(const uint8_t *cmds, size_t len)
{
    uint8_t packet[32];
    if (len + 1 > sizeof(packet)) {
        return ESP_ERR_INVALID_SIZE;
    }
    packet[0] = 0x00;
    memcpy(packet + 1, cmds, len);
    return i2c_master_transmit(s_oled, packet, len + 1, 100);
}

/* ---------- 第一步：建总线并扫描地址 ---------- */
static uint8_t i2c_bus_init_and_scan(void)
{
    i2c_master_bus_config_t bus_cfg = {
        .i2c_port = -1, /* 自动选一个空闲的 I2C 控制器 */
        .sda_io_num = OLED_SDA_GPIO,
        .scl_io_num = OLED_SCL_GPIO,
        .clk_source = I2C_CLK_SRC_DEFAULT,
        .glitch_ignore_cnt = 7,
        .flags.enable_internal_pullup = true, /* 大多数 OLED 模块板上已有上拉，这里只是兜底 */
    };
    ESP_ERROR_CHECK(i2c_new_master_bus(&bus_cfg, &s_bus));

    vTaskDelay(pdMS_TO_TICKS(120)); /* 给屏幕上电复位留时间 */

    uint8_t found = 0;
    for (uint8_t addr = 0x08; addr < 0x78; addr++) {
        if (i2c_master_probe(s_bus, addr, 50) == ESP_OK) {
            ESP_LOGI(TAG, "扫描到 I2C 设备：0x%02X", addr);
            if (addr == 0x3C || addr == 0x3D) {
                found = addr; /* SSD1306 常见地址 */
            }
        }
    }
    return found;
}

/* ---------- 第二步：挂设备并发送初始化命令 ---------- */
static esp_err_t oled_init(uint8_t addr)
{
    i2c_device_config_t dev_cfg = {
        .dev_addr_length = I2C_ADDR_BIT_LEN_7,
        .device_address = addr,
        .scl_speed_hz = OLED_I2C_HZ,
    };
    esp_err_t err = i2c_master_bus_add_device(s_bus, &dev_cfg, &s_oled);
    if (err != ESP_OK) {
        return err;
    }

    /* 常见 128x64 SSD1306 模块的初始化序列（如果画面上下或左右颠倒，改 0xA1/0xC8） */
    const uint8_t init_cmds[] = {
        0xAE,       /* 关显示 */
        0xD5, 0x80, /* 时钟分频 */
        0xA8, 0x3F, /* 复用率：64 行 */
        0xD3, 0x00, /* 显示偏移 0 */
        0x40,       /* 起始行 0 */
        0x8D, 0x14, /* 打开内部电荷泵（不开屏幕不亮） */
        0x20, 0x02, /* 页寻址模式 */
        0xA1, 0xC8, /* 左右、上下方向 */
        0xDA, 0x12, /* COM 引脚配置 */
        0x81, 0x7F, /* 对比度 */
        0xD9, 0xF1, /* 预充电 */
        0xDB, 0x40, /* VCOMH */
        0xA4,       /* 按显存内容显示 */
        0xA6,       /* 正常显示（0xA7 是反色） */
        0xAF,       /* 开显示 */
    };
    return oled_command(init_cmds, sizeof(init_cmds));
}

/* ---------- 把内存里的整帧发到屏幕 ---------- */
static esp_err_t oled_flush(void)
{
    uint8_t packet[OLED_WIDTH + 1];
    packet[0] = 0x40;
    for (uint8_t page = 0; page < OLED_PAGES; page++) {
        const uint8_t pos[] = {(uint8_t)(0xB0 | page), 0x00, 0x10}; /* 页号、列地址低/高 4 位 */
        esp_err_t err = oled_command(pos, sizeof(pos));
        if (err != ESP_OK) {
            return err;
        }
        memcpy(packet + 1, &s_frame[page * OLED_WIDTH], OLED_WIDTH);
        err = i2c_master_transmit(s_oled, packet, sizeof(packet), 100);
        if (err != ESP_OK) {
            return err;
        }
    }
    return ESP_OK;
}

/* ---------- 画图函数：都只改内存，不直接碰屏幕 ---------- */
static void draw_pixel(int x, int y, bool on)
{
    if (x < 0 || x >= OLED_WIDTH || y < 0 || y >= OLED_HEIGHT) {
        return;
    }
    uint8_t *byte = &s_frame[(y / 8) * OLED_WIDTH + x];
    if (on) {
        *byte |= (uint8_t)(1u << (y % 8));
    } else {
        *byte &= (uint8_t)~(1u << (y % 8));
    }
}

static void draw_rect(int x0, int y0, int x1, int y1)
{
    for (int x = x0; x <= x1; x++) {
        draw_pixel(x, y0, true);
        draw_pixel(x, y1, true);
    }
    for (int y = y0; y <= y1; y++) {
        draw_pixel(x0, y, true);
        draw_pixel(x1, y, true);
    }
}

/* 在第 page 页（0~7）、第 x 列写一串字符；每个字符 5 列宽 + 1 列间隔 */
static void draw_text(int x, int page, const char *text)
{
    for (; *text != '\0' && x + 5 < OLED_WIDTH; text++) {
        const uint8_t *glyph = font5x7_get(*text);
        for (int col = 0; col < 5; col++) {
            s_frame[page * OLED_WIDTH + x + col] = glyph[col];
        }
        x += 6;
    }
}

void app_main(void)
{
    uint8_t addr = i2c_bus_init_and_scan();
    if (addr == 0) {
        ESP_LOGE(TAG, "没找到 0x3C/0x3D：检查 VCC/GND、SDA/SCL 是否接反、杜邦线是否松动");
        return;
    }
    if (oled_init(addr) != ESP_OK) {
        ESP_LOGE(TAG, "初始化命令发送失败");
        return;
    }
    ESP_LOGI(TAG, "OLED 初始化完成，地址 0x%02X", addr);

    char line[24];
    for (int count = 0;; count++) {
        memset(s_frame, 0, sizeof(s_frame));
        draw_rect(0, 0, OLED_WIDTH - 1, OLED_HEIGHT - 1);
        draw_text(10, 1, "ESP32-S3 OLED");
        snprintf(line, sizeof(line), "COUNT: %d", count);
        draw_text(10, 4, line);

        if (oled_flush() != ESP_OK) {
            ESP_LOGW(TAG, "刷新失败，下一秒重试");
        }
        vTaskDelay(pdMS_TO_TICKS(1000));
    }
}
