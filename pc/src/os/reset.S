/* Reset firmware for the emulated i440FX board. Entire ROM is 64 KiB.
 * Execute via the reset alias, establish known segment descriptors, then
 * copy the linked kernel into RAM and transfer control. No BIOS calls. */
.code16
.global _start
_start:
 cli
 cld
 mov $0xf000,%ax
 mov %ax,%ds
 in $0x92,%al
 or $2,%al
 out %al,$0x92
 lgdt (gdtr-_start)
 mov %cr0,%eax
 or $1,%al
 mov %eax,%cr0
 ljmpl $8,$(0xf0000+protected-_start)
.balign 8
gdt:
 .quad 0,0x00cf9a000000ffff,0x00cf92000000ffff
gdtr:
 .word 23
 .long 0xf0000+gdt-_start
.code32
protected:
 mov $16,%ax
 mov %ax,%ds
 mov %ax,%es
 mov %ax,%ss
 mov %ax,%fs
 mov %ax,%gs
 mov $0xfff0,%esp
 mov $0xf0100,%esi
 mov $0x10000,%edi
 mov $(last-payload),%ecx
 rep movsb
 mov $0x10000,%eax
 call *%eax
halt:
 cli
 hlt
 jmp halt
.org 0x100
payload:
 .incbin "kernel.bin"
last:
.org 0xffe0
 .ascii "YEN PC 0.5"
.org 0xfff0
.code16
 ljmp $0xf000,$0
.org 0x10000
