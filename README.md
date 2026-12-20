# YenOS 0.5

A lightweight experimental operating system for low-budget devices. Small, free, and free of ceremony: it boots straight to a desktop, needs no registration or login, and fits in a 64 KiB ROM.

Author: SidBlack ([@1mamissi](https://github.com/1mamissi))

## Repository layout

| Directory | Contents |
| --- | --- |
| [`pc/`](pc/) | PC build: a custom x86 kernel, desktop, terminal, YSH scripts, a QEMU launcher, and an optional local Chromium bridge |
| [`android/`](android/) | Android build: the same kernel, a custom fixed-image x86 interpreter, an Android host, and an HTML demo |

Both builds share the same kernel source under `src/os/`. For build instructions, capability boundaries, and tests, see the `README.md` inside each directory.

## Status

- The PC build targets QEMU i386; its core features run without a network connection.
- The Android build is experimental source. It requires your own toolchain to build; this repository contains no prebuilt APK, ROM, or signing keys.
- This is an experimental project: it has no native Android app compatibility, no general process isolation, and no real-device drivers. It is not intended as a daily-driver system.
- Tabs manage tasks; closing a tab also discards its unsaved contents, so save first.

## License

Source code is released under the WTFPL v2 (Do What The Fuck You Want To Public License), see [`LICENSE`](LICENSE). Compilers, QEMU, Chromium, Android system components, and user-provided models come from their respective projects and are not included in this source tree.

No signing keys are included.
