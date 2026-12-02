# 06｜烧录与串口监视：让程序真正跑在板子上

[返回首页](../README.md) · [上一章：环境安装](02-esp32-s3.md) · [下一章：GPIO](07-gpio.md)

**本章目标：**把第 02 章编译好的 `hello_world` 烧进开发板，在电脑上看到它打印的文字。

## 1. 先认清你的板子

以常见的 ESP32-S3 开发板（例如 N16R8：16MB Flash + 8MB PSRAM）为例，板上通常有：

| 部件 | 作用 |
|---|---|
| 两个 USB 口 | 一个接 USB 转串口芯片（常见 CH343/CP2102，丝印可能写 `COM`/`UART`），一个是 S3 自带的 USB（丝印可能写 `USB`/`OTG`） |
| BOOT 键 | 接 GPIO0。按住它再复位，芯片进入“等待烧录”模式 |
| RST/EN 键 | 复位，相当于重启 |

**新手建议用串口芯片那个口**：烧录和看日志都走它，最稳定。下文都按这个口来写。

## 2. 让电脑认出串口

1. 用**能传数据**的线接上板子（有些线只能充电，这是最常见的坑）。
2. 打开“设备管理器 → 端口(COM 和 LPT)”，应该多出一个 `USB-SERIAL CH343 (COMx)` 之类的条目。
3. 没出现：换线、换 USB 口；仍然没有，再到芯片厂家官网下载对应驱动（CH343 是沁恒 WCH，CP2102 是 Silicon Labs）。

**成功标志：**设备管理器里能看到一个 COM 号，拔掉板子它会消失。记下这个号，例如 `COM5`。

## 3. 烧录并打开串口监视

在 ESP-IDF 终端里进入工程目录，运行（把 `COM5` 换成你的号）：

```powershell
idf.py -p COM5 flash monitor
```

这一条命令做了三件事：编译（有改动时）→ 烧录 → 打开串口监视器。

**成功标志：**

- 烧录阶段最后出现 `Hash of data verified.`，说明写进去的内容校验通过。
- 监视器里出现 `Hello world!`、芯片信息和倒计时重启。

退出监视器按 **Ctrl + ]**。

## 4. 烧录失败怎么办

| 现象 | 先试这个 |
|---|---|
| `Failed to connect` / 一直 `Connecting....` | 按住 BOOT → 点一下 RST → 松开 BOOT，再重新运行烧录命令 |
| `could not open port` / 拒绝访问 | 端口被别的串口助手、另一个监视器占着，先关掉它们 |
| COM 号烧录中途变了 | 用的是 S3 自带 USB 口，换到串口芯片那个口 |
| 监视器里全是乱码 | 波特率不对；用 `idf.py monitor` 打开时会自动匹配，用别的串口助手要设 115200 |

## 5. 三个以后常用的命令

| 命令 | 什么时候用 |
|---|---|
| `idf.py -p COM5 monitor` | 只看日志，不重新烧录 |
| `idf.py -p COM5 app-flash` | **只烧应用程序**，不动分区表、bootloader，也不清空 NVS 里保存的 WiFi 等数据；日常改代码用它更快 |
| `idf.py -p COM5 erase-flash` | 整片擦除。**NVS 里保存的配网信息、计数等会全部丢失**，只在想“恢复出厂”时用 |

> 经验：项目做大以后，板子里往往存着配网信息和校准数据。日常更新只烧应用分区，可以避免每次烧录后都要重新配网、重新校准。

## 6. 验证情况

- 作者用 ESP32-S3 N16R8 开发板，经串口芯片的 USB 口反复烧录、只烧应用分区、烧录后哈希校验，均实际做过。
- 不同厂家的板子按键位置、USB 口丝印可能不同，以你手上板子的丝印为准。

## 官方参考

- [ESP-IDF 烧录与监视（ESP32-S3）](https://docs.espressif.com/projects/esp-idf/en/stable/esp32s3/get-started/index.html)
- [IDF Monitor 说明](https://docs.espressif.com/projects/esp-idf/en/stable/esp32s3/api-guides/tools/idf-monitor.html)
