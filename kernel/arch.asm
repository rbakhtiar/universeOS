BITS 64

SECTION .text
GLOBAL _start
GLOBAL arch_halt
GLOBAL isr_stub_table
EXTERN kernel_main
EXTERN interrupt_exception_handler

_start:
    cli
    cld
    and rsp, -16
    call kernel_main
.hang:
    cli
    hlt
    jmp .hang

arch_halt:
    cli
    hlt
    ret

%macro ISR_NOERR 1
GLOBAL isr_stub_%1
isr_stub_%1:
    push qword 0
    push qword %1
    jmp isr_common
%endmacro

%macro ISR_ERR 1
GLOBAL isr_stub_%1
isr_stub_%1:
    push qword %1
    jmp isr_common
%endmacro

%assign i 0
%rep 32
    %if i = 8 || i = 10 || i = 11 || i = 12 || i = 13 || i = 14 || i = 17 || i = 21 || i = 29 || i = 30
        ISR_ERR i
    %else
        ISR_NOERR i
    %endif
    %assign i i+1
%endrep

isr_common:
    cli
    cld
    mov rdi, [rsp]
    mov rsi, [rsp + 8]
    and rsp, -16
    call interrupt_exception_handler
.halt:
    hlt
    jmp .halt

SECTION .rodata
align 8
isr_stub_table:
    dq isr_stub_0
    dq isr_stub_1
    dq isr_stub_2
    dq isr_stub_3
    dq isr_stub_4
    dq isr_stub_5
    dq isr_stub_6
    dq isr_stub_7
    dq isr_stub_8
    dq isr_stub_9
    dq isr_stub_10
    dq isr_stub_11
    dq isr_stub_12
    dq isr_stub_13
    dq isr_stub_14
    dq isr_stub_15
    dq isr_stub_16
    dq isr_stub_17
    dq isr_stub_18
    dq isr_stub_19
    dq isr_stub_20
    dq isr_stub_21
    dq isr_stub_22
    dq isr_stub_23
    dq isr_stub_24
    dq isr_stub_25
    dq isr_stub_26
    dq isr_stub_27
    dq isr_stub_28
    dq isr_stub_29
    dq isr_stub_30
    dq isr_stub_31
