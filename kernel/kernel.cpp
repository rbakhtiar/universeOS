
#include <stdint.h>
#include <stddef.h>
#include <limine.h>
#include "mouse.hpp"

// ============================================================
// UNIVERSEOS — GRAPHICAL KERNEL
// ============================================================

namespace UniverseOS {

static constexpr uint32_t BACKGROUND = 0x06130F;
static constexpr uint32_t PANEL      = 0x0B211A;
static constexpr uint32_t SURFACE    = 0x102C22;
static constexpr uint32_t EMERALD    = 0x00C78A;
static constexpr uint32_t LIGHT      = 0xDCECE4;
static constexpr uint32_t MUTED      = 0x78968A;
static constexpr uint32_t GOLD       = 0xC7A96B;

static uint32_t* framebuffer = nullptr;
static uint64_t screen_width = 0;
static uint64_t screen_height = 0;
static uint64_t pitch_pixels = 0;

static uint8_t red_shift = 16;
static uint8_t green_shift = 8;
static uint8_t blue_shift = 0;

static uint32_t rgb(uint8_t r, uint8_t g, uint8_t b) {
    return
        ((static_cast<uint32_t>(r) >> (8 - 8)) << red_shift) |
        ((static_cast<uint32_t>(g) >> (8 - 8)) << green_shift) |
        ((static_cast<uint32_t>(b) >> (8 - 8)) << blue_shift);
}

static void put_pixel(int x, int y, uint32_t color) {
    if (!framebuffer)
        return;

    if (x < 0 || y < 0)
        return;

    if (static_cast<uint64_t>(x) >= screen_width ||
        static_cast<uint64_t>(y) >= screen_height)
        return;

    framebuffer[static_cast<uint64_t>(y) * pitch_pixels + x] = color;
}

static void rectangle(int x, int y, int width, int height, uint32_t color) {
    if (width <= 0 || height <= 0)
        return;

    for (int py = y; py < y + height; ++py) {
        for (int px = x; px < x + width; ++px) {
            put_pixel(px, py, color);
        }
    }
}

static void outline(int x, int y, int w, int h, uint32_t color) {
    rectangle(x, y, w, 2, color);
    rectangle(x, y + h - 2, w, 2, color);
    rectangle(x, y, 2, h, color);
    rectangle(x + w - 2, y, 2, h, color);
}

// ============================================================
// 5x7 BITMAP FONT
// ============================================================

static const uint8_t* glyph(char c) {
    static const uint8_t blank[5] = {0,0,0,0,0};

    static const uint8_t A[5] = {0x7E,0x11,0x11,0x11,0x7E};
    static const uint8_t B[5] = {0x7F,0x49,0x49,0x49,0x36};
    static const uint8_t C[5] = {0x3E,0x41,0x41,0x41,0x22};
    static const uint8_t D[5] = {0x7F,0x41,0x41,0x22,0x1C};
    static const uint8_t E[5] = {0x7F,0x49,0x49,0x49,0x41};
    static const uint8_t F[5] = {0x7F,0x09,0x09,0x09,0x01};
    static const uint8_t G[5] = {0x3E,0x41,0x49,0x49,0x7A};
    static const uint8_t H[5] = {0x7F,0x08,0x08,0x08,0x7F};
    static const uint8_t I[5] = {0x00,0x41,0x7F,0x41,0x00};
    static const uint8_t J[5] = {0x20,0x40,0x41,0x3F,0x01};
    static const uint8_t K[5] = {0x7F,0x08,0x14,0x22,0x41};
    static const uint8_t L[5] = {0x7F,0x40,0x40,0x40,0x40};
    static const uint8_t M[5] = {0x7F,0x02,0x0C,0x02,0x7F};
    static const uint8_t N[5] = {0x7F,0x04,0x08,0x10,0x7F};
    static const uint8_t O[5] = {0x3E,0x41,0x41,0x41,0x3E};
    static const uint8_t P[5] = {0x7F,0x09,0x09,0x09,0x06};
    static const uint8_t Q[5] = {0x3E,0x41,0x51,0x21,0x5E};
    static const uint8_t R[5] = {0x7F,0x09,0x19,0x29,0x46};
    static const uint8_t S[5] = {0x46,0x49,0x49,0x49,0x31};
    static const uint8_t T[5] = {0x01,0x01,0x7F,0x01,0x01};
    static const uint8_t U[5] = {0x3F,0x40,0x40,0x40,0x3F};
    static const uint8_t V[5] = {0x1F,0x20,0x40,0x20,0x1F};
    static const uint8_t W[5] = {0x3F,0x40,0x30,0x40,0x3F};
    static const uint8_t X[5] = {0x63,0x14,0x08,0x14,0x63};
    static const uint8_t Y[5] = {0x07,0x08,0x70,0x08,0x07};
    static const uint8_t Z[5] = {0x61,0x51,0x49,0x45,0x43};

    static const uint8_t zero[5] = {0x3E,0x45,0x49,0x51,0x3E};
    static const uint8_t one[5]  = {0x00,0x42,0x7F,0x40,0x00};
    static const uint8_t two[5]  = {0x42,0x61,0x51,0x49,0x46};
    static const uint8_t three[5]= {0x21,0x41,0x45,0x4B,0x31};
    static const uint8_t four[5] = {0x18,0x14,0x12,0x7F,0x10};
    static const uint8_t five[5] = {0x27,0x45,0x45,0x45,0x39};
    static const uint8_t six[5]  = {0x3C,0x4A,0x49,0x49,0x30};
    static const uint8_t seven[5]= {0x01,0x71,0x09,0x05,0x03};
    static const uint8_t eight[5]= {0x36,0x49,0x49,0x49,0x36};
    static const uint8_t nine[5] = {0x06,0x49,0x49,0x29,0x1E};

    switch (c) {
        case 'A': return A; case 'B': return B;
        case 'C': return C; case 'D': return D;
        case 'E': return E; case 'F': return F;
        case 'G': return G; case 'H': return H;
        case 'I': return I; case 'J': return J;
        case 'K': return K; case 'L': return L;
        case 'M': return M; case 'N': return N;
        case 'O': return O; case 'P': return P;
        case 'Q': return Q; case 'R': return R;
        case 'S': return S; case 'T': return T;
        case 'U': return U; case 'V': return V;
        case 'W': return W; case 'X': return X;
        case 'Y': return Y; case 'Z': return Z;
        case '0': return zero; case '1': return one;
        case '2': return two; case '3': return three;
        case '4': return four; case '5': return five;
        case '6': return six; case '7': return seven;
        case '8': return eight; case '9': return nine;
        default: return blank;
    }
}

static void text(const char* str, int x, int y, uint32_t color, int scale = 2) {
    while (*str) {
        const uint8_t* bitmap = glyph(*str);

        for (int col = 0; col < 5; ++col) {
            for (int row = 0; row < 7; ++row) {
                if (bitmap[col] & (1 << row)) {
                    rectangle(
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
// DESKTOP
// ============================================================

static void draw_background() {
    rectangle(0, 0, screen_width, screen_height, BACKGROUND);

    // Subtle emerald center glow.
    int cx = static_cast<int>(screen_width / 2);
    int cy = static_cast<int>(screen_height / 2);

    for (int i = 0; i < 9; ++i) {
        rectangle(
            cx - 180 + i * 10,
            cy - 100 + i * 6,
            360 - i * 20,
            200 - i * 12,
            i % 2 ? BACKGROUND : 0x071811
        );
    }
}

static void draw_topbar() {
    rectangle(0, 0, screen_width, 38, PANEL);
    rectangle(0, 37, screen_width, 1, EMERALD);

    text("UNIVERSE OS", 18, 13, LIGHT, 1);

    // Status indicator.
    rectangle(
        static_cast<int>(screen_width) - 34,
        15,
        8,
        8,
        EMERALD
    );
}

static void draw_dock() {
    int dock_width = 260;
    int dock_height = 54;

    int x = (static_cast<int>(screen_width) - dock_width) / 2;
    int y = static_cast<int>(screen_height) - dock_height - 18;

    rectangle(x, y, dock_width, dock_height, PANEL);
    outline(x, y, dock_width, dock_height, 0x315447);

    const int icon_y = y + 13;

    // Home icon.
    rectangle(x + 18, icon_y + 8, 24, 17, EMERALD);
    rectangle(x + 22, icon_y + 3, 16, 7, EMERALD);

    // Terminal icon.
    rectangle(x + 72, icon_y, 32, 30, SURFACE);
    text(">", x + 80, icon_y + 8, EMERALD, 2);

    // Files icon.
    rectangle(x + 126, icon_y + 5, 32, 24, GOLD);
    rectangle(x + 130, icon_y, 14, 7, GOLD);

    // Settings icon.
    rectangle(x + 180, icon_y, 30, 30, SURFACE);
    rectangle(x + 190, icon_y + 10, 10, 10, EMERALD);
}

static void draw_welcome_window() {
    int w = 440;
    int h = 250;

    if (screen_width < static_cast<uint64_t>(w + 30) ||
        screen_height < static_cast<uint64_t>(h + 100)) {
        w = static_cast<int>(screen_width) - 30;
        h = static_cast<int>(screen_height) - 130;
    }

    int x = (static_cast<int>(screen_width) - w) / 2;
    int y = (static_cast<int>(screen_height) - h) / 2;

    rectangle(x + 5, y + 5, w, h, 0x030B08);
    rectangle(x, y, w, h, PANEL);
    outline(x, y, w, h, 0x315447);

    // Window title bar.
    rectangle(x, y, w, 34, SURFACE);
    rectangle(x, y + 33, w, 1, EMERALD);

    text("WELCOME", x + 16, y + 12, LIGHT, 1);

    // Window controls.
    rectangle(x + w - 58, y + 13, 8, 8, GOLD);
    rectangle(x + w - 40, y + 13, 8, 8, EMERALD);
    rectangle(x + w - 22, y + 13, 8, 8, 0xD56B6B);

    // Welcome content.
    int center = x + w / 2;

    text("UNIVERSE OS", center - 66, y + 76, EMERALD, 2);

    rectangle(center - 55, y + 105, 110, 2, GOLD);

    text("YOUR DESKTOP IS READY", center - 90, y + 129, LIGHT, 1);

    text("BUILT FROM THE GROUND UP", center - 96, y + 157, MUTED, 1);

    // Emerald accent.
    rectangle(center - 5, y + 195, 10, 10, EMERALD);
}

static void draw_desktop() {
    draw_background();
    draw_topbar();
    draw_welcome_window();
    draw_dock();
}

// ============================================================
// FRAMEBUFFER INITIALIZATION
// ============================================================

static bool initialize_framebuffer() {
    if (!framebuffer_request.response)
        return false;

    auto* response = framebuffer_request.response;

    if (response->framebuffer_count == 0)
        return false;

    auto* fb = response->framebuffers[0];

    if (!fb || !fb->address || fb->bpp != 32)
        return false;

    framebuffer = static_cast<uint32_t*>(fb->address);
    screen_width = fb->width;
    screen_height = fb->height;
    pitch_pixels = fb->pitch / sizeof(uint32_t);

    red_shift = fb->red_mask_shift;
    green_shift = fb->green_mask_shift;
    blue_shift = fb->blue_mask_shift;

    return screen_width > 0 && screen_height > 0;
}

} // namespace UniverseOS

// ============================================================
// LIMINE BOOT PROTOCOL REQUESTS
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
// KERNEL ENTRY POINT
// ============================================================

extern "C" void kernel_main() {
    if (!UniverseOS::initialize_framebuffer()) {
        for (;;) {
            asm volatile("cli; hlt");
        }
    }

    UniverseOS::draw_desktop();

    // Keep the desktop visible.
    for (;;) {
        asm volatile("hlt");
    }
}
