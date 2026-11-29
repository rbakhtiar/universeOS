#pragma once

#include <stdint.h>

namespace UniverseMouse {

struct Packet {
    uint8_t bytes[3] = {};
    uint8_t index = 0;
};

struct State {
    int x = 0;
    int y = 0;

    bool left = false;
    bool right = false;
    bool middle = false;

    bool moved = false;
};

static inline void reset(Packet& packet) {
    packet.index = 0;
}

static inline bool process(
    Packet& packet,
    State& state,
    uint8_t value
) {
    // Synchronize the beginning of a mouse packet.
    if (packet.index == 0 && !(value & 0x08))
        return false;

    packet.bytes[packet.index++] = value;

    if (packet.index < 3)
        return false;

    packet.index = 0;

    uint8_t flags = packet.bytes[0];

    // Reject movement overflow.
    if (flags & 0xC0)
        return false;

    int dx = static_cast<int8_t>(packet.bytes[1]);
    int dy = static_cast<int8_t>(packet.bytes[2]);

    state.x += dx;
    state.y -= dy;

    state.left = (flags & 0x01) != 0;
    state.right = (flags & 0x02) != 0;
    state.middle = (flags & 0x04) != 0;

    state.moved = (dx != 0 || dy != 0);

    return true;
}

}
