BITS 64

SECTION .text

GLOBAL _start
GLOBAL arch_halt
EXTERN kernel_main

_start:
    cli
    cld

    ; Align the stack for the x86-64 calling convention.
    and rsp, -16

    call kernel_main

.hang:
    hlt
    jmp .hang

arch_halt:
    hlt
    ret
