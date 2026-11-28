#include <stdint.h>

namespace UniverseDesktop {

struct DesktopState {
    uint32_t background;
    uint8_t brightness;
    bool dock_visible;
    bool panel_visible;
    bool initialized;
};

static DesktopState state = {
    0x102B24,
    100,
    true,
    true,
    false
};

void initialize() {
    state.initialized = true;
}

void set_background(uint32_t color) {
    state.background = color;
}

void set_brightness(uint8_t value) {
    state.brightness = value > 100 ? 100 : value;
}

void show_dock(bool visible) {
    state.dock_visible = visible;
}

void show_panel(bool visible) {
    state.panel_visible = visible;
}

const DesktopState& get_state() {
    return state;
}

}
