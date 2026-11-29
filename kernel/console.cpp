
#include <stdint.h>
#include <stddef.h>

namespace UniverseConsole {

static constexpr uint16_t COM1 = 0x3F8;

static inline void outb(uint16_t port, uint8_t value) {
    asm volatile("outb %0, %1" : : "a"(value), "Nd"(port));
}

static inline uint8_t inb(uint16_t port) {
    uint8_t value;
    asm volatile("inb %1, %0" : "=a"(value) : "Nd"(port));
    return value;
}

static bool initialized = false;

void initialize() {
    outb(COM1 + 1, 0x00);
    outb(COM1 + 3, 0x80);
    outb(COM1 + 0, 0x03);
    outb(COM1 + 1, 0x00);
    outb(COM1 + 3, 0x03);
    outb(COM1 + 2, 0xC7);
    outb(COM1 + 4, 0x0B);

    initialized = true;
}

static void put_char(char c) {
    if (!initialized) initialize();

    for (uint32_t timeout = 0; timeout < 1000000; ++timeout) {
        if (inb(COM1 + 5) & 0x20) break;
    }

    outb(COM1, static_cast<uint8_t>(c));
}

void write(const char* text) {
    if (!text) return;

    while (*text) {
        if (*text == '\n') put_char('\r');
        put_char(*text++);
    }
}

void write_hex(uint64_t value) {
    static const char digits[] = "0123456789ABCDEF";

    write("0x");

    for (int shift = 60; shift >= 0; shift -= 4) {
        put_char(digits[(value >> shift) & 0xF]);
    }
}

}

extern "C" void universe_console_write(const char* text) {
    UniverseConsole::write(text);
}

extern "C" void universe_console_hex(uint64_t value) {
    UniverseConsole::write_hex(value);
}
