
#include <stdint.h>
#include <stddef.h>
#include <limine.h>

// ============================================================
// LIMINE BOOT REQUESTS
// ============================================================

__attribute__((used, section(".limine_requests_start")))
static volatile uint64_t request_start[] =
    LIMINE_REQUESTS_START_MARKER;

__attribute__((used, section(".limine_requests")))
static volatile uint64_t base_revision[] =
    LIMINE_BASE_REVISION(3);

__attribute__((used, section(".limine_requests")))
static volatile struct limine_framebuffer_request framebuffer_request = {
    .id = LIMINE_FRAMEBUFFER_REQUEST,
    .revision = 0,
    .response = nullptr
};

__attribute__((used, section(".limine_requests_end")))
static volatile uint64_t request_end[] =
    LIMINE_REQUESTS_END_MARKER;

// ============================================================
// UNIVERSEOS KERNEL
// ============================================================

namespace UniverseOS {

static uint32_t* fb = nullptr;
static uint64_t width = 0;
static uint64_t height = 0;
static uint64_t pitch = 0;

static uint8_t red_shift = 16;
static uint8_t green_shift = 8;
static uint8_t blue_shift = 0;

static constexpr uint32_t BG       = 0x06130F;
static constexpr uint32_t PANEL    = 0x0B211A;
static constexpr uint32_t SURFACE  = 0x102C22;
static constexpr uint32_t EMERALD  = 0x00C78A;
static constexpr uint32_t WHITE    = 0xE4F0E9;
static constexpr uint32_t MUTED    = 0x78968A;
static constexpr uint32_t GOLD     = 0xC7A96B;

static uint32_t pixel_color(
    uint8_t r, uint8_t g, uint8_t b
) {
    return
        (static_cast<uint32_t>(r) << red_shift) |
        (static_cast<uint32_t>(g) << green_shift) |
        (static_cast<uint32_t>(b) << blue_shift);
}

static void pixel(int x, int y, uint32_t color) {
    if (!fb || x < 0 || y < 0)
        return;

    if (static_cast<uint64_t>(x) >= width ||
        static_cast<uint64_t>(y) >= height)
        return;

    fb[static_cast<uint64_t>(y) * pitch + x] = color;
}

static void fill(
    int x, int y, int w, int h, uint32_t color
) {
    if (w <= 0 || h <= 0)
        return;

    for (int py = y; py < y + h; ++py) {
        for (int px = x; px < x + w; ++px) {
            pixel(px, py, color);
        }
    }
}

static void border(
    int x, int y, int w, int h, uint32_t color
) {
    fill(x, y, w, 2, color);
    fill(x, y + h - 2, w, 2, color);
    fill(x, y, 2, h, color);
    fill(x + w - 2, y, 2, h, color);
}

// ============================================================
// BITMAP FONT
// ============================================================

static const uint8_t* glyph(char c) {
    static const uint8_t blank[5] = {};
    static const uint8_t letters[26][5] = {
        {0x7E,0x11,0x11,0x11,0x7E},
        {0x7F,0x49,0x49,0x49,0x36},
        {0x3E,0x41,0x41,0x41,0x22},
        {0x7F,0x41,0x41,0x22,0x1C},
        {0x7F,0x49,0x49,0x49,0x41},
        {0x7F,0x09,0x09,0x09,0x01},
        {0x3E,0x41,0x49,0x49,0x7A},
        {0x7F,0x08,0x08,0x08,0x7F},
        {0x00,0x41,0x7F,0x41,0x00},
        {0x20,0x40,0x41,0x3F,0x01},
        {0x7F,0x08,0x14,0x22,0x41},
        {0x7F,0x40,0x40,0x40,0x40},
        {0x7F,0x02,0x0C,0x02,0x7F},
        {0x7F,0x04,0x08,0x10,0x7F},
        {0x3E,0x41,0x41,0x41,0x3E},
        {0x7F,0x09,0x09,0x09,0x06},
        {0x3E,0x41,0x51,0x21,0x5E},
        {0x7F,0x09,0x19,0x29,0x46},
        {0x46,0x49,0x49,0x49,0x31},
        {0x01,0x01,0x7F,0x01,0x01},
        {0x3F,0x40,0x40,0x40,0x3F},
        {0x1F,0x20,0x40,0x20,0x1F},
        {0x3F,0x40,0x30,0x40,0x3F},
        {0x63,0x14,0x08,0x14,0x63},
        {0x07,0x08,0x70,0x08,0x07},
        {0x61,0x51,0x49,0x45,0x43}
    };

    static const uint8_t digits[10][5] = {
        {0x3E,0x45,0x49,0x51,0x3E},
        {0x00,0x42,0x7F,0x40,0x00},
        {0x42,0x61,0x51,0x49,0x46},
        {0x21,0x41,0x45,0x4B,0x31},
        {0x18,0x14,0x12,0x7F,0x10},
        {0x27,0x45,0x45,0x45,0x39},
        {0x3C,0x4A,0x49,0x49,0x30},
        {0x01,0x71,0x09,0x05,0x03},
        {0x36,0x49,0x49,0x49,0x36},
        {0x06,0x49,0x49,0x29,0x1E}
    };

    if (c >= 'A' && c <= 'Z')
        return letters[c - 'A'];

    if (c >= 'a' && c <= 'z')
        return letters[c - 'a'];

    if (c >= '0' && c <= '9')
        return digits[c - '0'];

    return blank;
}

static void draw_text(
    const char* str,
    int x,
    int y,
    uint32_t color,
    int scale = 2
) {
    while (*str) {
        const uint8_t* data = glyph(*str);

        for (int col = 0; col < 5; ++col) {
            for (int row = 0; row < 7; ++row) {
                if (data[col] & (1 << row)) {
                    fill(
                        x + col * scale,
                        y + row * scale,
                        scale,
                        scale,
                        color
                    );
                }
            }
        }

        x += 6 * scale;
        ++str;
    }
}

// ============================================================
// FRAMEBUFFER
// ============================================================

static bool initialize_framebuffer() {
    if (!framebuffer_request.response)
        return false;

    auto* response = framebuffer_request.response;

    if (response->framebuffer_count == 0)
        return false;

    auto* frame = response->framebuffers[0];

    if (!frame || !frame->address || frame->bpp != 32)
        return false;

    fb = static_cast<uint32_t*>(frame->address);

    width = frame->width;
    height = frame->height;
    pitch = frame->pitch / sizeof(uint32_t);

    red_shift = frame->red_mask_shift;
    green_shift = frame->green_mask_shift;
    blue_shift = frame->blue_mask_shift;

    return width > 0 && height > 0 && pitch >= width;
}

// ============================================================
// DESKTOP COMPONENTS
// ============================================================

static void draw_background() {
    fill(0, 0, static_cast<int>(width),
         static_cast<int>(height), BG);

    // Decorative emerald geometry.
    int cx = static_cast<int>(width / 2);
    int cy = static_cast<int>(height / 2);

    for (int i = 0; i < 8; ++i) {
        border(
            cx - 160 + i * 10,
            cy - 100 + i * 10,
            320 - i * 20,
            200 - i * 20,
            0x0A2118
        );
    }
}

static void draw_topbar() {
    fill(0, 0, static_cast<int>(width), 38, PANEL);
    fill(0, 37, static_cast<int>(width), 1, EMERALD);

    draw_text("UNIVERSE OS", 18, 14, WHITE, 1);

    fill(static_cast<int>(width) - 34, 14, 8, 8, EMERALD);
}

static void draw_dock() {
    const int dock_w = 260;
    const int dock_h = 54;

    int x = (static_cast<int>(width) - dock_w) / 2;
    int y = static_cast<int>(height) - dock_h - 18;

    fill(x, y, dock_w, dock_h, PANEL);
    border(x, y, dock_w, dock_h, 0x315447);

    // Home.
    fill(x + 20, y + 26, 25, 15, EMERALD);
    fill(x + 25, y + 19, 15, 8, EMERALD);

    // Terminal.
    fill(x + 72, y + 12, 32, 30, SURFACE);
    draw_text(">", x + 82, y + 22, EMERALD, 1);

    // Files.
    fill(x + 126, y + 18, 32, 24, GOLD);
    fill(x + 131, y + 13, 14, 6, GOLD);

    // Settings.
    fill(x + 180, y + 12, 30, 30, SURFACE);
    fill(x + 190, y + 22, 10, 10, EMERALD);
}

static void draw_welcome_window() {
    int w = 440;
    int h = 250;

    if (width < 470 || height < 380) {
        w = static_cast<int>(width) - 30;
        h = static_cast<int>(height) - 130;
    }

    if (w < 100 || h < 80)
        return;

    int x = (static_cast<int>(width) - w) / 2;
    int y = (static_cast<int>(height) - h) / 2;

    fill(x + 6, y + 6, w, h, 0x020805);
    fill(x, y, w, h, PANEL);
    border(x, y, w, h, 0x315447);

    fill(x, y, w, 35, SURFACE);
    fill(x, y + 34, w, 1, EMERALD);

    draw_text("WELCOME", x + 16, y + 14, WHITE, 1);

    fill(x + w - 60, y + 14, 8, 8, GOLD);
    fill(x + w - 42, y + 14, 8, 8, EMERALD);
    fill(x + w - 24, y + 14, 8, 8, 0xD56B6B);

    int center = x + w / 2;

    draw_text("UNIVERSE OS", center - 66, y + 78, EMERALD, 2);

    fill(center - 55, y + 108, 110, 2, GOLD);

    draw_text(
        "YOUR DESKTOP IS READY",
        center - 90, y + 133, WHITE, 1
    );

    draw_text(
        "BUILT FROM THE GROUND UP",
        center - 96, y + 158, MUTED, 1
    );

    fill(center - 5, y + h - 34, 10, 10, EMERALD);
}

static void draw_desktop() {
    draw_background();
    draw_topbar();
    draw_welcome_window();
    draw_dock();
}

} // namespace UniverseOS

// ============================================================
// KERNEL ENTRY POINT
// ============================================================

extern "C" void kernel_main() {
    if (!UniverseOS::initialize_framebuffer()) {
        for (;;) {
            asm volatile("cli; hlt");
        }
    }

    UniverseOS::draw_desktop();

    for (;;) {
        asm volatile("hlt");
    }
}
