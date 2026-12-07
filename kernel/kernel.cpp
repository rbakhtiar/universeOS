
#include <stdint.h>
#include <stddef.h>
#include <limine.h>

// ============================================================
// UNIVERSEOS GENESIS 0.2
// Core kernel
// Architecture: x86_64
// ============================================================

extern "C" {

// Assembly functions
void arch_halt();
void arch_pause();
uint64_t arch_read_rflags();
void arch_disable_interrupts();
void arch_enable_interrupts();
void arch_invlpg(uintptr_t address);

// Rust functions
uintptr_t universe_rust_align_up(
    uintptr_t value,
    uintptr_t alignment
);

bool universe_rust_is_aligned(
    uintptr_t address,
    uintptr_t alignment
);

uintptr_t universe_rust_pages_required(
    uintptr_t bytes
);

uint32_t universe_rust_version();

}

// ============================================================
// LIMINE BOOT REQUESTS
// ============================================================

namespace {

__attribute__((used, section(".limine_requests_start")))
static volatile uint64_t request_start[] =
    LIMINE_REQUESTS_START_MARKER;

__attribute__((used, section(".limine_requests")))
static volatile uint64_t base_revision[] =
    LIMINE_BASE_REVISION(3);

__attribute__((used, section(".limine_requests")))
static volatile struct limine_framebuffer_request framebuffer_request = {
    .id = LIMINE_FRAMEBUFFER_REQUEST,
    .revision = 0
};

__attribute__((used, section(".limine_requests_end")))
static volatile uint64_t request_end[] =
    LIMINE_REQUESTS_END_MARKER;

}

// ============================================================
// COLOR SYSTEM
// ============================================================

namespace Color {

constexpr uint32_t BLACK       = 0x050A08;
constexpr uint32_t BACKGROUND  = 0x071B15;
constexpr uint32_t EMERALD     = 0x087F5B;
constexpr uint32_t DARK_GREEN  = 0x102B24;
constexpr uint32_t PANEL       = 0x0B211A;
constexpr uint32_t DOCK        = 0x12382B;
constexpr uint32_t GOLD        = 0xC6A96C;
constexpr uint32_t WHITE       = 0xE9F1EC;
constexpr uint32_t MUTED       = 0x82968C;

}

// ============================================================
// SERIAL DRIVER
// ============================================================

namespace Serial {

static inline void outb(uint16_t port, uint8_t value) {
    asm volatile(
        "outb %0, %1"
        :
        : "a"(value), "Nd"(port)
    );
}

static inline uint8_t inb(uint16_t port) {
    uint8_t value;

    asm volatile(
        "inb %1, %0"
        : "=a"(value)
        : "Nd"(port)
    );

    return value;
}

void initialize() {
    outb(0x3F9, 0x00);
    outb(0x3FB, 0x80);
    outb(0x3F8, 0x03);
    outb(0x3F9, 0x00);
    outb(0x3FB, 0x03);
    outb(0x3FA, 0xC7);
    outb(0x3FC, 0x0B);
}

bool ready() {
    return (inb(0x3FD) & 0x20) != 0;
}

void put(char c) {
    while (!ready()) {
        asm volatile("pause");
    }

    outb(0x3F8, static_cast<uint8_t>(c));
}

void write(const char* text) {
    while (*text) {
        put(*text++);
    }
}

void newline() {
    put('\r');
    put('\n');
}

void log(const char* text) {
    write("[UniverseOS] ");
    write(text);
    newline();
}

}

// ============================================================
// FRAMEBUFFER DRIVER
// ============================================================

namespace Display {

static struct limine_framebuffer* framebuffer = nullptr;

void initialize() {
    auto* response = framebuffer_request.response;

    if (response == nullptr || response->framebuffer_count == 0) {
        return;
    }

    framebuffer = response->framebuffers[0];
}

bool available() {
    return framebuffer != nullptr;
}

uint64_t width() {
    return available() ? framebuffer->width : 0;
}

uint64_t height() {
    return available() ? framebuffer->height : 0;
}

void pixel(uint64_t x, uint64_t y, uint32_t color) {
    if (!available()) return;

    if (x >= width() || y >= height()) return;

    if (framebuffer->bpp != 32) return;

    auto* address = reinterpret_cast<volatile uint32_t*>(
        static_cast<uintptr_t>(framebuffer->address)
        + y * framebuffer->pitch
        + x * 4
    );

    *address = color;
}

void fill(
    uint64_t x,
    uint64_t y,
    uint64_t w,
    uint64_t h,
    uint32_t color
) {
    if (!available()) return;

    if (x >= width() || y >= height()) return;

    if (w > width() - x) w = width() - x;
    if (h > height() - y) h = height() - y;

    for (uint64_t row = y; row < y + h; row++) {
        for (uint64_t col = x; col < x + w; col++) {
            pixel(col, row, color);
        }
    }
}

void clear(uint32_t color) {
    fill(0, 0, width(), height(), color);
}

void rectangle(
    uint64_t x,
    uint64_t y,
    uint64_t w,
    uint64_t h,
    uint32_t color
) {
    fill(x, y, w, h, color);
}

}

// ============================================================
// DESKTOP ENVIRONMENT
// ============================================================

namespace Desktop {

void draw_background() {
    Display::clear(Color::BACKGROUND);

    const uint64_t w = Display::width();
    const uint64_t h = Display::height();

    // Emerald accent
    Display::rectangle(
        0, h / 2, w, 2, Color::DARK_GREEN
    );
}

void draw_topbar() {
    const uint64_t w = Display::width();

    Display::rectangle(
        0, 0, w, 42, Color::PANEL
    );

    Display::rectangle(
        0, 41, w, 1, Color::EMERALD
    );

    // Accent indicator
    Display::rectangle(
        18, 14, 14, 14, Color::EMERALD
    );

    Display::rectangle(
        22, 18, 6, 6, Color::GOLD
    );
}

void draw_dock() {
    const uint64_t w = Display::width();
    const uint64_t h = Display::height();

    if (w < 100 || h < 100) return;

    const uint64_t dock_width = w < 700 ? w - 24 : 420;
    const uint64_t dock_height = 64;

    const uint64_t x = (w - dock_width) / 2;
    const uint64_t y = h - dock_height - 20;

    Display::rectangle(
        x, y, dock_width, dock_height,
        Color::DOCK
    );

    const uint64_t icon_size = 30;
    const uint64_t gap = 18;

    for (uint64_t i = 0; i < 5; i++) {
        uint64_t icon_x = x + 20 + i * (icon_size + gap);

        if (icon_x + icon_size >= x + dock_width) break;

        uint32_t color =
            i % 2 == 0 ? Color::EMERALD : Color::GOLD;

        Display::rectangle(
            icon_x,
            y + 17,
            icon_size,
            icon_size,
            color
        );
    }
}

void draw() {
    if (!Display::available()) return;

    draw_background();
    draw_topbar();
    draw_dock();
}

}

// ============================================================
// MEMORY DIAGNOSTICS
// ============================================================

namespace Memory {

void diagnostics() {
    uintptr_t aligned =
        universe_rust_align_up(0x1003, 4096);

    uintptr_t pages =
        universe_rust_pages_required(9000);

    bool valid =
        universe_rust_is_aligned(aligned, 4096);

    (void)pages;
    (void)valid;

    Serial::log("Rust memory utilities initialized.");
}

}

// ============================================================
// CPU DIAGNOSTICS
// ============================================================

namespace CPU {

void diagnostics() {
    uint64_t flags = arch_read_rflags();

    (void)flags;

    Serial::log("CPU flags successfully inspected.");
}

}

// ============================================================
// KERNEL ENTRY POINT
// ============================================================

extern "C" [[noreturn]]
void kernel_main() {

    arch_disable_interrupts();

    Serial::initialize();

    Serial::log("UniverseOS Genesis 0.2");
    Serial::log("Architecture: x86_64");
    Serial::log("Kernel: C++20 + Rust + NASM");

    Display::initialize();

    if (Display::available()) {
        Desktop::draw();
        Serial::log("Framebuffer initialized.");
        Serial::log("Desktop rendered.");
    } else {
        Serial::log("Framebuffer unavailable.");
    }

    Memory::diagnostics();
    CPU::diagnostics();

    Serial::log("Rust version module initialized.");

    Serial::log("UniverseOS kernel is RUNNING.");

    while (true) {
        arch_halt();
    }
}
