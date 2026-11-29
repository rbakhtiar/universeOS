
#pragma once

#include <stdint.h>

namespace UniverseKeyboard {

struct State {
    bool shift = false;
    bool caps_lock = false;
    bool extended = false;
};

static inline char translate(uint8_t code, bool shift, bool caps) {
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

    static const char upper[128] = {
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

    char c = (shift != caps) ? upper[code] : normal[code];

    return c;
}

static inline char process(State& state, uint8_t code) {
    if (code == 0xE0) {
        state.extended = true;
        return 0;
    }

    bool released = (code & 0x80) != 0;
    uint8_t key = code & 0x7F;

    if (key == 0x2A || key == 0x36) {
        state.shift = !released;
        state.extended = false;
        return 0;
    }

    if (key == 0x3A && !released) {
        state.caps_lock = !state.caps_lock;
        state.extended = false;
        return 0;
    }

    if (released) {
        state.extended = false;
        return 0;
    }

    if (state.extended) {
        state.extended = false;
        return 0;
    }

    return translate(key, state.shift, state.caps_lock);
}

static inline bool initialize(bool (*send)(uint8_t)) {
    // Disable scanning while configuring.
    if (!send(0xF5)) return false;

    // Request translated set-1 scan codes.
    if (!send(0xF0)) return false;
    if (!send(0x01)) return false;

    // Enable scanning.
    return send(0xF4);
}

}
