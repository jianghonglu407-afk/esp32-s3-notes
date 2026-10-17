# 05｜常见弹窗、安装问题与软件清理

[返回首页](../README.md) · [Profile](01-profiles.md) · [ESP32](02-esp32-s3.md) · [STM32](03-stm32-hal.md) · [Keil](04-keil.md)

## 先分清四种“配置”

| 看到的内容 | 选择依据 |
|---|---|
| Python／STM32／ESP32 Profile | 当前在做哪一类项目 |
| CMake 的 Debug／Release 预设 | 调试构建还是发布构建，初学先选 Debug |
| Python 解释器列表 | 当前 Python 项目需要哪套依赖 |
| `esp32s3`、其他 MCU 型号 | 开发板上真实使用的芯片 |

它们不是同一组选项。选好 STM32 Profile 后，仍然可能需要选 Debug 和具体芯片。

## STM32Cube Core 说缺少 CMake Tools

![缺少 CMake Tools 的提示](../images/11-core-dependency.png)

这表示**当前 Profile 的插件依赖不完整**，不代表 HAL 库损坏，也不需要立刻重装整个 CubeMX。

可以直接点提示中的 **安装并重新加载**，补齐依赖；如果没有自动完成，再按下面步骤检查。

1. 确认当前是 `STM32` Profile。
2. 在扩展商店搜索 `CMake Tools`，找到 **Microsoft** 发布的 `ms-vscode.cmake-tools`。
3. 安装或启用它，并保留 ST 扩展的其他依赖。
4. 保存文件后重新加载窗口。可在命令面板搜索 **Developer: Reload Window／开发人员：重新加载窗口**。
5. 再检查 STM32 扩展能否识别工程。

分离 Profile 时不要只保留“同一厂商”的插件；跨厂商依赖也要保留。补齐后旧通知可能还留在右下角，可关闭；如果重载后又出现新的同类提示，继续检查当前 Profile 的依赖，而不是默认它都是旧消息。

## C/C++ 提示有预发行版，选什么

![C/C++ 预发行版与 ESP-IDF 提示](../images/12-extension-notices.png)

如果正在按教程搭环境，点 **否**，先使用稳定版。这个提示不是编译错误，不需要为它换一套编译器。

## “未找到标准 ESP-IDF 项目，是否仍然激活”

按当前项目处理：

- 正在写 STM32 或 Python：不用点“仍然激活”，关闭通知，检查当前 Profile 是否合适。
- 正在写 ESP32：检查是否打开了完整 ESP-IDF 工程根目录，是否包含项目的 `CMakeLists.txt` 和 `main`。
- 刚切换过 Profile：旧通知可能保留。关闭后观察是否重新出现，必要时重载窗口。

不要为了消除一个提示，就在所有项目里强行激活 ESP-IDF。

## “是否将 CMake 项目配置为 STM32Cube 项目”

如果当前打开的就是 CubeMX 生成的 STM32 工程，点 **是**；接着选择 **Debug** 预设。

如果是 ESP-IDF 工程或其他普通 CMake 项目，就不要把它当 STM32Cube 项目配置。先确认目录和 Profile。

## EIM 说没找到 Python，但电脑已经装了

Python 检查失败可能是版本不合适，也可能是安装器没有找到正确解释器。

1. 从已有 Python／Conda 的安装位置找到真实的 `python.exe`。
2. 用它的完整路径检查版本，核对 EIM 页面要求的范围。
3. 版本合适时，让 EIM 从能找到这个 Python 的终端启动，或使用该版安装器支持的 Python 选择方式。
4. 没有合适版本时，再使用 EIM 的 **Install Python**，之后点 **Recheck Python Installation**。

以下只是检查命令，**路径必须替换成自己的**；它不会安装任何包：

```powershell
& 'D:\Python312\python.exe' --version
& 'D:\Python312\python.exe' -c 'import pip, venv, ssl, ctypes; print("Python components OK")'
```

已有 Anaconda 不代表必须重装，也不代表应该把 ESP-IDF 的依赖塞进 Conda base。ESP-IDF 的依赖由专用环境承接。

## EIM 一直显示 0%，是不是卡死了

先展开安装日志，再看实际下载文件是否增长、修改时间是否变化。本次曾出现界面停在 `Launching installer subprocess`，但后台仍在解压的情况。

- 日志／文件仍在变化：继续等，不要同时再开一套安装器。
- 有明确报错：记录报错全文和对应文件地址，再处理。
- 长时间无变化：保留日志和现有文件，先判断是网络、磁盘、权限还是子进程问题。

“安装进程退出”“目录已经出现”“进度条 100%”都不能单独代替最终验证。最后要实际运行工具并编译示例。

## SDK 选了 D 盘，为什么 C 盘仍然增加

大文件可能分别放在：SDK、工具、下载缓存、专用 Python 环境。它们不一定共享一个根目录。小型安装登记、插件本身和用户设置也可能保留在 C 盘。

先检查实际路径，再决定是否迁移。已经能编译的环境，不建议为了统一目录直接剪切过去。

如果确实需要迁移，应先保留旧副本、修正安装登记和环境配置，再做依赖与编译验证。Python 虚拟环境不能保证直接复制后就能正常工作；如果不熟悉迁移，优先使用官方工具支持的方式，或重装到正确位置。

## idf.py 找不到，或运行时缺 Python 模块

先确认：

1. 当前是 `ESP32` Profile。
2. 通过 **ESP-IDF: Select Current ESP-IDF Version** 选好了工程使用的版本。
3. 终端是扩展创建的 **ESP-IDF Terminal**，而不是之前一直开着的普通终端。

在正确的 ESP-IDF 环境中可以检查：

```powershell
idf.py --version
python -m pip check
```

`pip check` 通过只表示包依赖关系没有被检查出冲突，不能代替实际启动和编译。若仍缺模块，保留完整错误，核对报错中的解释器路径；不要直接向系统 Python 或其他 Conda 环境反复安装同名包。

## 编译慢、内存吃紧怎么办

先区分：运行内存是 RAM，硬盘剩余空间是磁盘容量。装包占硬盘，编译和虚拟机会占运行内存。

- 先关闭不用的虚拟机和大型程序。
- ESP-IDF 项目可在其工具终端设置 `$env:IDF_PY_BUILD_JOBS = '2'` 后构建。
- CMake 项目可在已有构建命令中使用 `--parallel 2`。
- 保留 `build` 有利于增量编译；每次清空都会增加下一次完整构建的耗时。

不保证换代理能解决编译问题。只有下载受阻时，才去核对下载地址、网络和代理规则。

## 哪些东西可以清理

先保存工程，并确认需要保留的软件都能正常工作。

| 内容 | 如何处理 |
|---|---|
| 下载的安装器、ZIP | 安装完成并验收后通常可删除；以后可能需要重新下载 |
| 工程的 `build` | 一般可重新生成；想保留增量构建速度就先留着 |
| 已验证替代环境后的旧工具副本 | 确认没有工程或配置引用后再清理 |
| 正在使用的 SDK、tools、专用 Python | 保留；这些不是仅供下载用的缓存 |
| `.ioc`、源码、`.uvprojx`、工程配置 | 保留；其中有自己的配置和代码 |
| `eim_idf.json` 等安装登记 | 不因体积小或留在 C 盘就删除；它可能用于发现环境 |
| 旧软件的完整卸载 | 使用 Windows“已安装的应用”或软件自带卸载器，不先手动删安装目录 |

### 独立 CubeIDE、CubeMX、Keil 可以都删吗

不能只看名字相似，就认定它们重复。

- **CubeIDE：**如果只需要当前已验证的 VS Code 开发路线，可在替代环境实际通过后考虑卸载。还依赖它的 MP157/M4、厂商示例或调试流程时先保留。
- **CubeMX：**图形配置、生成初始化代码用。只卸载 CubeIDE，不等于也要卸载 CubeMX。
- **Keil：**Keil Assistant 会调用它；仍用这个插件维护旧工程时要保留。
- **CubeProgrammer、J-Link/ST-Link 驱动：**可能还用于其他开发板和烧录流程，不能一并当垃圾删除。

本次实际做过：独立 CubeMX 与 F103 工程通过 → 卸载旧 CubeIDE → 再次完整编译通过。这个结果只证明该样例不依赖旧 IDE，不代表读者电脑上所有工程都已验证。

### Windows 出现管理员确认框

安装驱动或卸载系统级软件时，可能出现“是否允许此应用对你的设备进行更改”。先核对应用名称和正在执行的操作，确认是自己刚启动的安装／卸载再点“是”。

没有确认或确认被取消，卸载可能没有执行。应检查程序文件和“已安装的应用”登记，而不是把命令已发出写成卸载成功。

## 遇到其他问题，先提供什么

描述当前项目类型、正在使用的 Profile、软件版本、刚做的操作，并提供**最后一段完整错误日志**。截图尽量包含报错正文，分享前检查是否有密码、密钥或不想公开的个人信息。

相关官方入口：[EIM FAQ](https://docs.espressif.com/projects/idf-im-ui/en/latest/faq.html)、[ESP-IDF 扩展文档](https://docs.espressif.com/projects/vscode-esp-idf-extension/en/latest/)、[ST VS Code 文档](https://dev.st.com/stm32cube-docs/stm32cubeide-vscode/latest/en/index.html)。
