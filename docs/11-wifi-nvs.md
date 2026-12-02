# 11｜WiFi 联网 + NVS 掉电保存

[返回首页](../README.md) · [上一章：I2S 音频](10-i2s-audio.md) · [常见问题](05-troubleshooting.md)

**本章目标：**让开发板连上手机热点并拿到 IP；同时用 NVS 记录“第几次开机”，断电重启后数字继续累加。

例程：[`examples/05_wifi_nvs`](../examples/05_wifi_nvs/main/main.c)

## 1. 填热点名和密码

不要把密码写死在代码里。例程用 `menuconfig` 填写：

```powershell
cd examples\05_wifi_nvs
idf.py set-target esp32s3
idf.py menuconfig
```

进入 **例程 05 WiFi 设置**，填写热点名和密码，按 `S` 保存，`Q` 退出。

密码只会写进工程目录下的 `sdkconfig` 文件。**本仓库的 `.gitignore` 已忽略 `sdkconfig`，不要手动把它提交到 GitHub。**

> ESP32-S3 只支持 **2.4GHz** WiFi。手机热点如果设成了 5GHz，或者勾了“优先 5GHz”，板子会找不到。

## 2. 运行

```powershell
idf.py -p COM5 flash monitor
```

**成功标志：**

1. 串口打印 `第 1 次开机`；按 RST 键重启，变成 `第 2 次开机`。拔电再插，也继续累加。
2. 打印 `拿到 IP：192.168.x.x` 和 `WiFi 连接成功`。

## 3. NVS 是什么

NVS 是 Flash 里一块“键值对”小仓库，像一个掉电不丢的字典：

```text
命名空间 "demo"
  └─ 键 "boot_count" → 值 3
```

用法固定四步：`nvs_open` 打开 → `nvs_get_*` 读 → `nvs_set_*` 写 → **`nvs_commit` 提交**。忘了 commit，数据不保证写进 Flash。

适合存：WiFi 配置、校准参数、计数、少量日志。**不适合**存大文件或频繁大量写入，那种需要用文件系统（如 LittleFS）。

**注意：**`idf.py erase-flash` 会把 NVS 一起清空；日常更新用 `idf.py app-flash` 只烧应用，NVS 里的数据会保留（见[第 06 章](06-flash-monitor.md#5-三个以后常用的命令)）。

## 4. WiFi 为什么要“等事件”

调用 `esp_wifi_connect()` 只是“开始连”，不会马上连上。连接过程中驱动会陆续发出事件：

```text
STA_START → 调 connect → （成功）GOT_IP 拿到地址
                       → （失败）DISCONNECTED，带原因码 reason → 重试
```

例程在回调函数里处理这些事件，主程序用**事件组**等待“成功”或“失败”其中一个标志。

## 5. 常见问题

| 现象 | 原因和处理 |
|---|---|
| 一直重试，reason 是 201 左右 | 没找到这个热点：名字写错，或者热点是 5GHz |
| reason 是 15 左右 | 密码错误 |
| 手机提示“已连接的设备无法访问互联网” | 常出现在**手机连着板子开的热点**时。板子的热点本来就不提供上网，这个提示一般不影响局域网通信 |
| 开机计数每次都是 1 | 每次都执行了 `erase-flash`，或者忘了 `nvs_commit` |
| `nvs_flash_init` 报 `NO_FREE_PAGES` | NVS 分区满了或格式变了，例程会自动擦除重建（会清掉之前保存的数据） |

原因码的完整含义以官方文档的 `wifi_err_reason_t` 为准，上表数字仅作快速参考。

## 6. 验证情况

- “手机连板子热点会提示无互联网，但不影响使用”、只烧应用保留 NVS 配网数据，都是作者在自己的 ESP32-S3 项目里实际遇到和用过的。
- 本章独立例程：电脑端编译通过，**尚未单独上板运行**。

## 官方参考

- [WiFi 驱动（ESP32-S3）](https://docs.espressif.com/projects/esp-idf/en/stable/esp32s3/api-guides/wifi.html)
- [NVS 存储（ESP32-S3）](https://docs.espressif.com/projects/esp-idf/en/stable/esp32s3/api-reference/storage/nvs_flash.html)
