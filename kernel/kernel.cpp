
#include <stdint.h>
#include <stddef.h>
#include <limine.h>
#include "input.hpp"

extern "C" void arch_halt();

namespace {

__attribute__((used, section(".limine_requests_start")))
static volatile uint64_t request_start[] =
    LIMINE_REQUESTS_START_MARKER;

__attribute__((used, section(".limine_requests")))
static volatile uint64_t base_revision[] =
    LIMINE_BASE_REVISION(6);

__attribute__((used, section(".limine_requests")))
static volatile limine_framebuffer_request framebuffer_request = {
    .id = LIMINE_FRAMEBUFFER_REQUEST_ID,
    .revision = 0,
    .response = nullptr
};

__attribute__((used, section(".limine_requests_end")))
static volatile uint64_t request_end[] =
    LIMINE_REQUESTS_END_MARKER;

// --------------------------------------------------
// SERIAL
// --------------------------------------------------

static inline void outb(uint16_t port, uint8_t value) {
    asm volatile("outb %0, %1" : : "a"(value), "Nd"(port));
}

static void serial_init() {
    outb(0x3F9, 0x00);
    outb(0x3FB, 0x80);
    outb(0x3F8, 0x03);
    outb(0x3F9, 0x00);
    outb(0x3FB, 0x03);
    outb(0x3FA, 0xC7);
    outb(0x3FC, 0x0B);
}

static void print(const char* text) {
    while (*text) {
        outb(0x3F8, static_cast<uint8_t>(*text++));
    }
}

// --------------------------------------------------
// GRAPHICS
// --------------------------------------------------

static uint32_t channel(
    uint8_t value,
    uint8_t size,
    uint8_t shift
) {
    if (size == 0 || size > 8 || shift >= 32)
        return 0;

    uint64_t maximum = (1ULL << size) - 1;

    return static_cast<uint32_t>(
        ((uint64_t)value * maximum / 255) << shift
    );
}

static uint32_t rgb(
    limine_framebuffer* fb,
    uint8_t r,
    uint8_t g,
    uint8_t b
) {
    return channel(r, fb->red_mask_size, fb->red_mask_shift)
         | channel(g, fb->green_mask_size, fb->green_mask_shift)
         | channel(b, fb->blue_mask_size, fb->blue_mask_shift);
}

static void pixel(
    limine_framebuffer* fb,
    uint64_t x,
    uint64_t y,
    uint32_t color
) {
    if (x >= fb->width || y >= fb->height)
        return;

    volatile uint32_t* pixels =
        static_cast<volatile uint32_t*>(fb->address);

    uint64_t pitch = fb->pitch / 4;

    pixels[y * pitch + x] = color;
}

static void rectangle(
    limine_framebuffer* fb,
    uint64_t x,
    uint64_t y,
    uint64_t width,
    uint64_t height,
    uint32_t color
) {
    if (x >= fb->width || y >= fb->height)
        return;

    if (width > fb->width - x)
        width = fb->width - x;

    if (height > fb->height - y)
        height = fb->height - y;

    for (uint64_t row = y; row < y + height; ++row) {
        for (uint64_t col = x; col < x + width; ++col) {
            pixel(fb, col, row, color);
        }
    }
}

static void line(
    limine_framebuffer* fb,
    uint64_t x,
    uint64_t y,
    uint64_t width,
    uint32_t color
) {
    rectangle(fb, x, y, width, 1, color);
}

// --------------------------------------------------
// FONT
// --------------------------------------------------

static const uint8_t font[36][7] = {
    {14,17,17,31,17,17,17},
    {30,17,17,30,17,17,30},
    {14,17,16,16,16,17,14},
    {30,17,17,17,17,17,30},
    {31,16,16,30,16,16,31},
    {31,16,16,30,16,16,16},
    {14,17,16,23,17,17,15},
    {17,17,17,31,17,17,17},
    {31,4,4,4,4,4,31},
    {7,2,2,2,18,18,12},
    {17,18,20,24,20,18,17},
    {16,16,16,16,16,16,31},
    {17,27,21,21,17,17,17},
    {17,25,21,19,17,17,17},
    {14,17,17,17,17,17,14},
    {30,17,17,30,16,16,16},
    {14,17,17,17,21,18,13},
    {30,17,17,30,20,18,17},
    {15,16,16,14,1,1,30},
    {31,4,4,4,4,4,4},
    {17,17,17,17,17,17,14},
    {17,17,17,17,17,10,4},
    {17,17,17,21,21,21,10},
    {17,17,10,4,10,17,17},
    {17,17,10,4,4,4,4},
    {31,1,2,4,8,16,31},
    {14,17,19,21,25,17,14},
    {4,12,4,4,4,4,14},
    {14,17,1,2,4,8,31},
    {30,1,1,14,1,1,30},
    {2,6,10,18,31,2,2},
    {31,16,16,30,1,1,30},
    {14,16,16,30,17,17,14},
    {31,1,2,4,8,8,8},
    {14,17,17,14,17,17,14},
    {14,17,17,15,1,1,14}
};

static int glyph_index(char c) {
    if (c >= 'A' && c <= 'Z')
        return c - 'A';

    if (c >= '0' && c <= '9')
        return 26 + c - '0';

    return -1;
}

static void draw_text(
    limine_framebuffer* fb,
    uint64_t x,
    uint64_t y,
    const char* text,
    uint32_t color,
    uint64_t scale
) {
    if (!scale)
        return;

    while (*text) {
        int index = glyph_index(*text);

        if (index >= 0) {
            for (uint64_t row = 0; row < 7; ++row) {
                for (uint64_t col = 0; col < 5; ++col) {
                    if (font[index][row] & (1 << (4 - col))) {
                        rectangle(
                            fb,
                            x + col * scale,
                            y + row * scale,
                            scale,
                            scale,
                            color
                        );
                    }
                }
            }
        }

        x += 6 * scale;
        ++text;
    }
}

// --------------------------------------------------
// DESKTOP
// --------------------------------------------------

static void draw_background(limine_framebuffer* fb) {
    for (uint64_t y = 0; y < fb->height; ++y) {
        uint8_t green =
            19 + static_cast<uint8_t>(
                y * 22 / fb->height
            );

        uint32_t color = rgb(fb, 5, green, 16);

        rectangle(fb, 0, y, fb->width, 1, color);
    }

    uint32_t glow = rgb(fb, 12, 62, 43);

    rectangle(
        fb,
        fb->width / 8,
        fb->height / 5,
        fb->width * 3 / 4,
        2,
        glow
    );
}

static void draw_topbar(limine_framebuffer* fb) {
    uint32_t bar = rgb(fb, 5, 22, 19);
    uint32_t white = rgb(fb, 225, 239, 230);
    uint32_t accent = rgb(fb, 45, 190, 135);

    rectangle(fb, 0, 0, fb->width, 34, bar);

    draw_text(fb, 18, 12, "UNIVERSEOS", white, 1);

    if (fb->width > 150) {
        draw_text(
            fb,
            fb->width - 135,
            12,
            "GENESIS 03",
            accent,
            1
        );
    }

    line(fb, 0, 34, fb->width, accent);
}

static void draw_dock(limine_framebuffer* fb) {
    uint64_t dock_width = fb->width / 3;

    if (dock_width < 180)
        dock_width = 180;

    if (dock_width > fb->width)
        dock_width = fb->width;

    uint64_t dock_height = 46;

    if (dock_height > fb->height)
        dock_height = fb->height;

    uint64_t x = (fb->width - dock_width) / 2;
    uint64_t y = fb->height - dock_height;

    if (y >= 12)
        y -= 12;
    else
        y = 0;

    uint32_t dock = rgb(fb, 13, 39, 32);
    uint32_t accent = rgb(fb, 35, 170, 120);
    uint32_t muted = rgb(fb, 85, 130, 110);

    rectangle(fb, x, y, dock_width, dock_height, dock);

    uint64_t center = fb->width / 2;
    uint64_t spacing = 28;

    for (int i = -2; i <= 2; ++i) {
        int64_t icon_x =
            static_cast<int64_t>(center) + i * spacing - 5;

        if (icon_x < 0)
            continue;

        rectangle(
            fb,
            static_cast<uint64_t>(icon_x),
            y + 15,
            10,
            10,
            i == 0 ? accent : muted
        );
    }
}

static void draw_desktop(limine_framebuffer* fb) {
    uint32_t white = rgb(fb, 226, 240, 230);
    uint32_t muted = rgb(fb, 150, 185, 166);
    uint32_t panel = rgb(fb, 12, 43, 34);
    uint32_t accent = rgb(fb, 42, 180, 125);

    draw_background(fb);
    draw_topbar(fb);

    uint64_t width = fb->width * 60 / 100;
    uint64_t height = fb->height * 35 / 100;

    if (width > 650)
        width = 650;

    if (height > 250)
        height = 250;

    uint64_t x = (fb->width - width) / 2;
    uint64_t y = (fb->height - height) / 2;

    rectangle(fb, x, y, width, height, panel);
    rectangle(fb, x, y, width, 3, accent);

    draw_text(fb, x + 28, y + 38,
              "WELCOME TO", muted, 2);

    draw_text(fb, x + 28, y + 75,
              "UNIVERSEOS", white, 3);

    draw_text(fb, x + 28, y + 130,
              "GENESIS 03", accent, 2);

    draw_text(fb, x + 28, y + 185,
              "SYSTEM INITIALIZED", muted, 1);

    draw_dock(fb);
}

// --------------------------------------------------
// MOUSE CURSOR
// --------------------------------------------------

static void draw_cursor(
    limine_framebuffer* fb,
    int x,
    int y
) {
    uint32_t white = rgb(fb, 245, 250, 245);
    uint32_t dark = rgb(fb, 5, 22, 19);

    for (int i = 0; i < 12; ++i) {
        pixel(fb, x, y + i, white);
        pixel(fb, x + 1, y + i, dark);
    }

    for (int i = 0; i < 8; ++i) {
        pixel(fb, x + i, y + i, white);
        pixel(fb, x + i, y + i + 1, dark);
    }
}

} // namespace

// --------------------------------------------------
// KERNEL ENTRY
// --------------------------------------------------

extern "C" [[noreturn]] void kernel_main() {
    serial_init();

    print("\n");
    print("UNIVERSEOS GENESIS 0.3\n");
    print("Initializing kernel...\n");

    if (!LIMINE_BASE_REVISION_SUPPORTED(base_revision)) {
        print("ERROR: Unsupported Limine revision.\n");

        while (true)
            arch_halt();
    }

    if (!framebuffer_request.response ||
        framebuffer_request.response->framebuffer_count == 0) {

        print("ERROR: No framebuffer available.\n");

        while (true)
            arch_halt();
    }

    limine_framebuffer* fb =
        framebuffer_request.response->framebuffers[0];

    if (!fb ||
        fb->memory_model != LIMINE_FRAMEBUFFER_RGB ||
        fb->bpp != 32 ||
        fb->width == 0 ||
        fb->height == 0 ||
        fb->pitch < fb->width * 4) {

        print("ERROR: Unsupported framebuffer format.\n");

        while (true)
            arch_halt();
    }

    print("Framebuffer initialized.\n");
    print("Rendering Genesis 0.3 desktop...\n");

    draw_desktop(fb);

    // Initialize input devices.
    UniverseInput::State input{};

    input.mouse_x = static_cast<int>(fb->width / 2);
    input.mouse_y = static_cast<int>(fb->height / 2);

    if (UniverseInput::initialize(input)) {
        print("PS/2 controller initialized.\n");
    } else {
        print("PS/2 controller unavailable.\n");
    }

    if (input.keyboard_available)
        print("Keyboard initialized.\n");

    if (input.mouse_available)
        print("Mouse initialized.\n");
    else
        print("Mouse unavailable.\n");

    print("Genesis 0.3 input loop running.\n");

    draw_cursor(fb, input.mouse_x, input.mouse_y);

    // Main input loop.
    while (true) {
        UniverseInput::poll(input);

        // Keep cursor inside framebuffer.
        if (input.mouse_x < 0)
            input.mouse_x = 0;

        if (input.mouse_y < 0)
            input.mouse_y = 0;

        if (input.mouse_x >= static_cast<int>(fb->width))
            input.mouse_x = static_cast<int>(fb->width) - 1;

        if (input.mouse_y >= static_cast<int>(fb->height))
            input.mouse_y = static_cast<int>(fb->height) - 1;

        // Send typed characters to serial output.
        if (input.key) {
            outb(0x3F8, static_cast<uint8_t>(input.key));
        }

        // Redraw only when the mouse moves.
        if (input.mouse_moved) {
            draw_desktop(fb);
            draw_cursor(fb, input.mouse_x, input.mouse_y);
        }

        asm volatile("pause");
    }
}
