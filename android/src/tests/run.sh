#!/bin/sh
set -eu
cd "$(dirname "$0")/../.."
make -s -C src
python3 src/vm/embed.py
gcc -O2 -Wall -DTESTING -ffreestanding -fno-builtin -fPIC -shared -Ibuild src/vm/machine.c -o build/check.so
gcc -O2 -ffreestanding -fno-builtin -Ibuild src/tests/bitmap.c -o build/bitmap-test
build/bitmap-test
echo "RGB565 stand-in and native interface passed"
mkdir -p build/links
java -m jdk.compiler/com.sun.tools.javac.Main -d build/links src/android/Links.java src/tests/LinksTest.java
java -cp build/links studio.sid.yen.LinksTest
python3 src/tests/guest.py "${1:-5}"
if [ -n "${CHROME:-}" ];then
  sh src/web/build.sh
  python3 src/tests/phone.py
fi
