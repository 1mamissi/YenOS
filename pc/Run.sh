#!/bin/sh
set -eu
cd "$(dirname "$0")"
if [ -z "${QEMU:-}" ]; then
  if command -v qemu-system-i386 >/dev/null; then
    QEMU=qemu-system-i386
  else
    QEMU=qemu-system-x86_64
  fi
fi
exec "$QEMU" -machine pc,accel=tcg -cpu 486 -m 16M -nodefaults -nic none -no-reboot -name "YenOS 0.5" -device VGA,romfile= -bios build/YenOS.rom -drive file=build/YenData.img,format=raw,if=ide,index=0
