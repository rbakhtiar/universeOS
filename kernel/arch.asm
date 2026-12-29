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


; ---------------------------------------------------------------------------
; x86-64 CPU exception entry points (vectors 0-31).
; IRQs are intentionally not enabled by this stage.
; ---------------------------------------------------------------------------

SECTION .text

EXTERN universe_exception_dispatch

%macro ISR_NO_ERROR 1
GLOBAL isr%1
isr%1:
    push qword 0
    push qword %1
    jmp isr_common
%endmacro

%macro ISR_ERROR 1
GLOBAL isr%1
isr%1:
    ; The CPU has already pushed the exception error code.
    push qword %1
    jmp isr_common
%endmacro

ISR_NO_ERROR 0
ISR_NO_ERROR 1
ISR_NO_ERROR 2
ISR_NO_ERROR 3
ISR_NO_ERROR 4
ISR_NO_ERROR 5
ISR_NO_ERROR 6
ISR_NO_ERROR 7
ISR_ERROR     8
ISR_NO_ERROR 9
ISR_ERROR    10
ISR_ERROR    11
ISR_ERROR    12
ISR_ERROR    13
ISR_ERROR    14
ISR_NO_ERROR 15
ISR_NO_ERROR 16
ISR_ERROR    17
ISR_NO_ERROR 18
ISR_NO_ERROR 19
ISR_NO_ERROR 20
ISR_ERROR    21
ISR_NO_ERROR 22
ISR_NO_ERROR 23
ISR_NO_ERROR 24
ISR_NO_ERROR 25
ISR_NO_ERROR 26
ISR_NO_ERROR 27
ISR_NO_ERROR 28
ISR_ERROR    29
ISR_ERROR    30
ISR_NO_ERROR 31

isr_common:
    cld

    ; Preserve every general-purpose register before entering C++.
    push rax
    push rbx
    push rcx
    push rdx
    push rbp
    push rsi
    push rdi
    push r8
    push r9
    push r10
    push r11
    push r12
    push r13
    push r14
    push r15

    ; RDI points to the saved register/exception frame.
    ; Align RSP for the SysV x86-64 ABI and retain the original stack.
    mov rdi, rsp
    and rsp, -16
    sub rsp, 16
    mov [rsp + 8], rdi
    call universe_exception_dispatch

    ; The C dispatcher is noreturn; retain a safe fallback if it returns.
    mov rsp, [rsp + 8]

    pop r15
    pop r14
    pop r13
    pop r12
    pop r11
    pop r10
    pop r9
    pop r8
    pop rdi
    pop rsi
    pop rbp
    pop rdx
    pop rcx
    pop rbx
    pop rax

    add rsp, 16                 ; discard vector and error code
    iretq

SECTION .rodata
ALIGN 8
GLOBAL isr_stub_table
isr_stub_table:
    dq isr0
    dq isr1
    dq isr2
    dq isr3
    dq isr4
    dq isr5
    dq isr6
    dq isr7
    dq isr8
    dq isr9
    dq isr10
    dq isr11
    dq isr12
    dq isr13
    dq isr14
    dq isr15
    dq isr16
    dq isr17
    dq isr18
    dq isr19
    dq isr20
    dq isr21
    dq isr22
    dq isr23
    dq isr24
    dq isr25
    dq isr26
    dq isr27
    dq isr28
    dq isr29
    dq isr30
    dq isr31


SECTION .text

; ---------------------------------------------------------------------------
; Legacy PIC hardware IRQ entry points (vectors 32-47).
; Each entry pushes a synthetic error code and its vector number.
; ---------------------------------------------------------------------------

EXTERN universe_irq_dispatch

%macro IRQ_STUB 1
GLOBAL irq%1
irq%1:
    push qword 0
    push qword (32 + %1)
    jmp irq_common
%endmacro

IRQ_STUB 0
IRQ_STUB 1
IRQ_STUB 2
IRQ_STUB 3
IRQ_STUB 4
IRQ_STUB 5
IRQ_STUB 6
IRQ_STUB 7
IRQ_STUB 8
IRQ_STUB 9
IRQ_STUB 10
IRQ_STUB 11
IRQ_STUB 12
IRQ_STUB 13
IRQ_STUB 14
IRQ_STUB 15

irq_common:
    cld

    push rax
    push rbx
    push rcx
    push rdx
    push rbp
    push rsi
    push rdi
    push r8
    push r9
    push r10
    push r11
    push r12
    push r13
    push r14
    push r15

    mov rdi, rsp
    and rsp, -16
    sub rsp, 16
    mov [rsp + 8], rdi
    call universe_irq_dispatch
    mov rsp, [rsp + 8]

    pop r15
    pop r14
    pop r13
    pop r12
    pop r11
    pop r10
    pop r9
    pop r8
    pop rdi
    pop rsi
    pop rbp
    pop rdx
    pop rcx
    pop rbx
    pop rax

    add rsp, 16
    iretq

SECTION .rodata
ALIGN 8
GLOBAL irq_stub_table
irq_stub_table:
    dq irq0
    dq irq1
    dq irq2
    dq irq3
    dq irq4
    dq irq5
    dq irq6
    dq irq7
    dq irq8
    dq irq9
    dq irq10
    dq irq11
    dq irq12
    dq irq13
    dq irq14
    dq irq15


; ---------------------------------------------------------------------------
; Cooperative context switch. Saves the x86-64 SysV callee-saved registers.
; RDI = address to save old RSP; RSI = new saved RSP.
; ---------------------------------------------------------------------------

SECTION .text
GLOBAL universe_context_switch
universe_context_switch:
    push rbx
    push rbp
    push r12
    push r13
    push r14
    push r15

    mov [rdi], rsp
    mov rsp, rsi

    pop r15
    pop r14
    pop r13
    pop r12
    pop rbp
    pop rbx
    ret
