
#pragma once

#include <stdint.h>

namespace UniverseInput {

struct State {
    int mouse_x = 0;
    int mouse_y = 0;

    bool left = false;
    bool right = false;
    bool middle = false;

    bool keyboard_available = false;
    bool mouse_available = false;

    bool mouse_moved = false;
    char key = 0;
};

static inline uint8_t inb(uint16_t port) {
    uint8_t value;
    asm volatile("inb %1, %0" : "=a"(value) : "Nd"(port));
    return value;
}

static inline void outb(uint16_t port, uint8_t value) {
    asm volatile("outb %0, %1" : : "a"(value), "Nd"(port));
}

static inline bool wait_input() {
    for (int i = 0; i < 100000; ++i) {
        if (!(inb(0x64) & 2)) return true;
    }
    return false;
}

static inline bool wait_output() {
    for (int i = 0; i < 100000; ++i) {
        if (inb(0x64) & 1) return true;
    }
    return false;
}

static inline void command(uint8_t value) {
    if (wait_input()) outb(0x64, value);
}

static inline void data(uint8_t value) {
    if (wait_input()) outb(0x60, value);
}

static inline uint8_t read_data() {
    return wait_output() ? inb(0x60) : 0;
}

static inline bool mouse_command(uint8_t value) {
    command(0xD4);
    data(value);

    if (!wait_output()) return false;

    return inb(0x60) == 0xFA;
}

static inline char translate(uint8_t code, bool shift) {
    static const char normal[128] = {
        0, 27, '1','2','3','4','5','6','7','8','9','0',
        '-','=','\b','\t',
        'q','w','e','r','t','y','u','i','o','p',
        '[',']','\n',0,
        'a','s','d','f','g','h','j','k','l',
        ';','\'','`',0,'\\',
        'z','x','c','v','b','n','m',
        ',','.','/'
    };

    static const char shifted[128] = {
        0, 27, '!','@','#','$','%','^','&','*','(',')',
        '_','+','\b','\t',
        'Q','W','E','R','T','Y','U','I','O','P',
        '{','}','\n',0,
        'A','S','D','F','G','H','J','K','L',
        ':','"','~',0,'|',
        'Z','X','C','V','B','N','M',
        '<','>','?'
    };

    if (code >= 128) return 0;
    return shift ? shifted[code] : normal[code];
}

static inline bool initialize(State& state) {
    // Disable both PS/2 ports.
    command(0xAD);
    command(0xA7);

    // Flush pending controller output.
    for (int i = 0; i < 32 && (inb(0x64) & 1); ++i) {
        (void)inb(0x60);
    }

    // Read controller configuration.
    command(0x20);
    if (!wait_output()) return false;

    uint8_t config = inb(0x60);

    // Disable IRQs; enable translated keyboard scan codes.
    config &= ~0x03;
    config |= 0x40;

    command(0x60);
    data(config);

    // Enable keyboard and auxiliary ports.
    command(0xAE);
    command(0xA8);

    state.keyboard_available = true;

    // Reset mouse to defaults and enable data reporting.
    bool mouse_ok = mouse_command(0xF6);
    if (mouse_ok) mouse_ok = mouse_command(0xF4);

    state.mouse_available = mouse_ok;

    return true;
}

static inline void poll(State& state) {
    state.key = 0;
    state.mouse_moved = false;

    static bool shift = false;
    static uint8_t mouse_packet[3] = {};
    static int mouse_index = 0;

    // Process a bounded number of pending controller bytes.
    for (int count = 0; count < 32; ++count) {
        uint8_t status = inb(0x64);
        if (!(status & 1)) break;

        uint8_t value = inb(0x60);

        if (status & 0x20) {
            // Mouse data.
            if (!state.mouse_available) continue;

            if (mouse_index == 0 && !(value & 0x08)) continue;

            mouse_packet[mouse_index++] = value;

            if (mouse_index == 3) {
                mouse_index = 0;

                int dx = (int)(int8_t)mouse_packet[1];
                int dy = (int)(int8_t)mouse_packet[2];

                state.mouse_x += dx;
                state.mouse_y -= dy;

                state.left   = mouse_packet[0] & 1;
                state.right  = mouse_packet[0] & 2;
                state.middle = mouse_packet[0] & 4;

                state.mouse_moved = (dx != 0 || dy != 0);
            }
        } else {
            // Keyboard data, translated to set-1 scan codes.
            if (value == 0xE0) continue;

            bool released = value & 0x80;
            uint8_t code = value & 0x7F;

            if (code == 0x2A || code == 0x36) {
                shift = !released;
                continue;
            }

            if (!released) {
                state.key = translate(code, shift);
            }
        }
    }
}

}
