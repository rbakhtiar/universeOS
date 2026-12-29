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

bool initialize() {
    /*
     * idt has static storage duration and is zero-initialized by the ELF
     * loader. Avoid clearing the 4 KiB table here: compiler vectorization can
     * emit aligned SIMD stores before the IDT is active.
     */
    uint16_t code_selector = 0;
    asm volatile("mov %%cs, %0" : "=r"(code_selector));

    universe::serial::print("[UniverseOS] IDT code selector=");
    universe::serial::print_hex(code_selector);
    universe::serial::print(" stub table=");
    universe::serial::print_hex(reinterpret_cast<uintptr_t>(isr_stub_table));
    universe::serial::print("\n");

    for (uint8_t vector = 0; vector < 32; ++vector) {
        const uintptr_t handler =
            reinterpret_cast<uintptr_t>(isr_stub_table[vector]);

        if (handler == 0) {
            universe::serial::print("[UniverseOS] missing exception stub vector=");
            universe::serial::print_dec(vector);
            universe::serial::print(" slot=");
            universe::serial::print_hex(
                reinterpret_cast<uintptr_t>(&isr_stub_table[vector]));
            universe::serial::print("\n");
            return false;
        }

        set_gate(vector, handler, code_selector);
    }

    load_idt();
    return true;
}

}

struct ExceptionFrame {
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

extern "C" [[noreturn]] void universe_exception_dispatch(ExceptionFrame* frame) {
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
