# 03｜STM32F103：用 CubeMX 建 HAL 工程，在 VS Code 编译

[返回首页](../README.md) · [配置文件](01-profiles.md) · [已有 Keil 工程看这里](04-keil.md)

**本章目标：**生成 STM32F103C8T6 的 HAL/CMake 空白工程，并在 VS Code 中编译。先用内部时钟、保留 SWD 调试引脚，不依赖电机或传感器。

## 1. 先确认自己走哪条路线

| 你的情况 | 建议 |
|---|---|
| 新项目，打算用 HAL | 按本章继续 |
| 已有能运行的 `.uvprojx` 标准库工程 | 先看[第 04 章](04-keil.md)，不用为了换编辑器就迁移库 |
| 使用 STM32MP157 | 本章不是 MP157 完整教程。A7/Linux 与 M4 固件需要分别配置 |

**F103 用普通 STM32CubeMX，不选 STM32CubeMX2。**目前 ST 按器件和 HAL 代际划分支持范围，MX2 不是能直接替换旧版的通用升级版。F1 和 MP1 在普通 CubeMX 的支持列表中，见 [ST 官方支持表](https://www.st.com/content/st_com/en/stm32cubemx.html)。

## 2. 安装 VS Code 的 ST 官方扩展

1. 切换到 `STM32` Profile。
2. 按 **Ctrl + Shift + X**，搜索 `STM32`。
3. 找到发布者为 **STMicroelectronics** 的官方 STM32 扩展包，ID 为 `stmicroelectronics.stm32-vscode-extension`。
4. 安装它，并保留安装时带入的依赖。

**Microsoft 的 CMake Tools（`ms-vscode.cmake-tools`）也要保留。**不要因为它不是 ST 发布的，就从 STM32 Profile 删掉；本次使用的 STM32Cube Core 依赖它。

若扩展提示安装 `stlink-gdbserver`、`programmer`、`pack-manager` 等 **cube bundles**，这是配套工具安装。按需要查看许可并同意安装；它不等于安装 CubeMX2，也不等于安装一个完整的独立 CubeIDE。

工具下载可能占用 C 盘用户目录。如果希望自定义位置，在首次安装前阅读 [ST 工具包文档](https://dev.st.com/stm32cube-docs/stm32cubeide-vscode/latest/en/docs/markup/basic_concepts/bundles.html)。安装或更新正在进行时，不要直接搬动目录。本次没有迁移正在使用的 STM32 bundles。

## 3. 安装普通 CubeMX

1. 打开 [ST 官方 CubeMX 下载页](https://www.st.com/en/development-tools/stm32cubemx.html)。
2. 找到普通 **STM32CubeMX 的 Windows 版本**，不要选 CubeMX2。
3. 下载、解压并运行 Windows 安装器；按官网要求完成账号登录或下载确认。
4. 安装位置可选 `D:\ST\STM32CubeMX`，换成自己的盘符也可以。
5. 启动 CubeMX，确认能进入主界面。

本机验证版本为 **6.18.1**。本机采用 ST 官方完整更新包独立部署，包含自带 Java；这里的新手路线优先使用官方 Windows 安装向导，没有要求读者照搬部署脚本。现代 CubeMX 安装包通常包含所需 Java，以该版本说明为准。

### 让 VS Code 找到 CubeMX

在 `STM32` Profile 打开设置，搜索 `STM32CubeMX` 或 `executablePath`，在 ST 扩展的 **普通 CubeMX 可执行文件路径**中选择实际程序，例如：

```text
D:\ST\STM32CubeMX\STM32CubeMX.exe
```

如果设置界面找不到，可在当前 Profile 的设置 JSON 中添加这一项。与已有设置合并，不要覆盖整个文件：

```json
{
  "stm32cube-ide-core.configuration.productSTM32CubeMX.executablePath": "D:\\ST\\STM32CubeMX\\STM32CubeMX.exe"
}
```

这是本次 Core 1.5.0 使用的设置名，后续版本请按设置页面核对。JSON 中反斜杠写成 `\\`，与 Windows 文件路径的显示方式不同。

## 4. 用 CubeMX 创建 F103 工程

1. 在 CubeMX 选择 **New Project／新建工程**，进入 MCU Selector。
2. 搜索并选中 `STM32F103C8T6`，核对封装和型号。不要只因为名字相似就选另一个芯片。
3. 在 **System Core → SYS** 中把 Debug 选为 **Serial Wire**，保留 PA13/PA14 的 SWD 接口。
4. 第一次验证先使用内部 **HSI** 时钟，不启用外部晶振。这样不依赖开发板是否装有特定频率的晶振。
5. 不添加电机、传感器或其他外设，先保持工程最小。

进入 **Project Manager**，核对：

| 选项 | 示例 |
|---|---|
| Project Name | `f103_hal_minimal` |
| Project Location | 自己的项目目录，例如 `D:\projects\stm32` |
| Toolchain / IDE | **CMake** |
| MCU 软件包 | 与 F103 对应的 **STM32CubeF1** |

CubeMX 的“工程位置”选项可能会在父目录下再建立同名工程文件夹，以生成后的实际文件为准。不要把新工程生成到已有平衡车或 UWB 工程目录里。

首次生成时，如提示下载 STM32CubeF1 软件包，按提示安装；已有满足版本要求的软件包可复用。本机验证使用 STM32CubeF1 **1.8.7**。若下载要求 ST 账号，按官网流程登录，不把密码写进工程文件。

点击 **GENERATE CODE／生成代码**。

**成功标志：**实际生成一个文件夹，里面至少能看到 `.ioc`、`CMakeLists.txt`、`CMakePresets.json`、`Core`、`Drivers` 等内容。只有弹出“生成完成”字样，还不等于编译通过。

## 5. 在 VS Code 打开并选择 Debug

1. 用 **文件 → 打开文件夹**打开刚生成的整个工程根目录。
2. 确认当前 Profile 为 `STM32`。
3. 如果提示 **“是否将发现的 CMake 项目配置为 STM32Cube 项目？”**，对这个新生成的 STM32 工程点 **是**。
4. 如果没有自动识别，进入 STM32 扩展视图，使用 **Discover STM32Cube project** 查找工程。
5. 配置预设选择 **Debug**，初学时先使用它；`Release` 留到以后再比较。

若缺少编译工具，按 ST 扩展的提示安装对应 **GNU Tools for STM32（GCC）**、CMake、Ninja，不要把 Keil 的 ARMCC 编译器路径填入这个 CMake 工程。

首次看到依赖错误时，先看[第 05 章](05-troubleshooting.md#stm32cube-core-说缺少-cmake-tools)，不要直接重装整套环境。

## 6. 执行构建

使用 CMake／STM32 视图中的 **Build／生成**按钮，查看输出。也可以在 ST 工具环境已经生效的工程终端执行：

```powershell
cube cmake --preset Debug
cube cmake --build --preset Debug --parallel 2
```

这些命令需要 `cube` 能被该终端识别、项目依赖已配置。普通 PowerShell 中找不到 `cube` 时，先回到插件的工具终端，不要立刻随意修改全局 PATH。纯 CubeMX 生成的工程也可直接使用插件中的 CMake Build 功能，不要求先手写工具包锁定文件。

**成功标志：**编译、链接无错误，并生成类似：

```text
build/Debug/f103_hal_minimal.elf
```

本机这个最小工程完整编译通过，卸载独立 CubeIDE 后再次完整编译也通过。验证结果为 FLASH 使用约 3600 B、RAM 使用约 1584 B；这是特定配置的结果，读者不必追求字节数相同。

## 7. 以后从哪里写代码

| 文件／目录 | 用途 |
|---|---|
| `f103_hal_minimal.ioc` | CubeMX 的引脚、时钟和外设配置 |
| `Core/Src/main.c` | 程序入口，开始学习时重点看这里 |
| `Core/Src`、`Core/Inc` | 应用代码和头文件；中断等初始化文件也在其中 |
| `Drivers` | 官方 HAL、CMSIS 等依赖，一般不直接修改 |
| `cmake`、`CMakeLists.txt` | 构建配置 |
| `build` | 编译生成物，可以重新生成 |

重新用 CubeMX 生成代码时，自写代码放在 `USER CODE BEGIN/END` 区域，或独立用户模块内，避免被覆盖。

模块化不等于拆很多文件。例如一个简单舵机功能通常用 `servo.c`、`servo.h` 就够；内部的初始化、角度换算和辅助函数可以放在同一个 `.c`，用函数与注释区分。

## 8. HAL 和标准库是什么关系

两者都提供外设接口。HAL 对传输状态、超时、回调等做了更多封装，配合 CubeMX 通常更方便搭新项目；并非每个函数都比标准库短，也不会替你解决所有硬件问题。

F103 这条路线使用 HAL1。已有 SPL 标准库工程可以继续维护；后面需要迁移时，再逐项处理时钟、初始化、中断和驱动接口，不是只改几个函数名。

## 9. 编译后再考虑烧录

ST-Link、J-Link 需要相应驱动和正确的 SWD 接线。先按实际开发板和调试器说明检查供电及接口，再配置下载、调试；不要套用别的板子的连接图。

本次未进行板端烧录和调试测试。保留 SWD、安装调试扩展，不等于已经验证硬件连接。

参考：[ST 官方安装说明](https://dev.st.com/stm32cube-docs/stm32cubeide-vscode/latest/en/docs/markup/getting_started/installation.html)、[官方首次创建工程流程](https://dev.st.com/stm32cube-docs/stm32cubeide-vscode/latest/en/docs/markup/getting_started/first_project_creation.html)。
