#include "idt.hpp"

namespace {
struct __attribute__((packed)) IDTEntry {
    uint16_t offset_low;
    uint16_t selector;
    uint8_t ist;
    uint8_t attributes;
    uint16_t offset_middle;
    uint32_t offset_high;
    uint32_t reserved;
};
struct __attribute__((packed)) IDTR {
    uint16_t limit;
    uint64_t base;
};
alignas(16) IDTEntry entries[256]{};
extern "C" void* isr_stub_table[];
extern "C" void* irq_stub_table[];
extern "C" void apic_spurious_stub();

static void set_gate(uint8_t vector, uintptr_t handler, uint16_t code_selector) {
    IDTEntry& gate = entries[vector];
    gate.offset_low = static_cast<uint16_t>(handler);
    gate.selector = code_selector;
    gate.ist = 0;
    gate.attributes = 0x8E;
    gate.offset_middle = static_cast<uint16_t>(handler >> 16);
    gate.offset_high = static_cast<uint32_t>(handler >> 32);
    gate.reserved = 0;
}
}
namespace IDT {
bool initialize() {
    uint16_t code_selector = 0;
    asm volatile("mov %%cs, %0" : "=r"(code_selector));
    if (code_selector == 0)
        return false;

    for (uint32_t vector = 0; vector < 32; ++vector)
        set_gate(static_cast<uint8_t>(vector),
                 reinterpret_cast<uintptr_t>(isr_stub_table[vector]), code_selector);

    // Remapped legacy PIC IRQs occupy vectors 32 through 47.
    for (uint32_t irq = 0; irq < 16; ++irq)
        set_gate(static_cast<uint8_t>(32 + irq),
                 reinterpret_cast<uintptr_t>(irq_stub_table[irq]), code_selector);

    // APIC spurious interrupts use vector 0xFF and do not require an EOI.\n    set_gate(0xFF, reinterpret_cast<uintptr_t>(apic_spurious_stub), code_selector);\n\n    const IDTR descriptor = {
        static_cast<uint16_t>(sizeof(entries) - 1),
        reinterpret_cast<uint64_t>(entries)
    };
    asm volatile("lidt %0" : : "m"(descriptor) : "memory");
    return true;
}
}
