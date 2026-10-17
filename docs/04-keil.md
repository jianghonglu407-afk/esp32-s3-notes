# 04｜已有标准库工程：用 Keil Assistant 在 VS Code 中继续开发

[返回首页](../README.md) · [新建 HAL 工程](03-stm32-hal.md) · [常见问题](05-troubleshooting.md)

**本章目标：**理解 Keil Assistant 能做什么，并用它打开已有 Keil 工程。保留原来的驱动库与编译器，不先做工程迁移。

## 1. 插件起什么作用

流程是：

```text
VS Code 编辑源文件
    → Keil Assistant 发出构建／下载命令
        → 本机 Keil 使用原工程的配置执行
```

插件是连接工具，**不能代替本机 Keil 安装**。它不把标准库自动变成 HAL，也不会把 Keil 工程自动变成 CMake 工程。

本章对应 **CL 的 Keil Assistant 1.7.0**，扩展 ID 为 `cl.keil-assistant`。作者仓库已归档，说明插件不再更新；这里用于理解和维护已有工作方式，不作为所有新项目的必装项。[作者说明](https://github.com/github0null/keil-assistant)

## 2. 它能做什么，哪些还需要其他工具

| 功能 | 说明 |
|---|---|
| 加载工程 | 显示 Keil 的文件分组，支持 C51／ARM 工程 |
| Build／Rebuild | 调用 Keil 编译或完整重新编译 |
| Download | 调用 Keil 下载功能，把固件写入开发板；不是下载网上的软件 |
| 切换 Target | 切换工程内的目标配置 |
| 配合代码分析 | 生成 `c_cpp_properties.json`，供 Microsoft C/C++ 扩展使用 |
| 完整断点、单步调试 | 插件本身不提供完整流程，通常继续用 Keil，或另配 VS Code 调试环境 |
| 新建工程、配置芯片和编译选项 | 按作者工作流先在 Keil 中完成，之后保存并让插件刷新 |

本机已核对插件和 Keil 文件，**还没有通过该插件实测编译、烧录**；下面操作按作者说明整理。不要把插件已安装理解成下载器和硬件都已验证。

## 3. 使用前准备

1. 确认已有工程在 Keil 中能正常编译；第一次最好保留完整备份。
2. 电脑保留支持该工程的 Keil uVision 5 或以上版本，以及工程需要的编译器。
3. 在选定的 Profile 中安装 **Keil Assistant** 和 **Microsoft C/C++**。

维护旧工程时保持原来的 ARMCC／Arm Compiler 版本和目标选项，先不要一边更换编辑器、一边升级编译器。

## 4. 设置 UV4.exe 路径

在扩展设置中搜索 `KeilAssistant`，找到：

- STM32／ARM 工程：**KeilAssistant.MDK.Uv4Path**。
- 8051 工程：**KeilAssistant.C51.Uv4Path**。

点击浏览或填写电脑上真实存在的 `UV4.exe`，例如：

```text
D:\Keil_v5\UV4\UV4.exe
```

这只是路径示例。不要填写 `armcc.exe`，也不要根据目录名字猜测安装的是 ARM 还是 C51；实际应检查这套 Keil 是否包含工程所需编译器。

## 5. 打开原工程并编译

1. 用 VS Code 打开 `.uvproj`／`.uvprojx` 所在的文件夹。
2. 在 Keil Assistant 工程视图中打开项目；若自动识别，就选择正确工程和 Target。
3. 修改源文件并保存。
4. 点击插件的 **Build**；需要重新编译所有内容时用 **Rebuild**。
5. 检查 Keil 构建日志，确认无错误。

第一次不要只复制几个 `.c` 文件到空文件夹；保留原工程、库、启动文件、头文件目录和相对路径。

如果要新增／删除源文件、调整头文件路径或编译选项，按该插件的工作流回 Keil 修改工程并 **保存所有**，插件会刷新工程视图。只在 VS Code 资源管理器中新建 `.c` 文件，不保证它已进入 Keil 的编译清单。

## 6. 下载和调试怎么做

先在 Keil 工程中配置正确的芯片、调试器和 Flash 下载算法，确认供电、驱动和接线后，再使用插件的 **Download**。

如果要逐行执行、看变量和寄存器，可以继续在 Keil 中调试。使用 VS Code 里的其他调试扩展属于另一个配置步骤，不能因为装了 Keil Assistant 就默认可用。

## 7. 为什么代码补全和编译可能表现不同

编译由 Keil 负责，补全由 VS Code 的语言插件负责。红色波浪线不一定表示 Keil 编译失败；反过来，没有波浪线也不保证能编译。

如果同一个 `STM32` Profile 同时维护 HAL/CMake 和 Keil 工程，注意两套代码分析设置可能不同：HAL 路线常用 ST 的 clangd，Keil Assistant 会为 Microsoft C/C++ 生成配置。

先检查当前工程使用哪套代码分析工具，不要为了修复一个旧工程，就把整个 Profile 的设置反复覆盖。长期同时维护两类工程时，可以按需增加一个 `STM32-Keil` Profile，只保留 Keil 所需的插件；初学者不必一开始就建立它。

**成功标志：**工程分组能正常加载，Build 实际调用 Keil 并通过。之后再分别验证下载与调试。
