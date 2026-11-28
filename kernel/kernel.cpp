
#include <stdint.h>
#include <limine.h>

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

static uint32_t channel(
    uint8_t value,
    uint8_t size,
    uint8_t shift
) {
    if (size == 0) return 0;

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

static void rectangle(
    limine_framebuffer* fb,
    uint64_t x,
    uint64_t y,
    uint64_t width,
    uint64_t height,
    uint32_t color
) {
    volatile uint32_t* pixels =
        static_cast<volatile uint32_t*>(fb->address);

    uint64_t pitch = fb->pitch / 4;

    if (x >= fb->width || y >= fb->height) return;

    if (width > fb->width - x) width = fb->width - x;
    if (height > fb->height - y) height = fb->height - y;

    for (uint64_t row = y; row < y + height; row++) {
        for (uint64_t col = x; col < x + width; col++) {
            pixels[row * pitch + col] = color;
        }
    }
}

static void draw_desktop(limine_framebuffer* fb) {
    uint32_t background = rgb(fb, 8, 26, 21);
    uint32_t panel = rgb(fb, 15, 48, 40);
    uint32_t accent = rgb(fb, 30, 150, 112);

    rectangle(fb, 0, 0, fb->width, fb->height, background);

    uint64_t panel_width = fb->width * 60 / 100;
    uint64_t panel_height = fb->height * 55 / 100;

    uint64_t x = (fb->width - panel_width) / 2;
    uint64_t y = (fb->height - panel_height) / 2;

    rectangle(fb, x, y, panel_width, panel_height, panel);
    rectangle(fb, x, y, panel_width, 5, accent);
}

}

extern "C" [[noreturn]] void kernel_main() {
    serial_init();

    print("\n");
    print("universeOS Genesis 0.1\n");
    print("Initializing kernel...\n");

    if (!LIMINE_BASE_REVISION_SUPPORTED(base_revision)) {
        print("ERROR: Unsupported Limine revision.\n");
        while (true) arch_halt();
    }

    if (!framebuffer_request.response ||
        framebuffer_request.response->framebuffer_count == 0) {
        print("ERROR: No framebuffer available.\n");
        while (true) arch_halt();
    }

    limine_framebuffer* fb =
        framebuffer_request.response->framebuffers[0];

    if (!fb || fb->memory_model != LIMINE_FRAMEBUFFER_RGB ||
        fb->bpp != 32) {
        print("ERROR: Unsupported framebuffer format.\n");
        while (true) arch_halt();
    }

    print("Framebuffer initialized.\n");
    print("Drawing universeOS desktop...\n");

    draw_desktop(fb);

    print("Genesis 0.1 running.\n");

    while (true) {
        arch_halt();
    }
}
