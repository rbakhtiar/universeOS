#include <stdint.h>

extern "C" void arch_halt();

static constexpr uint16_t COM1 = 0x3F8;

static inline void outb(uint16_t port, uint8_t value) {
    asm volatile("outb %0, %1" : : "a"(value), "Nd"(port));
}

static void serial_init() {
    outb(COM1 + 1, 0x00);
    outb(COM1 + 3, 0x80);
    outb(COM1 + 0, 0x03);
    outb(COM1 + 1, 0x00);
    outb(COM1 + 3, 0x03);
    outb(COM1 + 2, 0xC7);
    outb(COM1 + 4, 0x0B);
}

static void print(const char* text) {
    while (*text) {
        outb(COM1, static_cast<uint8_t>(*text++));
    }
}

extern "C" [[noreturn]] void kernel_main() {
    serial_init();

    print("\n");
    print("================================\n");
    print("          universeOS\n");
    print("================================\n");
    print("Kernel: Genesis 0.1\n");
    print("Architecture: x86_64\n");
    print("Kernel status: RUNNING\n");
    print("Welcome to universeOS.\n");

    while (true) {
        arch_halt();
    }
}
