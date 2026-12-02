/*
 * 例程 05：连接 WiFi（STA 模式）+ 用 NVS 保存开机次数
 *
 * 接线：不需要外设，只要开发板。
 *
 * 使用前：运行 `idf.py menuconfig`，在“例程 05 WiFi 设置”里填热点名和密码。
 *         （密码只会写进本地 sdkconfig；本仓库的 .gitignore 已忽略 sdkconfig，不要手动提交它。）
 *
 * 现象：
 *   1. 串口打印“第 N 次开机”，按 RST 键重启后 N 加 1（断电也不丢）。
 *   2. 连上热点后打印拿到的 IP；连不上会打印断开原因码并重试。
 *
 * 学习要点：
 *   1. NVS 是 Flash 里的“键值对”小仓库，适合存配置、计数、少量日志，掉电不丢。
 *   2. WiFi 是“事件驱动”的：调用 connect 不会马上连上，要等 GOT_IP 事件。
 *   3. 断开原因码（reason）是排错关键，比“连不上”三个字有用得多。
 */
#include <stdbool.h>
#include <stdio.h>
#include <string.h>

#include "esp_event.h"
#include "esp_log.h"
#include "esp_netif.h"
#include "esp_wifi.h"
#include "freertos/FreeRTOS.h"
#include "freertos/event_groups.h"
#include "freertos/task.h"
#include "nvs.h"
#include "nvs_flash.h"

static const char *TAG = "wifi_demo";

#define WIFI_SSID     CONFIG_DEMO_WIFI_SSID
#define WIFI_PASSWORD CONFIG_DEMO_WIFI_PASSWORD
#define WIFI_MAX_RETRY CONFIG_DEMO_WIFI_MAX_RETRY

/* 事件组里的两个标志位：连上了 / 彻底失败 */
#define WIFI_CONNECTED_BIT BIT0
#define WIFI_FAIL_BIT      BIT1

static EventGroupHandle_t s_wifi_events;
static int s_retry = 0;

/* ---------- NVS：初始化 + 开机计数 ---------- */
static void nvs_init(void)
{
    esp_err_t err = nvs_flash_init();
    /* 分区满了或版本变化时，擦掉重建（会清空 NVS 里保存的所有数据） */
    if (err == ESP_ERR_NVS_NO_FREE_PAGES || err == ESP_ERR_NVS_NEW_VERSION_FOUND) {
        ESP_LOGW(TAG, "NVS 需要重建：%s", esp_err_to_name(err));
        ESP_ERROR_CHECK(nvs_flash_erase());
        err = nvs_flash_init();
    }
    ESP_ERROR_CHECK(err);
}

static uint32_t boot_count_increase(void)
{
    nvs_handle_t handle;
    uint32_t count = 0;

    ESP_ERROR_CHECK(nvs_open("demo", NVS_READWRITE, &handle)); /* "demo" 是命名空间 */
    esp_err_t err = nvs_get_u32(handle, "boot_count", &count);
    if (err == ESP_ERR_NVS_NOT_FOUND) {
        count = 0; /* 第一次运行还没有这个键 */
    } else {
        ESP_ERROR_CHECK(err);
    }

    count++;
    ESP_ERROR_CHECK(nvs_set_u32(handle, "boot_count", count));
    ESP_ERROR_CHECK(nvs_commit(handle)); /* 不 commit 不保证写进 Flash */
    nvs_close(handle);
    return count;
}

/* ---------- WiFi 事件回调 ---------- */
static void wifi_event_handler(void *arg, esp_event_base_t base, int32_t id, void *data)
{
    if (base == WIFI_EVENT && id == WIFI_EVENT_STA_START) {
        esp_wifi_connect();
    } else if (base == WIFI_EVENT && id == WIFI_EVENT_STA_DISCONNECTED) {
        const wifi_event_sta_disconnected_t *info = data;
        ESP_LOGW(TAG, "断开，原因码 reason=%d", info->reason);
        if (s_retry < WIFI_MAX_RETRY) {
            s_retry++;
            ESP_LOGI(TAG, "第 %d 次重试连接", s_retry);
            esp_wifi_connect();
        } else {
            xEventGroupSetBits(s_wifi_events, WIFI_FAIL_BIT);
        }
    } else if (base == IP_EVENT && id == IP_EVENT_STA_GOT_IP) {
        const ip_event_got_ip_t *event = data;
        ESP_LOGI(TAG, "拿到 IP：" IPSTR, IP2STR(&event->ip_info.ip));
        s_retry = 0;
        xEventGroupSetBits(s_wifi_events, WIFI_CONNECTED_BIT);
    }
}

/* ---------- WiFi：按 STA 模式连接指定热点 ---------- */
static bool wifi_connect(void)
{
    s_wifi_events = xEventGroupCreate();

    ESP_ERROR_CHECK(esp_netif_init());
    ESP_ERROR_CHECK(esp_event_loop_create_default());
    esp_netif_create_default_wifi_sta();

    wifi_init_config_t init_cfg = WIFI_INIT_CONFIG_DEFAULT();
    ESP_ERROR_CHECK(esp_wifi_init(&init_cfg));

    ESP_ERROR_CHECK(esp_event_handler_instance_register(WIFI_EVENT, ESP_EVENT_ANY_ID,
                                                        wifi_event_handler, NULL, NULL));
    ESP_ERROR_CHECK(esp_event_handler_instance_register(IP_EVENT, IP_EVENT_STA_GOT_IP,
                                                        wifi_event_handler, NULL, NULL));

    wifi_config_t wifi_cfg = {0};
    strncpy((char *)wifi_cfg.sta.ssid, WIFI_SSID, sizeof(wifi_cfg.sta.ssid) - 1);
    strncpy((char *)wifi_cfg.sta.password, WIFI_PASSWORD, sizeof(wifi_cfg.sta.password) - 1);
    /* 手机热点一般是 WPA2/WPA3；最低要求 WPA2，避免连到不加密的同名热点 */
    wifi_cfg.sta.threshold.authmode = WIFI_AUTH_WPA2_PSK;

    ESP_ERROR_CHECK(esp_wifi_set_mode(WIFI_MODE_STA));
    ESP_ERROR_CHECK(esp_wifi_set_config(WIFI_IF_STA, &wifi_cfg));
    ESP_ERROR_CHECK(esp_wifi_start());
    ESP_LOGI(TAG, "开始连接热点：%s", WIFI_SSID); /* 只打印热点名，不打印密码 */

    EventBits_t bits = xEventGroupWaitBits(s_wifi_events, WIFI_CONNECTED_BIT | WIFI_FAIL_BIT,
                                           pdFALSE, pdFALSE, portMAX_DELAY);
    return (bits & WIFI_CONNECTED_BIT) != 0;
}

void app_main(void)
{
    nvs_init(); /* WiFi 驱动自己也要用 NVS，所以必须最先初始化 */
    ESP_LOGI(TAG, "第 %lu 次开机", (unsigned long)boot_count_increase());

    if (strlen(WIFI_SSID) == 0) {
        ESP_LOGE(TAG, "还没填热点名：运行 idf.py menuconfig → 例程 05 WiFi 设置");
        return;
    }

    if (wifi_connect()) {
        ESP_LOGI(TAG, "WiFi 连接成功");
    } else {
        ESP_LOGE(TAG, "重试 %d 次仍失败：核对热点名/密码，确认热点是 2.4GHz", WIFI_MAX_RETRY);
    }
}
