#include <stdint.h>
#include <stddef.h>

#include "kernel/interrupts.hpp"
#include "kernel/serial.hpp"

namespace universe::interrupts {

struct __attribute__((packed)) IDTEntry {
    uint16_t offset_low;
    uint16_t selector;
    uint8_t ist;
    uint8_t attributes;
    uint16_t offset_middle;
    uint32_t offset_high;
    uint32_t reserved;
};

struct __attribute__((packed)) IDTPointer {
    uint16_t limit;
    uint64_t base;
};

alignas(16) static IDTEntry idt[256];
static_assert(sizeof(IDTEntry) == 16, "IDT gate must be 16 bytes");
static_assert(sizeof(IDTPointer) == 10, "IDTR must be 10 bytes");

extern "C" void* isr_stub_table[32];
extern "C" void* irq_stub_table[16];

static bool idt_ready = false;
static volatile uint64_t timer_tick_count = 0;

static inline void outb(uint16_t port, uint8_t value) {
    asm volatile("outb %0, %1" : : "a"(value), "Nd"(port));
}

static inline uint8_t inb(uint16_t port) {
    uint8_t value;
    asm volatile("inb %1, %0" : "=a"(value) : "Nd"(port));
    return value;
}

static inline void io_wait() {
    outb(0x80, 0);
}

static void set_gate(uint8_t vector, uintptr_t address, uint16_t code_selector) {
    idt[vector].offset_low = static_cast<uint16_t>(address & 0xFFFF);
    idt[vector].selector = code_selector;
    idt[vector].ist = 0;
    idt[vector].attributes = 0x8E;
    idt[vector].offset_middle = static_cast<uint16_t>((address >> 16) & 0xFFFF);
    idt[vector].offset_high = static_cast<uint32_t>((address >> 32) & 0xFFFFFFFF);
    idt[vector].reserved = 0;
}

static void load_idt() {
    IDTPointer pointer;
    pointer.limit = static_cast<uint16_t>(sizeof(idt) - 1);
    pointer.base = reinterpret_cast<uintptr_t>(&idt);

    asm volatile("lidt %0" : : "m"(pointer) : "memory");
}

static void remap_pic() {
    /* ICW1: begin initialization and expect ICW4. */
    outb(0x20, 0x11); io_wait();
    outb(0xA0, 0x11); io_wait();

    /* Move the legacy PIC vectors away from CPU exceptions. */
    outb(0x21, 0x20); io_wait();
    outb(0xA1, 0x28); io_wait();

    /* Master IRQ2 is the cascade input; slave identity is 2. */
    outb(0x21, 0x04); io_wait();
    outb(0xA1, 0x02); io_wait();

    /* 8086 mode. */
    outb(0x21, 0x01); io_wait();
    outb(0xA1, 0x01); io_wait();

    /* Keep every IRQ masked until a driver explicitly enables one. */
    outb(0x21, 0xFF);
    outb(0xA1, 0xFF);
}

bool initialize() {
    /*
     * idt has static storage duration and is zero-initialized by the ELF
     * loader. Avoid clearing it here: that can emit SIMD stores before
     * the kernel has initialized its floating-point/SIMD state.
     */
    uint16_t code_selector = 0;
    asm volatile("mov %%cs, %0" : "=r"(code_selector));

    for (uint8_t vector = 0; vector < 32; ++vector) {
        const uintptr_t handler =
            reinterpret_cast<uintptr_t>(isr_stub_table[vector]);

        if (handler == 0)
            return false;

        set_gate(vector, handler, code_selector);
    }

    for (uint8_t irq = 0; irq < 16; ++irq) {
        const uintptr_t handler =
            reinterpret_cast<uintptr_t>(irq_stub_table[irq]);

        if (handler == 0)
            return false;

        set_gate(static_cast<uint8_t>(32 + irq), handler, code_selector);
    }

    remap_pic();
    load_idt();
    idt_ready = true;
    return true;
}

bool enable_timer() {
    if (!idt_ready)
        return false;

    /* PIT channel 0, low byte then high byte, square-wave mode. */
    constexpr uint32_t PIT_INPUT_HZ = 1193182;
    constexpr uint32_t TIMER_HZ = 100;
    const uint16_t divisor =
        static_cast<uint16_t>(PIT_INPUT_HZ / TIMER_HZ);

    outb(0x43, 0x36);
    outb(0x40, static_cast<uint8_t>(divisor & 0xFF));
    outb(0x40, static_cast<uint8_t>((divisor >> 8) & 0xFF));

    timer_tick_count = 0;

    /* Unmask only IRQ0 (PIT timer); keep keyboard and other IRQs masked. */
    outb(0xA1, 0xFF);
    outb(0x21, 0xFE);

    asm volatile("sti" ::: "memory");
    return true;
}

uint64_t timer_ticks() {
    return timer_tick_count;
}

void on_timer_irq() {
    ++timer_tick_count;
}

}

struct InterruptFrame {
    uint64_t r15;
    uint64_t r14;
    uint64_t r13;
    uint64_t r12;
    uint64_t r11;
    uint64_t r10;
    uint64_t r9;
    uint64_t r8;
    uint64_t rdi;
    uint64_t rsi;
    uint64_t rbp;
    uint64_t rdx;
    uint64_t rcx;
    uint64_t rbx;
    uint64_t rax;
    uint64_t vector;
    uint64_t error_code;
    uint64_t instruction_pointer;
    uint64_t code_segment;
    uint64_t flags;
};

extern "C" [[noreturn]] void universe_exception_dispatch(InterruptFrame* frame) {
    universe::serial::print("\n[UniverseOS] CPU EXCEPTION vector=");
    universe::serial::print_dec(frame ? frame->vector : 0xFFFFFFFFULL);
    universe::serial::print(" error=");
    universe::serial::print_hex(frame ? frame->error_code : 0);
    universe::serial::print(" rip=");
    universe::serial::print_hex(frame ? frame->instruction_pointer : 0);
    universe::serial::print("\nSystem halted.\n");

    asm volatile("cli" ::: "memory");
    for (;;)
        asm volatile("hlt" ::: "memory");
}

extern "C" void universe_irq_dispatch(InterruptFrame* frame) {
    if (!frame)
        return;

    const uint64_t vector = frame->vector;

    if (vector == 32) {
        /* The timer counter is intentionally single-core at this stage. */
        asm volatile("" ::: "memory");
        universe::interrupts::on_timer_irq();
    }

    /* Acknowledge the slave PIC first for IRQs 8-15, then the master. */
    if (vector >= 40 && vector <= 47)
        asm volatile("outb %0, %1" : : "a"(static_cast<uint8_t>(0x20)), "Nd"(static_cast<uint16_t>(0xA0)));

    if (vector >= 32 && vector <= 47)
        asm volatile("outb %0, %1" : : "a"(static_cast<uint8_t>(0x20)), "Nd"(static_cast<uint16_t>(0x20)));
}
