
#include "kernel/terminal.hpp"

namespace universe::terminal {

static uint32_t screen_width = 0;
static uint32_t screen_height = 0;
static PixelWriter pixel_writer = nullptr;

bool initialize(
    uint32_t width,
    uint32_t height,
    PixelWriter writer
) {
    if (!width || !height || !writer)
        return false;

    screen_width = width;
    screen_height = height;
    pixel_writer = writer;

    return true;
}

void put_pixel(
    uint32_t x,
    uint32_t y,
    uint32_t color
) {
    if (!pixel_writer)
        return;

    if (x >= screen_width || y >= screen_height)
        return;

    pixel_writer(x, y, color);
}

void clear(uint32_t color) {
    if (!pixel_writer)
        return;

    for (uint32_t y = 0; y < screen_height; y++) {
        for (uint32_t x = 0; x < screen_width; x++) {
            pixel_writer(x, y, color);
        }
    }
}

uint32_t width() {
    return screen_width;
}

uint32_t height() {
    return screen_height;
}

}
