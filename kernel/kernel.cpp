
#include <stdint.h>
#include <stddef.h>
#include <limine.h>

#define LIMINE_REQUESTS __attribute__((used, section(".limine_requests")))

LIMINE_REQUESTS_START_MARKER

LIMINE_BASE_REVISION(3);

static volatile struct limine_framebuffer_request framebuffer_request LIMINE_REQUESTS = {
    .id = LIMINE_FRAMEBUFFER_REQUEST,
    .revision = 0
};

LIMINE_REQUESTS_END_MARKER

namespace UniverseOS {

static limine_framebuffer* framebuffer = nullptr;

static constexpr uint32_t BACKGROUND = 0x071A15;
static constexpr uint32_t PANEL = 0x102820;
static constexpr uint32_t ACCENT = 0x00D6A0;
static constexpr uint32_t WHITE = 0xE8F2ED;

static void put_pixel(uint64_t x, uint64_t y, uint32_t color) {
    if (!framebuffer || x >= framebuffer->width || y >= framebuffer->height)
        return;

    auto* pixels = static_cast<uint32_t*>(framebuffer->address);
    uint64_t pitch_pixels = framebuffer->pitch / 4;

    pixels[y * pitch_pixels + x] = color;
}

static void fill_rect(
    uint64_t x, uint64_t y,
    uint64_t width, uint64_t height,
    uint32_t color
) {
    if (!framebuffer) return;

    for (uint64_t py = y; py < y + height && py < framebuffer->height; py++) {
        for (uint64_t px = x; px < x + width && px < framebuffer->width; px++) {
            put_pixel(px, py, color);
        }
    }
}

static void draw_desktop() {
    if (!framebuffer) return;

    fill_rect(0, 0, framebuffer->width, framebuffer->height, BACKGROUND);

    fill_rect(0, 0, framebuffer->width, 38, PANEL);

    fill_rect(20, 13, 12, 12, ACCENT);

    fill_rect(0, framebuffer->height - 62, framebuffer->width, 62, PANEL);

    uint64_t dock_width = 260;
    uint64_t dock_x = (framebuffer->width > dock_width)
        ? (framebuffer->width - dock_width) / 2
        : 0;

    fill_rect(dock_x, framebuffer->height - 52, dock_width, 38, 0x183A2E);

    fill_rect(dock_x + 12, framebuffer->height - 42, 18, 18, ACCENT);
    fill_rect(dock_x + 42, framebuffer->height - 42, 18, 18, 0xD5B56A);
    fill_rect(dock_x + 72, framebuffer->height - 42, 18, 18, WHITE);

    uint64_t window_width = 380;
    uint64_t window_height = 190;

    uint64_t window_x = framebuffer->width > window_width
        ? (framebuffer->width - window_width) / 2 : 10;

    uint64_t window_y = framebuffer->height > window_height
        ? (framebuffer->height - window_height) / 2 : 45;

    fill_rect(window_x, window_y, window_width, window_height, 0x10271F);
    fill_rect(window_x, window_y, window_width, 30, 0x1B4032);

    fill_rect(window_x + 18, window_y + 55, 100, 5, ACCENT);
    fill_rect(window_x + 18, window_y + 75, 230, 4, 0x78968A);
    fill_rect(window_x + 18, window_y + 90, 190, 4, 0x78968A);

    fill_rect(window_x + 18, window_y + 125, 115, 28, ACCENT);
}

}

extern "C" void kernel_main() {
    if (framebuffer_request.response == nullptr ||
        framebuffer_request.response->framebuffer_count == 0) {
        for (;;) {
            asm volatile("hlt");
        }
    }

    UniverseOS::framebuffer =
        framebuffer_request.response->framebuffers[0];

    UniverseOS::draw_desktop();

    for (;;) {
        asm volatile("hlt");
    }
}
