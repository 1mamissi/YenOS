ENTRY(kernel)
SECTIONS {
 . = 0x8000;
 .bss (NOLOAD) : { zero_start = .; *(.bss*) *(COMMON) zero_end = .; }
 . = 0x10000;
 .text : { *(.entry) *(.text*) }
 .rodata : { *(.rodata*) }
 .data : { *(.data*) }

 /DISCARD/ : { *(.comment*) *(.note*) *(.eh_frame*) }
}
