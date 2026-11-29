
#pragma once

#include <stdint.h>

#include "keyboard.hpp"
#include "mouse.hpp"

namespace UniverseInput {

static inline uint8_t inb(uint16_t port) {
    uint8_t value;

    asm volatile(
        "inb %1, %0"
        : "=a"(value)
        : "Nd"(port)
    );

    return value;
}

static inline void outb(uint16_t port, uint8_t value) {
    asm volatile(
        "outb %0, %1"
        :
        : "a"(value), "Nd"(port)
    );
}

static inline bool wait_input() {
    for (int i = 0; i < 100000; ++i) {
        if (!(inb(0x64) & 2))
            return true;

        asm volatile("pause");
    }

    return false;
}

static inline bool wait_output() {
    for (int i = 0; i < 100000; ++i) {
        if (inb(0x64) & 1)
            return true;

        asm volatile("pause");
    }

    return false;
}

static inline bool controller_command(uint8_t value) {
    if (!wait_input()) return false;

    outb(0x64, value);
    return true;
}

static inline bool controller_data(uint8_t value) {
    if (!wait_input()) return false;

    outb(0x60, value);
    return true;
}

static inline bool send_keyboard(uint8_t value) {
    if (!controller_data(value))
        return false;

    if (!wait_output())
        return false;

    return inb(0x60) == 0xFA;
}

static inline bool send_mouse(uint8_t value) {
    if (!controller_command(0xD4))
        return false;

    if (!controller_data(value))
        return false;

    if (!wait_output())
        return false;

    return inb(0x60) == 0xFA;
}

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

    UniverseKeyboard::State keyboard;
    UniverseMouse::Packet mouse_packet;
};

static inline bool initialize(State& state) {
    // Disable both PS/2 ports.
    if (!controller_command(0xAD)) return false;
    if (!controller_command(0xA7)) return false;

    // Clear pending controller output.
    for (int i = 0; i < 32; ++i) {
        if (!(inb(0x64) & 1)) break;
        (void)inb(0x60);
    }

    // Read controller configuration.
    if (!controller_command(0x20))
        return false;

    if (!wait_output())
        return false;

    uint8_t config = inb(0x60);

    // Disable hardware IRQs; enable scan-code translation.
    config &= ~0x03;
    config |= 0x40;

    if (!controller_command(0x60))
        return false;

    if (!controller_data(config))
        return false;

    // Enable keyboard port.
    if (!controller_command(0xAE))
        return false;

    state.keyboard_available =
        UniverseKeyboard::initialize(send_keyboard);

    // Enable auxiliary mouse port.
    if (controller_command(0xA8)) {
        state.mouse_available =
            send_mouse(0xF6) && send_mouse(0xF4);
    }

    return state.keyboard_available || state.mouse_available;
}

static inline void poll(State& state) {
    state.key = 0;
    state.mouse_moved = false;

    // Process a bounded number of pending bytes.
    for (int count = 0; count < 32; ++count) {
        uint8_t status = inb(0x64);

        if (!(status & 1))
            break;

        uint8_t value = inb(0x60);

        if (status & 0x20) {
            // Auxiliary device: mouse.
            if (!state.mouse_available)
                continue;

            bool moved = UniverseMouse::process(
                state.mouse_packet,
                value,
                state.mouse_x,
                state.mouse_y,
                state.left,
                state.right,
                state.middle
            );

            state.mouse_moved |= moved;
        } else {
            // Keyboard.
            if (!state.keyboard_available)
                continue;

            char key = UniverseKeyboard::process(
                state.keyboard,
                value
            );

            if (key)
                state.key = key;
        }
    }
}

}
