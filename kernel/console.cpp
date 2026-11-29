#include <stdint.h>

namespace UniverseConsole {

static constexpr uint16_t SERIAL_PORT = 0x3F8;
static bool initialized = false;

static inline void outb(uint16_t port, uint8_t value) {
    __asm__ volatile("outb %0, %1" : : "a"(value), "Nd"(port));
}

static inline uint8_t inb(uint16_t port) {
    uint8_t value;
    __asm__ volatile("inb %1, %0" : "=a"(value) : "Nd"(port));
    return value;
}

void initialize() {
    outb(SERIAL_PORT + 1, 0x00);
    outb(SERIAL_PORT + 3, 0x80);
    outb(SERIAL_PORT + 0, 0x03);
    outb(SERIAL_PORT + 1, 0x00);
    outb(SERIAL_PORT + 3, 0x03);
    outb(SERIAL_PORT + 2, 0xC7);
    outb(SERIAL_PORT + 4, 0x0B);

    initialized = true;
    write("universeOS serial console initialized\n");
}

bool is_transmit_ready() {
    return (inb(SERIAL_PORT + 5) & 0x20) != 0;
}

void put_char(char character) {
    if (!initialized)
        return;

    for (uint32_t timeout = 0;
         timeout < 1000000 && !is_transmit_ready();
         ++timeout) {
    }

    if (is_transmit_ready())
        outb(SERIAL_PORT, static_cast<uint8_t>(character));
}

void write(const char *text) {
    if (!text)
        return;

    while (*text) {
        if (*text == '\n')
            put_char('\r');

        put_char(*text++);
    }
}

void write_hex(uint64_t value) {
    static const char digits[] = "0123456789ABCDEF";

    write("0x");

    for (int shift = 60; shift >= 0; shift -= 4)
        put_char(digits[(value >> shift) & 0xF]);
}

void write_line(const char *text) {
    write(text);
    write("\n");
}

}

extern "C" void universe_console_write(const char *text) {
    UniverseConsole::write(text);
}

extern "C" void universe_console_hex(uint64_t value) {
    UniverseConsole::write_hex(value);
}
