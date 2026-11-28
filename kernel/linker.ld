OUTPUT_FORMAT(elf64-x86-64)
OUTPUT_ARCH(i386:x86-64)
ENTRY(_start)

KERNEL_BASE = 0xffffffff80000000;
KERNEL_PHYSICAL = 0x200000;

SECTIONS
{
    . = KERNEL_BASE;

    .text : AT(KERNEL_PHYSICAL)
    {
        KEEP(*(.text._start))
        *(.text .text.*)
    }

    .rodata : AT(LOADADDR(.text) + SIZEOF(.text))
    {
        *(.rodata .rodata.*)
    }

    .data : AT(LOADADDR(.rodata) + SIZEOF(.rodata))
    {
        *(.data .data.*)
    }

    .bss : AT(LOADADDR(.data) + SIZEOF(.data))
    {
        *(COMMON)
        *(.bss .bss.*)
    }

    /DISCARD/ :
    {
        *(.comment)
        *(.eh_frame)
        *(.note .note.*)
    }
}
