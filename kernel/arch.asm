BITS 64

SECTION .text
GLOBAL _start
GLOBAL arch_halt
GLOBAL isr_stub_table
GLOBAL irq_stub_table
GLOBAL apic_spurious_stub
EXTERN kernel_main
EXTERN interrupt_exception_handler
EXTERN interrupt_irq_handler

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

; APIC spurious vector: no EOI is required by the architecture.
apic_spurious_stub:
    iretq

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

; IRQ stubs are entered through interrupt gates, so IF is already clear.
; Preserve every general-purpose register used by interrupted kernel code.
%macro IRQ_STUB 1
GLOBAL irq_stub_%1
irq_stub_%1:
    push qword (32 + %1)
    jmp irq_common
%endmacro

%assign i 0
%rep 16
    IRQ_STUB i
    %assign i i+1
%endrep

irq_common:
    cld
    push rax
    push rbx
    push rcx
    push rdx
    push rsi
    push rdi
    push rbp
    push r8
    push r9
    push r10
    push r11
    push r12
    push r13
    push r14
    push r15

    ; rbx is callee-saved, so it can retain the exact restore stack pointer.
    mov rbx, rsp
    mov rdi, [rsp + 120]
    and rsp, -16
    call interrupt_irq_handler
    mov rsp, rbx

    pop r15
    pop r14
    pop r13
    pop r12
    pop r11
    pop r10
    pop r9
    pop r8
    pop rbp
    pop rdi
    pop rsi
    pop rdx
    pop rcx
    pop rbx
    pop rax
    add rsp, 8
    iretq

SECTION .rodata
align 8
isr_stub_table:
%assign i 0
%rep 32
    dq isr_stub_%+i
    %assign i i+1
%endrep

align 8
irq_stub_table:
%assign i 0
%rep 16
    dq irq_stub_%+i
    %assign i i+1
%endrep
