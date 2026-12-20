OUT := ../build
CC := gcc
CFLAGS := -m32 -march=i386 -Os -fno-pie -fno-stack-protector -fno-asynchronous-unwind-tables -ffreestanding -fno-strict-aliasing -mno-sse -Wall -Wextra
all: $(OUT)/YenOS.rom $(OUT)/YenData.img
$(OUT):
	mkdir -p $@
$(OUT)/han.h: os/lang.py os/zh.txt os/han.strokes | $(OUT)
	python3 os/lang.py
$(OUT)/kernel.bin: os/kernel.c $(OUT)/han.h $(wildcard os/*.h) os/link.ld | $(OUT)
	$(CC) $(CFLAGS) -I$(OUT) -c os/kernel.c -o $(OUT)/kernel.o
	ld -m elf_i386 -T os/link.ld --oformat binary $(OUT)/kernel.o -o $@
	ld -m elf_i386 -T os/link.ld $(OUT)/kernel.o -o $(OUT)/yen.elf
	test $$(wc -c < $@) -le 65000
	test $$((0x$$(nm $(OUT)/yen.elf | awk '/zero_end/{print $$1}'))) -lt $$((0xc000))
$(OUT)/YenOS.rom: os/reset.S $(OUT)/kernel.bin
	as --32 -I$(OUT) $< -o $(OUT)/reset.o
	objcopy -O binary -j .text $(OUT)/reset.o $@
	test $$(wc -c < $@) -eq 65536
	test -z "$$(nm -u $(OUT)/yen.elf)"
$(OUT)/YenData.img: | $(OUT)
	truncate -s 2097152 $@
	printf 'YEN02FS!' | dd of=$@ bs=512 seek=2048 conv=notrunc status=none

$(OUT)/model.h: os/train.py os/intents.txt | $(OUT)
	python3 os/train.py
$(OUT)/kernel.bin: $(OUT)/model.h
.PHONY: pc
pc: all $(OUT)/yen
$(OUT)/yen: pc/yen.c os/ysh.h os/intent.h $(OUT)/model.h
	$(CC) -std=c11 -O2 -Wall -Wextra -I$(OUT) pc/yen.c -o $@
