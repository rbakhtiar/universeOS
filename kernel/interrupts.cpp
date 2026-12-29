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
static IrqHandler irq_handlers[16] = {};
static void* irq_contexts[16] = {};
static uint8_t master_pic_mask = 0xFF;
static uint8_t slave_pic_mask = 0xFF;

#ifdef UNIVERSE_INTERRUPT_TEST
static uint8_t test_port_values[65536] = {};
static bool test_interrupts_enabled = false;
#endif

static inline void outb(uint16_t port, uint8_t value) {
#ifdef UNIVERSE_INTERRUPT_TEST
    test_port_values[port] = value;
#else
    asm volatile("outb %0, %1" : : "a"(value), "Nd"(port));
#endif
}

static inline void io_wait() {
    outb(0x80, 0);
}

static uint64_t save_and_disable_interrupts() {
#ifdef UNIVERSE_INTERRUPT_TEST
    const uint64_t flags = test_interrupts_enabled ? (1ULL << 9) : 0;
    test_interrupts_enabled = false;
    return flags;
#else
    uint64_t flags;
    asm volatile("pushfq; popq %0; cli" : "=r"(flags) : : "memory");
    return flags;
#endif
}

static void restore_interrupts(uint64_t flags) {
    if (flags & (1ULL << 9)) {
#ifdef UNIVERSE_INTERRUPT_TEST
        test_interrupts_enabled = true;
#else
        asm volatile("sti" : : : "memory");
#endif
    }
}

static void write_pic_masks() {
    outb(0x21, master_pic_mask);
    outb(0xA1, slave_pic_mask);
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
#ifdef UNIVERSE_INTERRUPT_TEST
    /* Host tests validate gate setup without executing privileged lidt. */
#else
    IDTPointer pointer;
    pointer.limit = static_cast<uint16_t>(sizeof(idt) - 1);
    pointer.base = reinterpret_cast<uintptr_t>(&idt);
    asm volatile("lidt %0" : : "m"(pointer) : "memory");
#endif
}

static void remap_pic() {
    outb(0x20, 0x11); io_wait();
    outb(0xA0, 0x11); io_wait();
    outb(0x21, 0x20); io_wait();
    outb(0xA1, 0x28); io_wait();
    outb(0x21, 0x04); io_wait();
    outb(0xA1, 0x02); io_wait();
    outb(0x21, 0x01); io_wait();
    outb(0xA1, 0x01); io_wait();

    /* Never enable a device IRQ until a driver registers its handler. */
    master_pic_mask = 0xFF;
    slave_pic_mask = 0xFF;
    write_pic_masks();
}

static void mask_irq_locked(uint8_t irq) {
    if (irq < 8) {
        master_pic_mask |= static_cast<uint8_t>(1U << irq);
    } else {
        slave_pic_mask |= static_cast<uint8_t>(1U << (irq - 8));
        if (slave_pic_mask == 0xFF)
            master_pic_mask |= static_cast<uint8_t>(1U << 2);
    }
    write_pic_masks();
}

bool initialize() {
    const uint64_t saved_flags = save_and_disable_interrupts();

    for (uint8_t irq = 0; irq < 16; ++irq) {
        irq_handlers[irq] = nullptr;
        irq_contexts[irq] = nullptr;
    }

    timer_tick_count = 0;
    idt_ready = false;

#ifdef UNIVERSE_INTERRUPT_TEST
    const uint16_t code_selector = 0x08;
#else
    uint16_t code_selector = 0;
    asm volatile("mov %%cs, %0" : "=r"(code_selector));
#endif

    for (uint8_t vector = 0; vector < 32; ++vector) {
        const uintptr_t handler =
            reinterpret_cast<uintptr_t>(isr_stub_table[vector]);
        if (handler == 0) {
            restore_interrupts(saved_flags);
            return false;
        }
        set_gate(vector, handler, code_selector);
    }

    for (uint8_t irq = 0; irq < 16; ++irq) {
        const uintptr_t handler =
            reinterpret_cast<uintptr_t>(irq_stub_table[irq]);
        if (handler == 0) {
            restore_interrupts(saved_flags);
            return false;
        }
        set_gate(static_cast<uint8_t>(32 + irq), handler, code_selector);
    }

    remap_pic();
    load_idt();
    idt_ready = true;
    restore_interrupts(saved_flags);
    return true;
}

bool register_irq_handler(uint8_t irq, IrqHandler handler, void* context) {
    if (!idt_ready || irq >= 16 || irq == 2 || !handler)
        return false;

    const uint64_t flags = save_and_disable_interrupts();
    if (irq_handlers[irq] != nullptr) {
        restore_interrupts(flags);
        return false;
    }

    irq_contexts[irq] = context;
    irq_handlers[irq] = handler;
    restore_interrupts(flags);
    return true;
}

bool unregister_irq_handler(uint8_t irq) {
    if (!idt_ready || irq >= 16 || irq == 2)
        return false;

    const uint64_t flags = save_and_disable_interrupts();
    if (irq_handlers[irq] == nullptr) {
        restore_interrupts(flags);
        return false;
    }

    mask_irq_locked(irq);
    irq_handlers[irq] = nullptr;
    irq_contexts[irq] = nullptr;
    restore_interrupts(flags);
    return true;
}

bool enable_irq(uint8_t irq) {
    if (!idt_ready || irq >= 16 || irq == 2)
        return false;

    const uint64_t flags = save_and_disable_interrupts();
    if (irq_handlers[irq] == nullptr) {
        restore_interrupts(flags);
        return false;
    }

    if (irq < 8) {
        master_pic_mask &= static_cast<uint8_t>(~(1U << irq));
    } else {
        slave_pic_mask &= static_cast<uint8_t>(~(1U << (irq - 8)));
        master_pic_mask &= static_cast<uint8_t>(~(1U << 2));
    }

    write_pic_masks();
    restore_interrupts(flags);
    return true;
}

bool disable_irq(uint8_t irq) {
    if (!idt_ready || irq >= 16 || irq == 2)
        return false;

    const uint64_t flags = save_and_disable_interrupts();
    mask_irq_locked(irq);
    restore_interrupts(flags);
    return true;
}

bool enable_timer() {
    if (!idt_ready || irq_handlers[0] == nullptr)
        return false;

    constexpr uint32_t PIT_INPUT_HZ = 1193182;
    constexpr uint32_t TIMER_HZ = 100;
    const uint16_t divisor =
        static_cast<uint16_t>(PIT_INPUT_HZ / TIMER_HZ);

    outb(0x43, 0x36);
    outb(0x40, static_cast<uint8_t>(divisor & 0xFF));
    outb(0x40, static_cast<uint8_t>((divisor >> 8) & 0xFF));

    timer_tick_count = 0;
    if (!enable_irq(0))
        return false;

#ifdef UNIVERSE_INTERRUPT_TEST
    test_interrupts_enabled = true;
#else
    asm volatile("sti" ::: "memory");
#endif
    return true;
}

uint64_t timer_ticks() {
    return timer_tick_count;
}

void on_timer_irq() {
    timer_tick_count = timer_tick_count + 1ULL;
}

void dispatch_hardware_irq(uint8_t irq) {
    if (irq >= 16)
        return;

    if (irq == 0)
        on_timer_irq();

    const IrqHandler handler = irq_handlers[irq];
    if (handler)
        handler(irq_contexts[irq]);

    if (irq >= 8)
        outb(0xA0, 0x20);
    outb(0x20, 0x20);
}

#ifdef UNIVERSE_INTERRUPT_TEST
uint8_t test_port_value(uint16_t port) {
    return test_port_values[port];
}

bool test_cpu_interrupts_enabled() {
    return test_interrupts_enabled;
}
#endif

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

#ifdef UNIVERSE_INTERRUPT_TEST
    for (;;)
        ;
#else
    asm volatile("cli" ::: "memory");
    for (;;)
        asm volatile("hlt" ::: "memory");
#endif
}

extern "C" void universe_irq_dispatch(InterruptFrame* frame) {
    if (!frame || frame->vector < 32 || frame->vector > 47)
        return;

    universe::interrupts::dispatch_hardware_irq(
        static_cast<uint8_t>(frame->vector - 32));
}

extern "C" uint64_t universe_interrupt_timer_ticks(void) {
    return universe::interrupts::timer_ticks();
}
