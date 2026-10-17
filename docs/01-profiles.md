# 01｜把 Python、STM32、ESP32 分成不同配置文件

[返回首页](../README.md) · [下一章：ESP32-S3](02-esp32-s3.md)

**本章目标：**在 VS Code 里建立三套插件和设置，打开不同项目时选择对应的一套。不需要安装三份 VS Code。

## 1. “配置文件”不是必须手写的 JSON 文件

VS Code 菜单中的“配置文件”指 **Profile**。可以把它理解为“编辑器的工作模式”。

- 写 Python 时使用 Python、Pylance、Jupyter。
- 写 STM32 时使用 ST 官方扩展和 CMake Tools。
- 写 ESP32 时使用乐鑫 ESP-IDF 扩展。

它与项目里的 `.vscode/settings.json` 不是同一件事：

| 配置放在哪里 | 管什么 | 是否每次都要新建 |
|---|---|---|
| Profile | 这一类项目常用的插件、编辑器设置 | 通常一类用途建一个即可 |
| 项目的 `.vscode/settings.json` | 当前项目特有的路径、编译选项等 | 有需要再建；也可能由插件生成 |
| Python 的 `.venv`／Conda 环境 | Python 本体和该项目安装的包 | 按项目需要创建或选择 |

Profile 不会把系统 PATH、所有终端环境和 Python 依赖都隔离开。它主要解决“编辑器插件和设置混在一起”的问题。

## 2. 新建三个 Profile

先保存正在编辑的文件，然后：

1. 点击左下角 **齿轮 → 配置文件**，进入配置文件管理页面。也可在命令面板搜索 `Profiles`。
2. 点击 **新建配置文件／New Profile**。
3. 命名为 `Python`。
4. 如果默认配置已有常用插件，可以选择**从默认配置复制**；若还没有配置过，选择**空配置文件**。
5. 创建后切换到它。再分别建立 `STM32`、`ESP32`。

名称可以自行调整，例如全小写 `stm32`，不影响功能。不同 VS Code 版本的入口文字可能略有不同，以配置文件管理页面为准。

**成功标志：**管理页面能看到三个配置文件；切换后窗口标题或左下角标记会显示当前名称。

## 3. 在每个 Profile 中整理插件

先切到要整理的 Profile，再按 **Ctrl + Shift + X** 打开扩展。**复制默认配置后，其他语言的插件也会复制过来，需要逐项整理。**

| Profile | 主要保留／安装 | 暂时不需要 |
|---|---|---|
| Python | Microsoft 的 Python；Pylance、Python Debugger 等依赖；需要 Notebook 时再装 Jupyter | ESP-IDF、STM32 开发扩展 |
| STM32 | ST 官方 STM32 扩展及其依赖；**Microsoft CMake Tools**；维护 Keil 工程时再装 Keil Assistant | Python/Jupyter、ESP-IDF |
| ESP32 | Espressif Systems 的 ESP-IDF 扩展及其依赖 | STM32 开发扩展、Jupyter |

中文语言包、主题等可以按习惯保留。扩展列表是用途清单，不是要求你手动逐个安装所有底层组件；安装主扩展时，按提示补齐依赖即可。

### 已有插件怎么处理

在当前 Profile 的扩展页面，使用齿轮菜单选择禁用或卸载不相关扩展，核对操作作用于当前 Profile。不要在资源管理器里手动删除 `.vscode/extensions` 目录；其他 Profile 可能还在共用里面的文件。

**不要按“发布者不同”就删除依赖。**ST 官方 STM32Cube Core 也依赖 Microsoft 的 CMake Tools，后者必须保留。不要误删，也不要默认把列表里全部扩展装上。

**成功标志：**STM32 Profile 中保留 ST 工具和 CMake Tools；ESP32 Profile 中保留 ESP-IDF。扩展没有因为缺少依赖而报无法激活。

## 4. 让项目记住自己的 Profile

以 STM32 项目为例：

1. 用 **文件 → 打开文件夹** 打开项目根目录。
2. 切换到 `STM32` Profile。
3. 若提示重新加载窗口，保存文件后同意。
4. 以后再打开这个目录，VS Code 通常会沿用它关联的 Profile。

可以在配置文件管理页的 **Folders & Workspaces／文件夹和工作区** 中检查关联。若切换错了，重新选择正确 Profile 即可，不需要重装 SDK。

### 项目根目录怎么认

| 项目 | 通常应打开的目录 |
|---|---|
| ESP-IDF | 包含 `CMakeLists.txt` 和 `main` 的目录 |
| STM32 HAL/CMake | 包含 `.ioc`、`CMakeLists.txt`、`Core` 的目录 |
| Keil 工程 | 包含 `.uvproj` 或 `.uvprojx` 的目录 |
| Python | 自己存放脚本、Notebook 的项目目录 |

不要只打开 `main.c` 一个文件，也不要只打开工程下的 `.vscode` 子目录。

## 5. Python Profile 还要选择解释器

Python 插件负责编辑器功能，**实际运行代码还需要电脑上的 Python**。

1. 在 Python Profile 中打开自己的项目文件夹。
2. 按 **Ctrl + Shift + P**，搜索 **Python: Select Interpreter**。
3. 选择该项目使用的 Python、`.venv` 或 Conda 环境。已有能用的环境可以直接复用。
4. 新建 `hello.py`，输入：

```python
import sys

print("Python 可以运行了")
print("当前解释器：", sys.executable)
```

使用 Python 扩展的运行按钮运行，检查输出的解释器路径是不是自己选择的那一个。普通终端中已有的 `python` 命令不一定会随解释器选择自动改变；必要时新建终端再检查。

尚未安装 Python，可先从 [Python 官网](https://www.python.org/downloads/windows/)安装适用版本；准备同时给 EIM 使用时，先核对该版 EIM 支持的 Python 范围。**不需要只为安装 ESP-IDF 再装一整套 Anaconda。**

## 6. 以后需要手写哪些配置

新手先让插件生成默认配置。遇到明确需求时，再改对应文件：

- 只是切换 Python／STM32／ESP32：切 Profile。
- 只是切换 Python 环境：选解释器。
- 某个项目要指定 SDK 路径：改该项目的工作区设置。
- 编译、下载、调试有特殊要求：再按对应工具添加任务或调试配置。

不要一开始就复制来源不明的 `settings.json`、`tasks.json`、`launch.json`、`c_cpp_properties.json`；里面的绝对路径很可能不适合你的电脑。

参考：[VS Code Profiles](https://code.visualstudio.com/docs/configure/profiles)、[Python 环境](https://code.visualstudio.com/docs/python/environments)。
