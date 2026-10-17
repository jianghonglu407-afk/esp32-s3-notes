# ESP32-S3 开发环境搭建：Windows + VS Code + ESP-IDF

> 整理自一次实际安装与排错，实测完成时间：2026-10-17。目标是用已有 VS Code 编写、编译 ESP32-S3 程序，并准备后续 USB 烧录环境。
>
> **已验证：** ESP-IDF v6.1 安装、工具迁到 D 盘、Python 依赖检查、ESP32-S3 官方 hello_world 完整编译。
> **待验证：** 实际开发板的 USB 驱动、COM 口、烧录和板端运行。本轮没有连接开发板。

**如果你的电脑就是本次已经配置好的这台，直接看第 9 节，后续复用环境即可。**

## 1. 先分清要安装什么

整个环境可以理解为：

```text
VS Code：编辑代码和操作界面
    └─ ESP-IDF 官方扩展：连接 VS Code 与开发工具
          └─ EIM 安装管理器：负责安装与登记开发环境
                ├─ ESP-IDF SDK：芯片软件框架
                ├─ 编译、调试、烧录工具
                └─ ESP-IDF 专用 Python 虚拟环境
```

VS Code 扩展本身不是完整编译环境。安装扩展后，还需要让 EIM 配好 SDK、工具链和 Python 依赖。

本路线在 Windows 宿主机运行，不需要为了 ESP32 再开虚拟机；也不需要另外安装 Arduino IDE 或 PlatformIO。S3 开发板的普通下载优先使用 USB，J-Link 不作为本教程的必备工具。

### 本次使用的版本

| 项目 | 本次实测版本／选择 |
|---|---|
| 目标芯片 | ESP32-S3，安装器中选择 `esp32s3` |
| 编辑器扩展 | ESP-IDF 2.3.0，发布者 Espressif Systems |
| 扩展 ID | `espressif.esp-idf-extension` |
| EIM | v0.20.1 |
| ESP-IDF | 稳定标签 `v6.1` |
| 创建专用环境所用 Python | 已有 Anaconda Python 3.12.7 |
| 额外功能 | `core` + `ide` |

**版本按工程要求选择。**本次准备以 `78/xiaozhi-esp32` 官方主工程为基础做 S3 桌宠；当时主工程要求 ESP-IDF ≥ 6.0.1，推荐 v6.1。旧教程、旧分支或其他作者的工程可能要求 5.x，不能混用。本表是这次安装记录，不代表今后所有工程都必须使用 v6.1。

## 2. 安装唯一需要手动挑选的 VS Code 扩展

1. 打开 VS Code，按 **Ctrl + Shift + X**。
2. 搜索 `ESP-IDF`。
3. 安装发布者为 **Espressif Systems** 的官方扩展。

![在扩展商店选择最上方的官方 ESP-IDF 扩展](images/01-extension.png)

本次只需要图中第一项。`ESP-IDF WEB`、`ESP-Engine`、`ESP Crash Decoder` 等不是这条路线的必装项。

## 3. 打开 EIM 安装管理器

按 **Ctrl + Shift + P** 打开命令面板，运行：

```text
ESP-IDF: Open ESP-IDF Installation Manager
```

如果先打开了 `ESP-IDF Basic Usage Guide`：点击左侧 **Configuring the ESP-IDF Extension**，再点击 **Open ESP-IDF Installation Manager**。教程步骤旁的蓝色勾，只表示步骤状态，不能据此认定 SDK 已安装。

若弹出 EIM 下载来源，国内网络可以先选官方提供的 **Espressif (faster in China)**。实际下载是否顺畅仍以本机表现为准。

![EIM 欢迎页面](images/02-eim-welcome.png)

在 EIM 中点击 **Start Installation**，然后选择右上角 **Custom Installation → Start Configuration Wizard**。

![使用自定义安装控制版本和目录](images/03-custom-installation.png)

## 4. 通过 Python 检查：先找已有环境

本次 EIM 页面要求 Python `>= 3.10, < 3.14`，并具备 pip、venv 和 SSL 支持；已有 Python 3.12.7 满足要求。其他 EIM 版本支持的范围以对应界面和官方说明为准。

![Python 检查失败时的界面](images/04-python-check.png)

**页面说没找到合适的 Python，不等于电脑上没有 Python。**本次已有 `D:\anaconda3\python.exe`，只是启动安装器的环境没有搜索到它。

在 PowerShell 中用实际路径检查已有解释器：

```powershell
& 'D:\anaconda3\python.exe' --version
& 'D:\anaconda3\python.exe' -c 'import pip, venv, ssl, ctypes; print("Python components OK")'
```

如果你没有 Anaconda，换成自己实际存在的解释器路径；不要原样使用不存在的路径。

### 本次采用的解决办法

关闭旧 EIM 窗口，在 VS Code 的 PowerShell 终端中逐行运行：

```powershell
$env:Path = "D:\anaconda3;D:\anaconda3\Scripts;D:\anaconda3\Library\bin;$env:Path"
& "$env:USERPROFILE\.espressif\eim_gui\eim-gui-windows-x64-v0.20.1.exe" gui --idf-features ide
```

这会给当前终端及其新启动的安装器临时提供 Python 搜索路径，不修改系统全局 PATH。EIM 文件名需要与本机实际下载版本一致。

重新进入自定义安装。Python 检查通过后，继续下一步。后续依赖应装进 **ESP-IDF 专用虚拟环境**，已有 Anaconda 基础环境只用来创建它。

没有可用解释器时，再使用 EIM 的 Python 安装功能或按官方说明安装支持的版本。

## 5. 选择芯片和 ESP-IDF 版本

### 芯片：只选 esp32s3

1. 取消右上角 **All**。
2. 只选择 **`esp32s3`**，不要看成 `esp32s31`。
3. 点击 **Continue with Selected Targets**。

![芯片选择页，截图中的 All 尚未取消](images/05-target.png)

上图是设置过程中的截图，**All 仍勾选，实际操作需要取消它**。

### SDK：本次只选稳定 v6.1

在 **Stable Releases** 中选择 `v6.1`。下面的 `release-v6.1` 是分支选项，本次不选；其他 SDK 版本也不一起安装。

![选择 Stable Releases 中的 v6.1](images/06-idf-version.png)

## 6. 选择下载镜像

本次采用：

| 类型 | 镜像 |
|---|---|
| SDK 仓库 | `https://git.espressif.com.cn` |
| 工具下载 | `https://dl.espressif.cn/github_assets` |
| Python 包 | `https://pypi.mirrors.ustc.edu.cn/simple` |

![本次选择的下载镜像](images/07-mirrors.png)

点击 **Continue with Selected Mirrors**。这些是本次选择，不是“永远最快”的保证；检测延迟也不等于实际下载速度。

## 7. 功能和工具怎么选

### 功能：core + ide

| 功能 | 本次选择 | 用途 |
|---|---|---|
| `core` | 保持必选 | 开发框架的核心依赖 |
| `ide` | 勾选 | IDE 配套支持 |
| `test-specific`、`ci` | 不选 | 专项测试、持续集成等用途 |
| `docs` | 不选 | 构建 ESP-IDF 自身文档 |
| `mcp` | 暂不选 | 电脑端 ESP-IDF MCP 服务 |

![功能选择页，实际应额外勾选 ide](images/08-features.png)

截图中的 `ide` 尚未勾选，**按本路线安装时需要勾上**。这里不选 `mcp`，不会妨碍以后在小智固件中实现 AI 工具调用；它们是不同软件层面的功能。

### 工具：保留 Required Tools

本次安装器列出的必选工具保持默认；可选的 `qemu-xtensa` 不勾。本项目使用实际开发板，先不配置模拟器。

![保留必选工具，暂不选择 QEMU](images/09-tools.png)

## 8. 目录设置：一次核清三种路径

**这是本次最值得记住的坑：SDK 主目录、工具目录和下载缓存目录，可能是独立设置。只改上方主目录，不能证明工具也到了 D 盘。**

推荐将本次环境的主要文件统一放到：

| 内容 | 期望路径 |
|---|---|
| SDK 主目录 | `D:\esp`，具体 SDK 位于 `D:\esp\v6.1\esp-idf` |
| 工具下载缓存 | `D:\esp\dist` |
| 工具安装目录 | `D:\esp\tools` |

![安装路径页，截图是尚未修改的默认状态](images/10-installation-path.png)

上图显示的是设置前的 `C:\esp`。操作时：

1. 将主目录改为 `D:\esp`。
2. 勾选 **Use custom tool download / install folder locations (advanced)**。
3. 明确核对／指定下载缓存为 `D:\esp\dist`，工具目录为 `D:\esp\tools`；可用 Browse 选择。
4. 等待路径校验通过，再继续。
5. 安装初期可以保留临时下载包，方便失败时重试。

**证据范围说明：**本次实际先只改了主目录，工具仍落到 `C:\Espressif`，随后才完成 D 盘迁移与编译验收。上面的 GUI 设置顺序是依据官方路径选项整理的改进建议，没有另开一套系统重复重装验证。最终 `D:\esp\tools` 和 `D:\esp\dist` 路径已通过本机实际配置与编译验证。

对于这台已经完成安装的电脑，**不要为了照着本教程再迁移或重装一次**。

### 进度条一直是 0% 怎么看

本次 GUI 长时间显示 `Launching installer subprocess`、0%，后台却已下载并解压工具。

按以下证据判断：

1. 展开 Installation Log，关注新增日志和明确的 ERROR。
2. 看实际下载目录中文件的大小、修改时间是否变化。
3. 看 EIM 安装登记，完成后应有 `finished` 状态。
4. 最后实际启动工具并编译示例。

本机可以用 PowerShell 只读查看登记：

```powershell
$idfRegistration = Get-Content -LiteralPath 'C:\Espressif\tools\eim_idf.json' -Raw | ConvertFrom-Json
$idfRegistration.idfInstalled |
    Select-Object name, status, path, idfToolsPath, python, activationScript
```

`in_progress` 还不能认定完成；即使是 `finished`，也需要完成第 9 节的实际验证。红色日志如果标注 `INFO` 或内容为 `[PASS]`，不能仅按颜色判断失败。

## 9. 回到 VS Code，完成首次编译

在 VS Code 命令面板运行：

```text
ESP-IDF: Select Current ESP-IDF Version
```

选择工具位于 `D:\esp\tools` 的 v6.1。如果提示先打开文件夹，就先打开自己的 ESP-IDF 工程目录。

### 这台电脑直接用已验收的工程

通过“文件 → 打开文件夹”打开：

```text
D:\plan\plan\esp32_projects\hello_world
```

这里已有官方 hello_world 源码和 `.vscode/settings.json`。文件夹不是在任意电脑上都存在；其他电脑可用插件的 **ESP-IDF: New Project** 选择 hello_world 示例，或复制 SDK 的 `examples/get-started/hello_world` 到自己的项目目录。

### 验证命令

在 PowerShell 中逐行运行：

```powershell
. 'D:\esp\tools\Microsoft.v6.1.PowerShell_profile.ps1'
$env:PYTHONUTF8 = '1'
$env:IDF_PY_BUILD_JOBS = '2'
```

然后检查专用 Python 依赖和框架版本：

```powershell
& "$env:IDF_PYTHON_ENV_PATH\Scripts\python.exe" -m pip check
idf.py --version
```

本次结果：`No broken requirements found.`、`ESP-IDF v6.1`。

进入工程并编译：

```powershell
Set-Location -LiteralPath 'D:\plan\plan\esp32_projects\hello_world'
# 新建工程首次需要设置目标；已经正确设置后，日常直接 build。
idf.py set-target esp32s3
idf.py build
```

`PYTHONUTF8=1` 处理本次遇到的字符编码提示；`IDF_PY_BUILD_JOBS=2` 控制并行编译，减少内存压力。它们只影响当前终端；本机示例工程也已保存相应 VS Code 设置。

**这版 IDF 不接受本次曾误用的全局 `idf.py -j 2 ...` 写法。**按上面的环境变量控制并行度即可。

成功标志是末尾出现：

```text
Project build complete.
```

并生成以下文件：

```text
build/hello_world.bin
build/bootloader/bootloader.bin
build/partition_table/partition-table.bin
```

### 本次实际验收

| 项目 | 结果 |
|---|---|
| 配置目标 | `esp32s3` |
| 首次完整构建 | 548 个主构建步骤完成 |
| 应用固件 | `hello_world.bin`，150720 字节 |
| 启动固件 | `bootloader.bin`，21120 字节 |
| 分区表 | `partition-table.bin`，3072 字节 |
| 工具实际路径 | Python、CMake、Ninja、Xtensa GCC 均解析到 D 盘 |
| 板端烧录 | 本轮未进行 |

首次编译会构建大量底层库，耗时明显；后续修改少量代码时通常只增量构建相关部分。

## 10. 安装完哪些东西可以清理

先验证当前工具路径与编译结果，再清理旧副本。正在使用的 `SDK`、`tools`、专用 Python 环境和 EIM 登记文件要保留。

本次已经明确确认并清理的内容：

| 内容 | 作用 | 本轮状态 |
|---|---|---|
| C 盘旧工具／Python 副本 | 迁移时临时保留的回退副本 | 已删除 |
| `C:\Espressif\dist` | 与 D 盘重复的工具下载包 | 已删除 |
| `site-packages.from-eim` | 排错时留下的异常包备份 | 已删除 |
| `D:\esp\pip-cache` | Python 包下载缓存 | 已删除 |
| `D:\esp\dist` | 保留的一份工具安装包缓存 | 保留，约 1.84 GiB |
| `C:\Espressif\tools\eim_idf.json` | 指向 D 盘环境的小型登记索引 | 保留，约 2 KB |

合计清理约 **10.11 GiB**。清理旧工具后，Python 依赖检查和 `idf.py --version` 再次通过。保留或删除缓存不代表软件缺依赖；缓存只是将来重新安装时可复用的下载文件。

`build` 目录可以重新生成，但保留它有利于后续增量编译。本教程包只收录文档与截图，没有包含 SDK、编译工具、Python 环境或这些大型缓存。

## 11. 常见问题速查

| 现象 | 先检查什么 |
|---|---|
| 扩展装了，仍不能编译 | SDK、工具链和专用 Python 环境是否也已安装 |
| EIM 找不到 Python | 用解释器绝对路径检查已有环境，再检查安装器继承的 PATH |
| 改成 D 盘后 C 盘仍增长 | `idfToolsPath`、缓存路径与主目录是否分别指向预期位置 |
| 进度条 0%，日志停住 | 实际文件大小和时间是否还在变；不要仅凭界面判断 |
| 安装器完成，但 idf.py 缺模块 | 当前解释器是否正确；检查该专用环境里的具体包文件 |
| pip check 通过，仍缺模块 | pip check 主要检查声明的依赖关系，不能替代实际启动和编译 |
| Unicode 编码提示 | 在当前开发环境设置 `PYTHONUTF8=1` |
| 电脑内存紧张 | 关闭不用的虚拟机，并用 `IDF_PY_BUILD_JOBS` 限制并行数 |

本次迁移还重新生成了专用 Python 环境和命令入口；**这是一次排错经历，不是每次安装的必做步骤。**后续优先复用已经验收的环境。

## 12. 后续怎么继续

环境装好后，日常流程就是：

```text
打开工程 → 修改代码 → Build → 接板并选择正确串口后 Flash → Monitor 看日志
```

开发板到手后再核对具体 S3 板型、Flash/PSRAM 配置、USB 接口和 COM 口。本教程不把电脑端编译通过写成硬件烧录成功，也不代表桌宠功能已经完成。

如果准备把这份教程放到 GitHub、飞书或 Notion，见：[发布与云笔记选择](发布与云笔记选择.md)。

## 官方参考

- [乐鑫 VS Code ESP-IDF 扩展安装说明](https://docs.espressif.com/projects/vscode-esp-idf-extension/en/latest/installation.html)
- [EIM 自定义安装说明](https://docs.espressif.com/projects/idf-im-ui/en/latest/expert_installation.html)
- [EIM 路径与配置说明](https://docs.espressif.com/projects/idf-im-ui/en/latest/gui_configuration.html)
- [小智官方工程及开发环境要求](https://github.com/78/xiaozhi-esp32#development-environment)
- [IDE 功能依赖声明（ESP-IDF v6.1）](https://github.com/espressif/esp-idf/blob/v6.1/tools/requirements/requirements.ide.txt)
- [电脑端 MCP 功能依赖声明（ESP-IDF v6.1）](https://github.com/espressif/esp-idf/blob/v6.1/tools/requirements/requirements.mcp.txt)
- [S3 内置 USB JTAG 说明](https://docs.espressif.com/projects/esp-idf/en/stable/esp32s3/api-guides/jtag-debugging/configure-builtin-jtag.html)

截图来自本次实际操作，保留原始界面；部分截图为选项调整前的状态，正文已明确标注。后续版本界面可能变化，工程与版本要求以相应官方资料为准。
