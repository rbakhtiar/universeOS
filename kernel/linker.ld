
OUTPUT_FORMAT(elf64-x86-64)
OUTPUT_ARCH(i386:x86-64)
ENTRY(_start)

KERNEL_BASE = 0xffffffff80000000;
KERNEL_PHYSICAL = 0x200000;

PHDRS
{
    text PT_LOAD FLAGS(5);
    rodata PT_LOAD FLAGS(4);
    data PT_LOAD FLAGS(6);
}

SECTIONS
{
    . = KERNEL_BASE;

    .text : AT(KERNEL_PHYSICAL)
    {
        KEEP(*(.text._start))
        *(.text .text.*)
    } :text

    .rodata : AT(LOADADDR(.text) + SIZEOF(.text))
    {
        KEEP(*(.limine_requests_start))
        KEEP(*(.limine_requests))
        KEEP(*(.limine_requests_end))
        *(.rodata .rodata.*)
    } :rodata

    .data : AT(LOADADDR(.rodata) + SIZEOF(.rodata))
    {
        *(.data .data.*)
    } :data

    .bss : AT(LOADADDR(.data) + SIZEOF(.data))
    {
        *(COMMON)
        *(.bss .bss.*)
    } :data

    /DISCARD/ :
    {
        *(.comment)
        *(.eh_frame)
        *(.note .note.*)
    }
}
