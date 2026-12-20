# YenOS 0.5

一个为低预算设备设计的轻量实验系统。轻量、自由、少折腾：打开就是桌面，不需要注册或登录，单个 ROM 只有 64 KiB。

作者：SidBlack（[@1mamissi](https://github.com/1mamissi)）

## 仓库结构

| 目录 | 内容 |
| --- | --- |
| [`pc/`](pc/) | 电脑端：自写 x86 内核、桌面、终端、YSH 脚本，以及 QEMU 启动和可选的本机浏览器桥接 |
| [`android/`](android/) | 手机端：同一份内核、自写的固定镜像 x86 解释器、Android 宿主和 HTML 体验版 |

两个目录的 `src/os/` 是同一份内核源码。各端的构建方法、能力边界和测试方式见各自目录下的 `README.md`。

## 状态

- PC 端面向 QEMU i386，不需要联网即可运行核心功能。
- Android 端是实验性源码，包含 Android 宿主与 WebView 浏览器；需要自己配置工具链构建，本仓库不包含预编译 APK、ROM 或签名密钥。
- 这是一个实验项目：不具备原生 Android 应用兼容、通用进程隔离或真机驱动，也不适合作为日常主力系统。
- 桌面按标签管理任务，每个标签都有关闭按钮；未保存的内容会随标签关闭一起清除，请先保存。

## 许可证

本项目源代码采用 WTFPL v2（Do What The Fuck You Want To Public License），见 [`LICENSE`](LICENSE)。编译器、QEMU、Chromium、Android 系统组件以及用户自行提供的模型由各自项目提供，不包含在源码中。

本仓库不包含任何签名密钥。
