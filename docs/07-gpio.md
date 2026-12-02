# 07｜GPIO：按键控制 LED

[返回首页](../README.md) · [上一章：烧录](06-flash-monitor.md) · [下一章：PWM 舵机](08-pwm-servo.md)

**本章目标：**按一下 BOOT 键，外接 LED 亮/灭切换一次。学会引脚输入、输出和按键消抖。

例程：[`examples/01_gpio_button_led`](../examples/01_gpio_button_led/main/main.c)

## 1. 接线

| 元件 | 接到 |
|---|---|
| 按键 | 直接用板上的 BOOT 键（GPIO0），不用接线 |
| LED 长脚(+) | 330Ω 电阻 → GPIO4 |
| LED 短脚(-) | GND |

电阻一定要串：GPIO 直接怼 LED 会电流过大。330Ω～1kΩ 都可以，越大越暗。

## 2. 运行

```powershell
cd examples\01_gpio_button_led
idf.py set-target esp32s3
idf.py -p COM5 flash monitor
```

**成功标志：**串口显示 `就绪：按 BOOT 键切换 GPIO4 上的 LED`；每按一次 BOOT，LED 状态切换，串口打印次数。

## 3. 代码里要看懂的三件事

**① `gpio_config()` 配置引脚**

一次说清楚：哪个引脚、输入还是输出、要不要上拉。按键打开**内部上拉**：没按时被拉到 1，按下接地变成 0，所以代码里“按下”是 `gpio_get_level() == 0`。

**② 消抖**

机械按键按下的瞬间会在 0 和 1 之间乱跳几毫秒。例程每 10ms 读一次，**连续 3 次相同**才认为状态真的变了。不消抖的话，按一下可能被当成按了好几下。

**③ 边沿检测**

只在“上次没按、这次按了”的那一刻切换 LED。否则按住不放，LED 会一直闪。

## 4. 举一反三

很多传感器模块的输出本质也是“高/低电平”，读法和按键一样：

| 模块 | 读法提示 |
|---|---|
| TTP223 触摸模块 | 默认摸到时 OUT 输出高电平，用下拉或不加上下拉 |
| 红外避障模块 | 常见是检测到物体时 OUT 输出**低**电平 |

**注意电压：**ESP32-S3 的 GPIO 只能接 3.3V 信号。模块用 5V 供电时，它的输出可能是 5V，不能直接接 GPIO；优先给模块接 3V3，或者先确认输出电平。

## 5. 常见问题

| 现象 | 原因 |
|---|---|
| LED 一直不亮 | 正负接反；电阻接到了别的排针；引脚号写错 |
| 按一下切换好几次 | 消抖时间不够，把 `STABLE_COUNT` 调大 |
| 程序跑一会儿重启，提示 watchdog | 在循环里没有 `vTaskDelay()`，空转占满了 CPU |

**哪些引脚别乱用：**GPIO0、3、45、46 是启动相关引脚；带 PSRAM 的模组（如 N16R8）通常还占用 GPIO35～37。具体以你模组的数据手册为准。

## 6. 验证情况

- BOOT 键 = GPIO0、触摸和红外模块按 3.3V 供电读电平，作者在自己的 ESP32-S3 项目里实物用过。
- 本章独立例程：电脑端编译通过，**尚未单独上板运行**。外接 LED 所用的 GPIO4 是为例程选的空闲引脚，作者项目里没有用过这个脚。

## 官方参考

- [GPIO 驱动（ESP32-S3）](https://docs.espressif.com/projects/esp-idf/en/stable/esp32s3/api-reference/peripherals/gpio.html)
