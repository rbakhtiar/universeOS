
#include <stdint.h>
#include <stddef.h>
#include <limine.h>

extern "C" uint64_t universe_hash64(const char *text);

__attribute__((used, section(".limine_requests")))
static volatile uint64_t base_revision[] =
    LIMINE_BASE_REVISION(6);

__attribute__((used, section(".limine_requests")))
static volatile struct limine_framebuffer_request fb_request = {
    .id = LIMINE_FRAMEBUFFER_REQUEST_ID,
    .revision = 0
};

__attribute__((used, section(".limine_requests_start")))
static volatile uint64_t request_start[] =
    LIMINE_REQUESTS_START_MARKER;

__attribute__((used, section(".limine_requests_end")))
static volatile uint64_t request_end[] =
    LIMINE_REQUESTS_END_MARKER;

static constexpr uint8_t FONT[40][7] = {
    {14,17,17,31,17,17,17},
    {30,17,17,30,17,17,30},
    {14,17,16,16,16,17,14},
    {30,17,17,17,17,17,30},
    {31,16,16,30,16,16,31},
    {31,16,16,30,16,16,16},
    {14,17,16,23,17,17,15},
    {17,17,17,31,17,17,17},
    {14,4,4,4,4,4,14},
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
    {14,17,17,15,1,1,14},

    {0,0,0,31,0,0,0},
    {0,4,4,0,4,4,0},
    {1,2,2,4,8,8,16},
    {0,0,0,0,0,12,12}
};

static const uint8_t BLANK[7] = {};

static const uint8_t* glyph(char c) {
    if (c >= 'a' && c <= 'z') c -= 32;

    if (c >= 'A' && c <= 'Z')
        return FONT[c - 'A'];

    if (c >= '0' && c <= '9')
        return FONT[26 + c - '0'];

    if (c == '-') return FONT[36];
    if (c == ':') return FONT[37];
    if (c == '/') return FONT[38];
    if (c == '.') return FONT[39];

    return BLANK;
}

static uint32_t channel(
    uint8_t value,
    uint8_t bits,
    uint8_t shift
) {
    if (bits == 0) return 0;

    uint64_t maximum = ((uint64_t)1 << bits) - 1;

    return (uint32_t)(
        ((uint64_t)value * maximum / 255) << shift
    );
}

static uint32_t rgb(
    struct limine_framebuffer *fb,
    uint8_t r,
    uint8_t g,
    uint8_t b
) {
    return channel(r, fb->red_mask_size, fb->red_mask_shift)
        | channel(g, fb->green_mask_size, fb->green_mask_shift)
        | channel(b, fb->blue_mask_size, fb->blue_mask_shift);
}

static void pixel(
    struct limine_framebuffer *fb,
    uint64_t x,
    uint64_t y,
    uint32_t color
) {
    if (x >= fb->width || y >= fb->height)
        return;

    uint32_t *buffer =
        (uint32_t *)fb->address;

    uint64_t stride = fb->pitch / 4;

    buffer[y * stride + x] = color;
}

static void rect(
    struct limine_framebuffer *fb,
    uint64_t x,
    uint64_t y,
    uint64_t w,
    uint64_t h,
    uint32_t color
) {
    if (x >= fb->width || y >= fb->height)
        return;

    uint64_t x_end = x + w;
    uint64_t y_end = y + h;

    if (x_end > fb->width) x_end = fb->width;
    if (y_end > fb->height) y_end = fb->height;

    for (uint64_t py = y; py < y_end; py++) {
        for (uint64_t px = x; px < x_end; px++) {
            pixel(fb, px, py, color);
        }
    }
}

static void text(
    struct limine_framebuffer *fb,
    uint64_t x,
    uint64_t y,
    const char *value,
    uint32_t color,
    uint32_t scale
) {
    uint64_t start_x = x;

    while (*value) {
        char c = *value++;

        if (c == ' ') {
            x += 6 * scale;
            continue;
        }

        if (c == '\n') {
            x = start_x;
            y += 9 * scale;
            continue;
        }

        const uint8_t *g = glyph(c);

        for (uint32_t row = 0; row < 7; row++) {
            for (uint32_t col = 0; col < 5; col++) {
                if (g[row] & (1 << (4 - col))) {
                    rect(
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

        x += 6 * scale;
    }
}

static void background(struct limine_framebuffer *fb) {
    for (uint64_t y = 0; y < fb->height; y++) {
        uint8_t green = 14 + (uint8_t)(y * 14 / fb->height);

        uint32_t color = rgb(fb, 3, green, 13);

        for (uint64_t x = 0; x < fb->width; x++) {
            pixel(fb, x, y, color);
        }
    }
}

static void render(struct limine_framebuffer *fb) {
    const uint32_t white = rgb(fb, 235, 246, 240);
    const uint32_t muted = rgb(fb, 135, 172, 151);
    const uint32_t emerald = rgb(fb, 30, 205, 135);
    const uint32_t panel = rgb(fb, 11, 35, 27);
    const uint32_t border = rgb(fb, 30, 75, 53);

    uint64_t margin = fb->width / 12;

    background(fb);

    rect(
        fb,
        margin,
        35,
        fb->width - margin * 2,
        3,
        emerald
    );

    text(
        fb,
        margin,
        70,
        "UNIVERSEOS",
        white,
        2
    );

    text(
        fb,
        margin,
        fb->height / 3,
        "UNIVERSEOS",
        white,
        5
    );

    text(
        fb,
        margin,
        fb->height / 3 + 65,
        "A NEW WORLD FOR COMPUTING",
        muted,
        2
    );

    uint64_t gap = 18;
    uint64_t card_y = fb->height * 65 / 100;
    uint64_t card_h = fb->height / 6;
    uint64_t card_w =
        (fb->width - margin * 2 - gap * 2) / 3;

    const char *labels[3] = {
        "KERNEL", "ARCH", "STATUS"
    };

    const char *values[3] = {
        "READY", "X86-64", "0.1.0"
    };

    for (uint32_t i = 0; i < 3; i++) {
        uint64_t x = margin + i * (card_w + gap);

        rect(
            fb, x, card_y, card_w, card_h,
            panel
        );

        rect(
            fb, x, card_y, card_w, 2,
            border
        );

        text(
            fb, x + 18, card_y + 18,
            labels[i], muted, 2
        );

        text(
            fb, x + 18, card_y + 54,
            values[i], emerald, 2
        );
    }

    text(
        fb,
        margin,
        fb->height - 65,
        "UNIVERSEOS / PRE-ALPHA",
        muted,
        1
    );
}

static void halt() {
    for (;;) {
        asm volatile("hlt" ::: "memory");
    }
}

extern "C" void kmain(void) {
    if (!LIMINE_BASE_REVISION_SUPPORTED(base_revision))
        halt();

    if (universe_hash64("UNIVERSEOS") == 0)
        halt();

    if (
        fb_request.response == nullptr ||
        fb_request.response->framebuffer_count == 0
    ) {
        halt();
    }

    for (
        uint64_t i = 0;
        i < fb_request.response->framebuffer_count;
        i++
    ) {
        struct limine_framebuffer *fb =
            fb_request.response->framebuffers[i];

        if (
            fb->memory_model != LIMINE_FRAMEBUFFER_RGB ||
            fb->bpp != 32
        ) {
            halt();
        }

        render(fb);
    }

    halt();
}
