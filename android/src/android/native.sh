#!/bin/sh
set -eu
cd "$(dirname "$0")/../.."
make -s -C src
python3 src/vm/embed.py
mkdir -p build/app/lib/arm64-v8a
android_cc(){
 clang --target=aarch64-linux-android29 -fuse-ld=lld -fPIC -O2 -shared -ffreestanding -nostdlib -fno-builtin -fno-stack-protector -Wl,-z,max-page-size=16384,-z,relro,-z,now,--no-undefined,--strip-all "$@"
}
android_cc -Wl,-soname,libjnigraphics.so src/vm/bitmap_link.c -o build/libjnigraphics.so
android_cc -DANDROID -fvisibility=hidden -Ibuild -Wl,-soname,libyen.so src/vm/android.c -Lbuild -ljnigraphics -o build/app/lib/arm64-v8a/libyen.so
