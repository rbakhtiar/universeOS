
#pragma once

#include <stdint.h>

namespace universe::terminal {

using PixelWriter = void (*)(
    uint32_t x,
    uint32_t y,
    uint32_t color
);

bool initialize(
    uint32_t width,
    uint32_t height,
    PixelWriter writer
);

void clear(uint32_t color);
void put_pixel(uint32_t x, uint32_t y, uint32_t color);
uint32_t width();
uint32_t height();

}
