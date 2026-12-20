# YenOS 0.5

一个为低预算设备设计的轻量实验系统。电脑端优先。桌面按标签管理任务，右上角直达终端。每个标签都有关闭按钮，未保存的内容随标签一起清除。

本项目源代码采用 [WTFPL v2](LICENSE)。编译器、QEMU、Chromium、Android 系统组件以及用户自行提供的模型由各自项目提供，不包含在源码中。项目没有随附任何签名密钥。

## 能力边界

- 系统使用自写的 x86 复位入口和 32 位单地址空间内核。只支持指定虚拟主板。没有原生 Android 应用兼容层、通用进程隔离或 K90 真机驱动。不可刷机。
- 内核能独立运行笔记、计算器、秒表、文件页、终端、YSH 脚本和小型命令分类器。点击右上角终端，输入 `AI CHECK RAM`，本地模型会建议 `MEM`，由你决定是否执行。输入 `TABS` 查看每个标签的两字母缩写和已分配的状态字节。它不统计整个进程的内存。
- 2 GB 电脑与 6 GB 手机是目标设备。未在这些设备上完成性能测试。ROM 为 64 KiB，标签池为 1824 字节。外部浏览器、手机系统和大模型需要额外内存。

## 电脑端

在 Linux 或 WSL 源码根目录执行。需 Python 3.9 以上、Make、GNU binutils、支持 i386 目标的 GCC 和宿主 C 编译环境。测试使用 GCC 14.2、Python 3.12。第一步同时构建 ROM、空白数据盘和独立的电脑命令行工具。

```sh
make
make test
./build/yen src/examples/Budget.ysh
./build/yen ai "open browser"
```

前一个示例输出 384 和 MEM，后一个输出 WEB。单独构建命令行程序只需 `make -C src ../build/yen`。在 Windows 的 Visual Studio 开发者命令提示符中也可尝试单独编译命令行工具，以下 Windows 命令未实测。

```bat
if not exist build mkdir build
py -3 src\os\train.py
cl /std:c11 /O2 /Ibuild src\pc\yen.c /Fe:build\yen.exe
build\yen.exe src\examples\Budget.ysh
```

### 启动系统

需安装 QEMU x86。Linux 构建后运行 `sh Run.sh`。Windows 将构建出的 build 目录和 Run.cmd 放在同一目录，再运行 Run.cmd。启动参数为 16 MiB 客体内存、486 CPU 和标准 VGA。F1 到 F7 依次打开笔记、文件、计算器、终端、秒表、设置和浏览器。F9 关闭，F10 保存，F12 切换快捷设置。数据存放在 build/YenData.img。关闭虚拟机再备份。可用下面的命令验证无磁盘启动。

```sh
qemu-system-i386 -machine pc,accel=tcg -cpu 486 -m 16M -nodefaults -device VGA,romfile= -nic none -bios build/YenOS.rom
```

### 可选的本地大模型客户端

在电脑的命令行中运行。需自行启动本机的模型服务并加载模型。服务需支持 /v1/chat/completions 的 SSE 流式输出。将 MODEL 改为服务里的模型名。默认只向 127.0.0.1 的 8080 端口发送本次手动输入的内容，不跟随重定向。服务本身的数据处理由其配置决定。只连接可信的本地服务。

```sh
python3 src/pc/chat.py MODEL --port 8080 --limit 128
```

该工具不启动或关闭模型服务。它与虚拟机中的 AI 分类器独立。测试只用模拟 HTTP 服务验证流式协议，未运行通用语言模型。

### 可选的 Chromium 实验

默认浏览器展示内置离线帮助。Linux 主机已安装 Chromium 和支持 ivshmem-plain 的 QEMU 时可运行以下命令。第一条使用本地测试页，第二条允许使用电脑网络访问 HTTPS 地址。按 F7 打开浏览器。可用 --browser 指定程序路径。

```sh
python3 src/bridge/run.py
python3 src/bridge/run.py --online
```

Chromium 在电脑上用独立临时配置运行。内核通过共享画面和输入事件与其通信。切换标签暂停采集，点 × 结束专用浏览器。只有一个视口，地址显示会缩短，不支持电脑端下载。不建议登录重要账户。虚拟机未内置 Chromium 或联网协议栈。

### 电脑测试

```sh
make test
python3 src/tests/board.py
CHROMIUM=/usr/bin/chromium python3 src/tests/board.py
```

测试覆盖桌面命令行、5 万次加法、循环和错误限制、模型命令建议、模拟本地服务、QEMU 无盘启动、键盘写盘与可选浏览器。测试在隔离开发环境使用 QEMU 10.0.13 和 Chromium 131 无头实例。浏览器测试仅加载本地页面，测试环境关闭了该实例的沙箱，交付的启动器保持默认沙箱。

## 脚本和自带模型

输入以下 YSH 示例，结果为 384 和 MEM。系统内单个文本文件最多 440 个 ASCII 字符，每行最多 81 个字符，结果缓存 81 个字符。脚本指令使用大写，支持 SET、ADD、MUL、SHOW、ECHO、SYS、TIME、AI、REPEAT 和 END。客体另支持 MEM、UP。循环最多嵌套 4 层。客体每次 512 步，每行消耗 1 步，AI 另计 32 步。电脑独立工具支持 1 MiB 文本和 100 万步。该语言未实现 Python 或 Bash 兼容。

```text
SET 0
REPEAT 6
ADD 64
END
SHOW
AI CHECK RAM
```

src/os/intents.txt 含本项目编写的英文短语。src/os/train.py 用字符三元组训练 9 个类别的量化中心向量，构建时生成 build/model.h。推理只输出建议，可能判断错误，不能回答通用问题。修改样例后重建并复测。候选命令是 MEM、LS、SYS、SAVE、EDIT、RUN、WEB、CALC、CLOCK。
