# YenOS 0.5

一个为低预算设备设计的轻量实验系统。电脑端优先。桌面按标签管理任务，右上角直达终端。每个标签都有关闭按钮，未保存的内容随标签一起清除。

本项目源代码采用 [WTFPL v2](LICENSE)。编译器、QEMU、Chromium、Android 系统组件以及用户自行提供的模型由各自项目提供，不包含在源码中。项目没有随附任何签名密钥。

## 能力边界

- 系统使用自写的 x86 复位入口和 32 位单地址空间内核。只支持指定虚拟主板。没有原生 Android 应用兼容层、通用进程隔离或 K90 真机驱动。不可刷机。
- 内核能独立运行笔记、计算器、秒表、文件页、终端、YSH 脚本和小型命令分类器。点击右上角终端，输入 `AI CHECK RAM`，本地模型会建议 `MEM`，由你决定是否执行。输入 `TABS` 查看每个标签的两字母缩写和已分配的状态字节。它不统计整个进程的内存。
- 2 GB 电脑与 6 GB 手机是目标设备。未在这些设备上完成性能测试。ROM 为 64 KiB，标签池为 1824 字节。外部浏览器、手机系统和大模型需要额外内存。

## 手机端

手机端源代码包含同一份内核、自写的固定镜像 x86 解释器、Android 宿主和 HTML 体验版。默认简体中文。APK 使用安卓 WebView 加载网页。HTML 使用当前浏览器。运行器只实现本次编译用到的指令，换编译器后要重新跑测试。

### 构建和验证

使用 Linux、Python 3.9 以上、Make、支持 i386 目标的 GCC、GNU binutils、JDK 21、Clang 19 和 LLD。编译器需支持 AArch64 Android 和 wasm32。先在项目根目录验证核心及 HTML。

```sh
make -C src
sh src/tests/run.sh 150
sh src/web/build.sh
```

可选安装 Python Playwright 后指定 CHROME 环境变量运行测试脚本，增加手机尺寸网页测试。安卓编译需设置下列绝对路径，本次使用 API 35 编译桩、D8 8.3.37 和 apktool 2.9.3。用自己的签名密钥，口令保存在 PASSFILE 第一行。不要把密钥和口令放进公开仓库。

```sh
export ANDROID=/path/to/android-35/android.jar
export R8=/path/to/r8.jar
export APKTOOL=/path/to/apktool.jar
export SIGNER=/path/to/apksigner.jar
export KEY=/private/path/yen.p12
export PASSFILE=/private/path/password.txt
sh src/android/build.sh
```

生成的 YenOS-Lab-0.5.apk 面向 ARM64 Android 10 及以上设备，包名为 studio.sid.yenlab，目标 API 34。不要直接卸载旧版本，先确认重要数据已保存并备份。不同签名无法覆盖安装。独立的 YenOS-Lab-0.5.html 需要支持 WebAssembly 的浏览器。

### 使用

在「文件」中导入 src/examples/Budget.ysh，再点「运行」。Count.ypk 是一个双按钮示例，导入后需点「安装」。终端 ROOT 身份仅在 YenOS 内有效。打开「浏览器」后可以试用离线测试页。下载 APK 经用户确认后由 Android 下载管理器保存到手机，关闭网页不会取消已提交的下载。无法在 YenOS 里安装运行 APK。

手机解释器预留 100 KiB 客体 RAM，安卓位图另占 729 KiB，实际进程还包含代码、缓存、安卓平台和 WebView 占用。测试覆盖模拟位图、指令解释、脚本、触控网页和 APK 签名。尚未验证真机安装或公网下载。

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
