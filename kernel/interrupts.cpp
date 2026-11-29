#include <stdint.h>

namespace UniverseInterrupts {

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

static IDTEntry idt[256];

static void set_gate(
    uint8_t vector,
    void (*handler)(),
    uint8_t attributes = 0x8E
) {
    uint64_t address = reinterpret_cast<uint64_t>(handler);

    idt[vector].offset_low = address & 0xFFFF;
    idt[vector].selector = 0x08;
    idt[vector].ist = 0;
    idt[vector].attributes = attributes;
    idt[vector].offset_middle = (address >> 16) & 0xFFFF;
    idt[vector].offset_high = (address >> 32) & 0xFFFFFFFF;
    idt[vector].reserved = 0;
}

static void load_idt() {
    IDTPointer pointer;
    pointer.limit = sizeof(idt) - 1;
    pointer.base = reinterpret_cast<uint64_t>(&idt);

    __asm__ volatile("lidt %0" : : "m"(pointer));
}

void initialize() {
    for (uint16_t i = 0; i < 256; ++i) {
        idt[i] = {};
    }

    /*
       Install real exception handlers here before enabling interrupts.
       The IDT remains inactive until valid handlers are installed.
    */
}

bool install_handler(uint8_t vector, void (*handler)()) {
    if (!handler)
        return false;

    set_gate(vector, handler);
    return true;
}

void activate() {
    load_idt();
}

}
