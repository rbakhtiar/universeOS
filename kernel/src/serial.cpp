
#include "kernel/serial.hpp"
#include <stddef.h>

namespace universe::serial {

static uint16_t base_port = 0x3F8;
static bool initialized = false;

static inline void outb(uint16_t port, uint8_t value) {
    asm volatile(
        "outb %0, %1"
        :
        : "a"(value), "Nd"(port)
    );
}

static inline uint8_t inb(uint16_t port) {
    uint8_t value;

    asm volatile(
        "inb %1, %0"
        : "=a"(value)
        : "Nd"(port)
    );

    return value;
}

bool initialize(uint16_t port) {
    base_port = port;

    outb(base_port + 1, 0x00);
    outb(base_port + 3, 0x80);
    outb(base_port + 0, 0x03);
    outb(base_port + 1, 0x00);
    outb(base_port + 3, 0x03);
    outb(base_port + 2, 0xC7);
    outb(base_port + 4, 0x0B);

    initialized = true;
    return true;
}

bool ready() {
    return initialized &&
        (inb(base_port + 5) & 0x20) != 0;
}

void write(char character) {
    if (!initialized)
        return;

    for (uint32_t i = 0; i < 100000; i++) {
        if (ready()) {
            outb(base_port, character);
            return;
        }
    }
}

void print(const char* message) {
    if (!message) return;

    while (*message)
        write(*message++);
}

void print_hex(uint64_t value) {
    static const char digits[] = "0123456789ABCDEF";

    print("0x");

    for (int i = 60; i >= 0; i -= 4)
        write(digits[(value >> i) & 0xF]);
}

void print_dec(uint64_t value) {
    char buffer[21];
    size_t position = 0;

    do {
        buffer[position++] =
            '0' + static_cast<char>(value % 10);

        value /= 10;
    } while (value && position < sizeof(buffer));

    while (position)
        write(buffer[--position]);
}

}
