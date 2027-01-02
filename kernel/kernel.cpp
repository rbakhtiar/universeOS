
#include <stdint.h>
#include <stddef.h>
#include <limine.h>
#include "pmm.hpp"
#include "pci.hpp"
#include "arch/x86_64/cpu.hpp"
#include "arch/x86_64/idt.hpp"
#include "arch/x86_64/vmm.hpp"
#include "mm/heap.hpp"
#include "arch/x86_64/timer.hpp"
#include "arch/x86_64/acpi.hpp"
#include "arch/x86_64/apic.hpp"

// ============================================================
// UNIVERSEOS KERNEL
// Single-file graphical desktop and input subsystem
// ============================================================

#define USED __attribute__((used))
#define SECTION(x) __attribute__((section(x)))

// ---------------- LIMINE REQUESTS ----------------
// Explicit declarations avoid incorrect macro usage.

USED SECTION(".limine_requests_start")
static volatile uint64_t requests_start[4] = {
    0xf6b8f4b39de7d1ae,
    0xfab91a6940fcb9cf,
    0x785c6ed015d3e316,
    0x181e920a7852b9d9
};

USED SECTION(".limine_requests")
static volatile uint64_t base_revision[3] = {
    0xf9562b2d5c95a6c8,
    0x6a7b384944536bdc,
    3
};

USED SECTION(".limine_requests")
static volatile struct limine_framebuffer_request framebuffer_request = {
    .id = LIMINE_FRAMEBUFFER_REQUEST,
    .revision = 0
};

// Request the firmware memory map so the kernel can build its first page-frame allocator.
USED SECTION(".limine_requests")
static volatile struct limine_memmap_request memory_map_request = {
    .id = {
        0xc7b1dd30df4c8b88,
        0x0a82e883a194f07b,
        0x67cf3d9d378a806f,
        0xe304acdfc50c3c62
    },
    .revision = 0
};

// Request the firmware ACPI Root System Description Pointer (RSDP).
USED SECTION(".limine_requests")
static volatile struct limine_module_request wallpaper_module_request = {
    .id = LIMINE_MODULE_REQUEST,
    .revision = 0
};

USED SECTION(".limine_requests")
static volatile struct limine_rsdp_request rsdp_request = {
    .id = {
        0xc7b1dd30df4c8b88,
        0x0a82e883a194f07b,
        0xc5e77b6b397e7b43,
        0x27637845accdcf3c
    },
    .revision = 0
};

USED SECTION(".limine_requests_end")
static volatile uint64_t requests_end[2] = {
    0xadc0e0531bb10d03,
    0x9572709f31764c62
};

// ---------------- HARDWARE I/O ----------------

static inline uint8_t inb(uint16_t port) {
    uint8_t value;
    asm volatile("inb %1, %0" : "=a"(value) : "Nd"(port));
    return value;
}

static inline void outb(uint16_t port, uint8_t value) {
    asm volatile("outb %0, %1" : : "a"(value), "Nd"(port));
}

static inline void cpu_pause() {
    asm volatile("pause");
}

[[noreturn]] static void halt_forever() {
    asm volatile("cli" : : : "memory");
    for (;;) asm volatile("hlt");
}

// ---------------- SERIAL DIAGNOSTICS ----------------
// COM1 output provides a small, machine-readable boot signal for CI and
// low-level debugging. Writes are bounded so a missing UART cannot hang boot.

namespace Serial {

    constexpr uint16_t COM1 = 0x3F8;

    static void initialize() {
        outb(COM1 + 1, 0x00); // Disable UART interrupts.
        outb(COM1 + 3, 0x80); // Enable divisor latch.
        outb(COM1 + 0, 0x03); // 38400 baud divisor.
        outb(COM1 + 1, 0x00);
        outb(COM1 + 3, 0x03); // 8 data bits, no parity, one stop bit.
        outb(COM1 + 2, 0xC7); // Enable and clear FIFO.
        outb(COM1 + 4, 0x0B); // DTR, RTS and OUT2.
    }

    static void put(char value) {
        for (uint32_t attempt = 0; attempt < 100000; ++attempt) {
            if (inb(COM1 + 5) & 0x20) {
                outb(COM1, static_cast<uint8_t>(value));
                return;
            }
            cpu_pause();
        }
    }

    static void print(const char* message) {
        if (!message)
            return;

        for (size_t i = 0; message[i]; ++i)
            put(message[i]);
    }

    static void print_u64(uint64_t value) {
        char digits[21];
        size_t count = 0;
        do {
            digits[count++] = static_cast<char>('0' + (value % 10));
            value /= 10;
        } while (value != 0 && count < sizeof(digits));
        while (count > 0)
            put(digits[--count]);
    }
}

static void report_pci_device(const PCI::Device& device) {
    if (!PCI::is_virtio_block(device))
        return;
    Serial::print("UNIVERSEOS: VirtIO block PCI function found bus=");
    Serial::print_u64(device.bus);
    Serial::print(" slot=");
    Serial::print_u64(device.slot);
    Serial::print(" function=");
    Serial::print_u64(device.function);
    Serial::print(" device_id=");
    Serial::print_u64(device.device_id);
    Serial::print("\n");
}

extern "C" [[noreturn]] void interrupt_exception_handler(uint64_t vector, uint64_t error) {
    Serial::print("UNIVERSEOS: FATAL CPU EXCEPTION vector=");
    Serial::print_u64(vector);
    Serial::print(" error=");
    Serial::print_u64(error);
    Serial::print("\n");
    for (;;) { asm volatile("cli; hlt"); }
}

// ---------------- COLOR PALETTE ----------------

namespace Color {
    constexpr uint32_t BACKGROUND = 0x0A101B;
    constexpr uint32_t PANEL      = 0x121C2B;
    constexpr uint32_t WINDOW     = 0x111B29;
    constexpr uint32_t TITLEBAR   = 0x1C2B3D;
    constexpr uint32_t WHITE      = 0xEEF1F6;
    constexpr uint32_t MUTED      = 0x98A4B5;
    constexpr uint32_t GOLD       = 0xD6B36A;
    constexpr uint32_t RED        = 0xB85F63;
    constexpr uint32_t INPUT      = 0x0A121E;
    constexpr uint32_t SHADOW     = 0x050910;
}

// ---------------- GRAPHICS ----------------

namespace Graphics {

    static limine_framebuffer* fb = nullptr;
    static uint64_t width = 0;
    static uint64_t height = 0;
    static uint64_t pitch = 0;

    static bool initialize() {
        if (!framebuffer_request.response)
            return false;

        if (!framebuffer_request.response->framebuffer_count)
            return false;

        fb = framebuffer_request.response->framebuffers[0];

        if (!fb || !fb->address || fb->bpp != 32)
            return false;

        if (fb->width == 0 || fb->height == 0 ||
            fb->width > 0x7FFFFFFFULL ||
            fb->height > 0x7FFFFFFFULL ||
            fb->pitch < fb->width * sizeof(uint32_t) ||
            (fb->pitch % sizeof(uint32_t)) != 0)
            return false;

        const auto valid_channel = [](uint8_t bits, uint8_t shift) {
            return bits > 0 && bits <= 8 && shift < 32 &&
                   static_cast<uint16_t>(bits) + shift <= 32;
        };
        if (!valid_channel(fb->red_mask_size, fb->red_mask_shift) ||
            !valid_channel(fb->green_mask_size, fb->green_mask_shift) ||
            !valid_channel(fb->blue_mask_size, fb->blue_mask_shift))
            return false;

        const auto channel_mask = [](uint8_t bits, uint8_t shift) {
            return ((1U << bits) - 1U) << shift;
        };
        const uint32_t red_mask =
            channel_mask(fb->red_mask_size, fb->red_mask_shift);
        const uint32_t green_mask =
            channel_mask(fb->green_mask_size, fb->green_mask_shift);
        const uint32_t blue_mask =
            channel_mask(fb->blue_mask_size, fb->blue_mask_shift);
        if ((red_mask & green_mask) != 0 ||
            (red_mask & blue_mask) != 0 ||
            (green_mask & blue_mask) != 0)
            return false;

        width = fb->width;
        height = fb->height;
        pitch = fb->pitch;

        return true;
    }

    // Convert canonical 0xRRGGBB colors to the channel layout supplied by
    // Limine. The decoder keeps save-under buffers in the same canonical
    // format, so cursor and window restores remain correct on RGB or BGR.
    static uint32_t pack_channel(uint8_t value, uint8_t bits, uint8_t shift) {
        if (bits == 8)
            return static_cast<uint32_t>(value) << shift;

        const uint32_t maximum = (1U << bits) - 1U;
        const uint32_t scaled = static_cast<uint32_t>(
            (static_cast<uint64_t>(value) * maximum + 127U) / 255U
        );
        return scaled << shift;
    }

    static uint8_t unpack_channel(uint32_t value, uint8_t bits, uint8_t shift) {
        if (bits == 8)
            return static_cast<uint8_t>((value >> shift) & 0xFFU);

        const uint32_t maximum = (1U << bits) - 1U;
        const uint32_t channel = (value >> shift) & maximum;
        return static_cast<uint8_t>(
            (static_cast<uint64_t>(channel) * 255U + maximum / 2U) / maximum
        );
    }

    static uint32_t native_color(uint32_t color) {
        return pack_channel((color >> 16) & 0xFF,
                            fb->red_mask_size, fb->red_mask_shift) |
               pack_channel((color >> 8) & 0xFF,
                            fb->green_mask_size, fb->green_mask_shift) |
               pack_channel(color & 0xFF,
                            fb->blue_mask_size, fb->blue_mask_shift);
    }

    static uint32_t canonical_color(uint32_t color) {
        const uint32_t red = unpack_channel(
            color, fb->red_mask_size, fb->red_mask_shift
        );
        const uint32_t green = unpack_channel(
            color, fb->green_mask_size, fb->green_mask_shift
        );
        const uint32_t blue = unpack_channel(
            color, fb->blue_mask_size, fb->blue_mask_shift
        );
        return (red << 16) | (green << 8) | blue;
    }

    static void pixel(int x, int y, uint32_t color) {
        if (!fb || x < 0 || y < 0)
            return;

        if ((uint64_t)x >= width || (uint64_t)y >= height)
            return;

        volatile uint32_t* buffer =
            static_cast<volatile uint32_t*>(fb->address);

        buffer[(uint64_t)y * (pitch / 4) + (uint64_t)x] =
            native_color(color);
    }

    static void rect(int x, int y, int w, int h, uint32_t color) {
        if (!fb || w <= 0 || h <= 0)
            return;

        // Widen before adding so hostile or malformed geometry cannot
        // overflow signed int and turn a clipped rectangle into a huge draw.
        const int64_t left = x;
        const int64_t top = y;
        const int64_t right = left + static_cast<int64_t>(w);
        const int64_t bottom = top + static_cast<int64_t>(h);

        const int64_t x1 = left < 0 ? 0 : left;
        const int64_t y1 = top < 0 ? 0 : top;
        const int64_t x2 = right > static_cast<int64_t>(width)
            ? static_cast<int64_t>(width) : right;
        const int64_t y2 = bottom > static_cast<int64_t>(height)
            ? static_cast<int64_t>(height) : bottom;

        if (x1 >= x2 || y1 >= y2)
            return;

        volatile uint32_t* buffer =
            static_cast<volatile uint32_t*>(fb->address);
        const uint32_t native = native_color(color);
        const uint64_t stride = pitch / sizeof(uint32_t);

        // Convert the color once per rectangle and write contiguous scanline
        // spans directly, avoiding a per-pixel conversion and bounds check.
        for (int64_t py = y1; py < y2; ++py) {
            volatile uint32_t* row =
                buffer + static_cast<uint64_t>(py) * stride +
                static_cast<uint64_t>(x1);
            for (int64_t px = x1; px < x2; ++px)
                *row++ = native;
        }
    }

    static uint32_t read_pixel(int x, int y) {
        if (!fb || x < 0 || y < 0 ||
            (uint64_t)x >= width || (uint64_t)y >= height)
            return 0;

        volatile const uint32_t* buffer =
            static_cast<volatile const uint32_t*>(fb->address);

        return canonical_color(
            buffer[(uint64_t)y * (pitch / 4) + (uint64_t)x]
        );
    }

    static void gradient_v(
        int x, int y, int w, int h,
        uint32_t top, uint32_t bottom
    ) {
        if (w <= 0 || h <= 0)
            return;

        for (int row = 0; row < h; ++row) {
            uint32_t color = top;

            if (h > 1) {
                uint32_t r = (((top >> 16) & 0xFF) * (h - 1 - row) +
                              ((bottom >> 16) & 0xFF) * row) / (h - 1);
                uint32_t g = (((top >> 8) & 0xFF) * (h - 1 - row) +
                              ((bottom >> 8) & 0xFF) * row) / (h - 1);
                uint32_t b = ((top & 0xFF) * (h - 1 - row) +
                              (bottom & 0xFF) * row) / (h - 1);
                color = (r << 16) | (g << 8) | b;
            }

            rect(x, y + row, w, 1, color);
        }
    }

    static void outline(int x, int y, int w, int h, uint32_t color) {
        rect(x, y, w, 1, color);
        rect(x, y + h - 1, w, 1, color);
        rect(x, y, 1, h, color);
        rect(x + w - 1, y, 1, h, color);
    }

    // ---------------- BITMAP FONT ----------------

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
            {0x3F,0x40,0x38,0x40,0x3F},
            {0x63,0x14,0x08,0x14,0x63},
            {0x07,0x08,0x70,0x08,0x07},
            {0x61,0x51,0x49,0x45,0x43}
        };

        // Dedicated lowercase glyphs improve readability and create a
        // clear hierarchy between titles and sentence-case interface copy.
        static const uint8_t lowercase[26][5] = {
            {0x00,0x38,0x44,0x44,0x7C}, {0x7F,0x48,0x44,0x44,0x38},
            {0x38,0x44,0x44,0x44,0x28}, {0x38,0x44,0x44,0x48,0x7F},
            {0x38,0x54,0x54,0x54,0x18}, {0x08,0x7E,0x09,0x01,0x02},
            {0x0C,0x52,0x52,0x52,0x3E}, {0x7F,0x08,0x04,0x04,0x78},
            {0x00,0x44,0x7D,0x40,0x00}, {0x20,0x40,0x44,0x3D,0x00},
            {0x7F,0x10,0x28,0x44,0x00}, {0x00,0x41,0x7F,0x40,0x00},
            {0x7C,0x04,0x18,0x04,0x78}, {0x7C,0x08,0x04,0x04,0x78},
            {0x38,0x44,0x44,0x44,0x38}, {0x7C,0x14,0x14,0x14,0x08},
            {0x08,0x14,0x14,0x18,0x7C}, {0x7C,0x08,0x04,0x04,0x08},
            {0x48,0x54,0x54,0x54,0x20}, {0x04,0x3F,0x44,0x40,0x20},
            {0x3C,0x40,0x40,0x20,0x7C}, {0x1C,0x20,0x40,0x20,0x1C},
            {0x3C,0x40,0x30,0x40,0x3C}, {0x44,0x28,0x10,0x28,0x44},
            {0x0C,0x50,0x50,0x50,0x3C}, {0x44,0x64,0x54,0x4C,0x44}
        };

        static const uint8_t numbers[10][5] = {
            {0x3E,0x45,0x49,0x51,0x3E},
            {0x00,0x21,0x7F,0x01,0x00},
            {0x23,0x45,0x49,0x51,0x21},
            {0x42,0x41,0x51,0x69,0x46},
            {0x0C,0x14,0x24,0x7F,0x04},
            {0x72,0x51,0x51,0x51,0x4E},
            {0x1E,0x29,0x49,0x49,0x06},
            {0x40,0x47,0x48,0x50,0x60},
            {0x36,0x49,0x49,0x49,0x36},
            {0x30,0x49,0x49,0x4A,0x3C}
        };

        static const uint8_t dot[5] = {0,0x60,0x60,0,0};
        static const uint8_t colon[5] = {0,0x36,0x36,0,0};
        static const uint8_t dash[5] = {0x08,0x08,0x08,0x08,0x08};
        static const uint8_t question[5] = {0x02,0x01,0x51,0x09,0x06};
        static const uint8_t exclamation[5] = {0,0,0x5F,0,0};
        static const uint8_t slash[5] = {0x20,0x10,0x08,0x04,0x02};
        static const uint8_t comma[5] = {0,0x40,0x60,0,0};
        static const uint8_t apostrophe[5] = {0,0x03,0x07,0,0};
        static const uint8_t underscore[5] = {0x40,0x40,0x40,0x40,0x40};
        static const uint8_t left_paren[5] = {0,0x1C,0x22,0x41,0};
        static const uint8_t right_paren[5] = {0,0x41,0x22,0x1C,0};
        static const uint8_t plus[5] = {0x08,0x08,0x3E,0x08,0x08};
        static const uint8_t equals[5] = {0x14,0x14,0x14,0x14,0x14};
        static const uint8_t greater[5] = {0x41,0x22,0x14,0x08,0};
        static const uint8_t less[5] = {0,0x08,0x14,0x22,0x41};

        if (c >= 'a' && c <= 'z')
            return lowercase[c - 'a'];

        if (c >= 'A' && c <= 'Z')
            return letters[c - 'A'];

        if (c >= '0' && c <= '9')
            return numbers[c - '0'];

        switch (c) {
            case '.': return dot;
            case ':': return colon;
            case '-': return dash;
            case '?': return question;
            case '!': return exclamation;
            case '/': return slash;
            case ',': return comma;
            case '\'': return apostrophe;
            case '_': return underscore;
            case '(': return left_paren;
            case ')': return right_paren;
            case '+': return plus;
            case '=': return equals;
            case '>': return greater;
            case '<': return less;
            default: return blank;
        }
    }

    static void character(int x, int y, char c,
                          uint32_t color, int scale = 1) {
        const uint8_t* data = glyph(c);

        for (int col = 0; col < 5; col++) {
            for (int row = 0; row < 7; row++) {
                // Glyph bit zero is the top scanline at every size.
                // Reversing the bit order for large text made the clock
                // digits appear vertically upside down.
                if (data[col] & (1 << row))
                    rect(x + col * scale, y + row * scale,
                         scale, scale, color);
            }
        }
    }

    // Clock text uses a dedicated vertical scanline path. The clock panel's
    // enlarged digits are drawn bottom-up in the framebuffer font convention,
    // then placed top-down on screen so the date and time stay upright.
    static void clock_character(int x, int y, char c,
                                uint32_t color, int scale = 1) {
        const uint8_t* data = glyph(c);
        for (int col = 0; col < 5; ++col) {
            for (int row = 0; row < 7; ++row) {
                if (data[col] & (1U << (6 - row)))
                    rect(x + col * scale, y + row * scale,
                         scale, scale, color);
            }
        }
    }

    static void clock_text(int x, int y, const char* value,
                           uint32_t color, int scale = 1) {
        if (!value) return;
        for (size_t i = 0; value[i]; ++i) {
            clock_character(x, y, value[i], color, scale);
            x += 6 * scale;
        }
    }

    static void text(int x, int y, const char* value,
                     uint32_t color, int scale = 1) {
        if (!value)
            return;

        int start_x = x;

        for (size_t i = 0; value[i]; i++) {
            if (value[i] == '\n') {
                y += 10 * scale;
                x = start_x;
            } else {
                character(x, y, value[i], color, scale);
                x += 6 * scale;
            }
        }
    }

    // Draw crisp bitmap text with a restrained offset shadow for contrast.
    static void text_shadow(int x, int y, const char* value,
                            uint32_t color, int scale = 1) {
        text(x + 1, y + 2, value, 0x050A12, scale);
        text(x, y, value, color, scale);
    }

    static int text_width(const char* value, int scale = 1) {
        int current = 0;
        int longest = 0;
        if (!value || scale < 1) return 0;
        for (size_t i = 0; value[i]; ++i) {
            if (value[i] == '\n') {
                if (current > longest) longest = current;
                current = 0;
            } else {
                current += 6 * scale;
            }
        }
        return current > longest ? current : longest;
    }
}

// ---------------- PS/2 CONTROLLER ----------------

namespace PS2 {

    constexpr uint16_t DATA = 0x60;
    constexpr uint16_t STATUS = 0x64;
    constexpr uint16_t COMMAND = 0x64;

    // Preserve keyboard scancodes encountered while waiting for a mouse ACK.
    // The controller shares its data port between both PS/2 devices.
    constexpr size_t KEYBOARD_QUEUE_SIZE = 32;
    static uint8_t keyboard_queue[KEYBOARD_QUEUE_SIZE]{};
    static size_t keyboard_head = 0;
    static size_t keyboard_tail = 0;
    static size_t keyboard_count = 0;

    static void queue_keyboard_byte(uint8_t value) {
        if (keyboard_count == KEYBOARD_QUEUE_SIZE)
            return; // Bounded queue: drop newest rather than corrupt indices.
        keyboard_queue[keyboard_tail] = value;
        keyboard_tail = (keyboard_tail + 1) % KEYBOARD_QUEUE_SIZE;
        ++keyboard_count;
    }

    static bool pop_keyboard_byte(uint8_t& value) {
        if (keyboard_count == 0)
            return false;
        value = keyboard_queue[keyboard_head];
        keyboard_head = (keyboard_head + 1) % KEYBOARD_QUEUE_SIZE;
        --keyboard_count;
        return true;
    }

    static bool wait_input() {
        for (int i = 0; i < 100000; i++) {
            if (!(inb(STATUS) & 2))
                return true;
            cpu_pause();
        }
        return false;
    }

    static bool command(uint8_t value) {
        if (!wait_input())
            return false;
        outb(COMMAND, value);
        return true;
    }

    // Send one auxiliary-device command, validate its ACK, and retry only
    // when the device explicitly requests a resend.
    static bool mouse_write(uint8_t value) {
        for (int retry = 0; retry < 3; ++retry) {
            if (!wait_input())
                return false;
            outb(COMMAND, 0xD4);

            if (!wait_input())
                return false;
            outb(DATA, value);

            bool resend = false;
            for (int attempt = 0; attempt < 100000; ++attempt) {
                const uint8_t status = inb(STATUS);
                if (!(status & 1)) {
                    cpu_pause();
                    continue;
                }

                const uint8_t response = inb(DATA);
                // Keep keyboard input intact while waiting for the auxiliary
                // device response on the shared controller data port.
                if (!(status & 0x20)) {
                    queue_keyboard_byte(response);
                    continue;
                }

                if (response == 0xFA)
                    return true;
                if (response == 0xFE) {
                    resend = true;
                    break;
                }
                return false;
            }

            if (!resend)
                return false;
        }
        return false;
    }

    static bool initialize_mouse() {
        // Keep the auxiliary port disabled while preparing the device.
        if (!command(0xA7) || !command(0xA8))
            return false;

        return mouse_write(0xF5) && // Disable reporting during setup.
               mouse_write(0xF6) && // Restore standard defaults.
               mouse_write(0xF4);   // Enable data reporting.
    }
}

// ---------------- KEYBOARD ----------------

namespace Keyboard {

    // Track both physical Shift keys independently. Releasing one Shift
    // must not cancel the other while it is still held.
    static bool left_shift = false;
    static bool right_shift = false;
    static bool caps = false;
    static bool extended = false;

    static char translate(uint8_t code) {
        static const char normal[128] = {
            0,27,'1','2','3','4','5','6','7','8','9','0',
            '-','=','\b','\t',
            'q','w','e','r','t','y','u','i','o','p',
            '[',']','\n',0,
            'a','s','d','f','g','h','j','k','l',
            ';','\'','`',0,'\\',
            'z','x','c','v','b','n','m',',','.','/',
            0,'*',0,' '
        };

        static const char shifted[128] = {
            0,27,'!','@','#','$','%','^','&','*','(',')',
            '_','+','\b','\t',
            'Q','W','E','R','T','Y','U','I','O','P',
            '{','}','\n',0,
            'A','S','D','F','G','H','J','K','L',
            ':','"','~',0,'|',
            'Z','X','C','V','B','N','M','<','>','?',
            0,'*',0,' '
        };

        if (code >= 128)
            return 0;

        const bool shift = left_shift || right_shift;
        char c = shift ? shifted[code] : normal[code];

        if (caps && c >= 'a' && c <= 'z')
            c -= 32;
        else if (caps && c >= 'A' && c <= 'Z')
            c += 32;

        return c;
    }

    static char process(uint8_t code) {
        if (code == 0xE0) {
            extended = true;
            return 0;
        }

        if (extended) {
            extended = false;
            return 0;
        }

        bool released = (code & 0x80) != 0;
        uint8_t key = code & 0x7F;

        if (key == 0x2A) {
            left_shift = !released;
            return 0;
        }

        if (key == 0x36) {
            right_shift = !released;
            return 0;
        }

        if (key == 0x3A && !released) {
            caps = !caps;
            return 0;
        }

        if (released)
            return 0;

        if (key == 0x01)
            return 27;

        return translate(key);
    }
}

// ---------------- MOUSE ----------------

namespace Mouse {

    static int x = 0;
    static int y = 0;

    static bool left = false;
    static bool right = false;
    static bool middle = false;
    static bool moved = false;

    static uint8_t packet[3] = {};
    static int index = 0;

    static void initialize_position() {
        x = (int)Graphics::width / 2;
        y = (int)Graphics::height / 2;
    }

    static bool process(uint8_t value) {
        if (index == 0 && !(value & 0x08))
            return false;

        packet[index++] = value;

        if (index < 3)
            return false;

        index = 0;

        uint8_t flags = packet[0];

        // Overflowed PS/2 packets are invalid and must not move the pointer.
        if (flags & 0xC0)
            return false;

        int dx = static_cast<int8_t>(packet[1]);
        int dy = static_cast<int8_t>(packet[2]);

        int old_x = x;
        int old_y = y;
        bool old_left = left;
        bool old_right = right;
        bool old_middle = middle;

        x += dx;
        y -= dy;

        if (x < 0) x = 0;
        if (y < 0) y = 0;

        if (x >= (int)Graphics::width)
            x = (int)Graphics::width - 1;

        if (y >= (int)Graphics::height)
            y = (int)Graphics::height - 1;

        left = (flags & 1) != 0;
        right = (flags & 2) != 0;
        middle = (flags & 4) != 0;

        moved = old_x != x || old_y != y;

        return moved || old_left != left ||
               old_right != right || old_middle != middle;
    }
}

// ---------------- POINTER CURSOR ----------------

namespace Cursor {

    constexpr int WIDTH = 16;
    constexpr int HEIGHT = 20;

    // Crisp arrow pointer: dark outline, warm-white fill and a restrained
    // gold edge. The tip is the hot spot at the upper-left.
    static const char* const shape[HEIGHT] = {
        "B...............",
        "BB..............",
        "BWB.............",
        "BWWB............",
        "BWWWB...........",
        "BWWWWB..........",
        "BWWWWWB.........",
        "BWWWWWWB........",
        "BWWWWWWGB.......",
        "BWWWWWWWWB......",
        "BWWWWWWWWWB.....",
        "BWWWWBBBBBBBB...",
        "BWWB..B.........",
        "BB.BB...........",
        "B...BB..........",
        "....BB..........",
        ".....BB.........",
        "......BB........",
        ".......BB.......",
        "........B......."
    };

    static uint32_t saved[HEIGHT][WIDTH] = {};
    static int saved_x = 0;
    static int saved_y = 0;
    static int saved_width = 0;
    static int saved_height = 0;
    static bool visible = false;

    static void erase() {
        if (!visible)
            return;

        for (int row = 0; row < saved_height; ++row) {
            for (int col = 0; col < saved_width; ++col) {
                Graphics::pixel(saved_x + col, saved_y + row,
                                saved[row][col]);
            }
        }

        visible = false;
    }

    static void draw() {
        if (visible)
            erase();

        saved_x = Mouse::x;
        saved_y = Mouse::y;
        saved_width = 0;
        saved_height = 0;

        for (int row = 0; row < HEIGHT; ++row) {
            int py = saved_y + row;
            if (py < 0 || (uint64_t)py >= Graphics::height)
                continue;

            for (int col = 0; col < WIDTH; ++col) {
                int px = saved_x + col;
                if (px < 0 || (uint64_t)px >= Graphics::width)
                    continue;

                saved[row][col] = Graphics::read_pixel(px, py);
                if (col + 1 > saved_width)
                    saved_width = col + 1;
                if (row + 1 > saved_height)
                    saved_height = row + 1;
            }
        }

        for (int row = 0; row < HEIGHT; ++row) {
            for (int col = 0; col < WIDTH; ++col) {
                uint32_t color = 0;

                switch (shape[row][col]) {
                    case 'B': color = 0x070B12; break;
                    case 'W': color = 0xF4F2EC; break;
                    case 'G': color = Color::GOLD; break;
                    default: continue;
                }

                Graphics::pixel(saved_x + col, saved_y + row, color);
            }
        }

        visible = true;
    }
}

// ---------------- DESKTOP ----------------

namespace Desktop {
    enum class App : uint8_t { Home, Files, Terminal, Clock, Notepad, Settings, Calendar, SystemInfo };
    static App active_app = App::Home;
    static int wx = 0, wy = 0;
    static int WW = 520, WH = 350;
    static constexpr int NORMAL_WW = 520, NORMAL_WH = 350;
    static bool minimized = false, fullscreen = false;
    static bool window_open = true, dragging = false;
    static bool left_was_down = false, input_focused = true;
    static int drag_x = 0, drag_y = 0;
    static char status[64] = "DESKTOP READY";
    static char terminal_input[96] = {};
    static size_t terminal_length = 0;
    static char terminal_output[128] = "TYPE HELP FOR COMMANDS";
    static char note_buffer[768] = {};
    static size_t note_length = 0;
    static char saved_note[768] = {};
    static size_t saved_note_length = 0;
    static int selected_file = 0;
    static bool file_view_open = false;
    static uint64_t last_clock_second = UINT64_MAX;
    static uint8_t wallpaper = 0;
    static bool clock_24_hour = true;
    static bool date_day_first = false;
    static constexpr const char* FILE_NAMES[7] = {
        "README.TXT", "WELCOME.TXT", "SYSTEM.LOG", "NOTES.TXT",
        "AURORA.WALL", "MIDNIGHT.WALL", "EMBER.WALL"
    };
    static constexpr size_t MAX_BOOT_WALLPAPERS = 4;
    static constexpr uint32_t MAX_WALLPAPER_DIMENSION = 256;
    struct BootWallpaper { const uint8_t* data; size_t size; char name[40]; };
    static BootWallpaper boot_wallpapers[MAX_BOOT_WALLPAPERS] = {};
    static size_t boot_wallpaper_count = 0;
    static uint32_t decoded_wallpaper[MAX_WALLPAPER_DIMENSION * MAX_WALLPAPER_DIMENSION];
    static uint32_t decoded_width = 0, decoded_height = 0;
    static bool custom_wallpaper = false;

    static bool ppm_token(const uint8_t* data, size_t size, size_t& pos,
                          char* token, size_t capacity) {
        while (pos < size) {
            if (data[pos] == '#') {
                while (pos < size && data[pos] != '\n') ++pos;
            } else if (data[pos] == ' ' || data[pos] == '\t' ||
                       data[pos] == '\r' || data[pos] == '\n') {
                ++pos;
            } else break;
        }
        if (pos >= size || capacity < 2) return false;
        size_t n = 0;
        while (pos < size && data[pos] != ' ' && data[pos] != '\t' &&
               data[pos] != '\r' && data[pos] != '\n' && data[pos] != '#') {
            if (n + 1 >= capacity) return false;
            token[n++] = static_cast<char>(data[pos++]);
        }
        token[n] = 0;
        return n != 0;
    }

    static bool ppm_number(const uint8_t* data, size_t size, size_t& pos,
                           uint32_t& value) {
        char token[16];
        if (!ppm_token(data,size,pos,token,sizeof(token))) return false;
        uint32_t n = 0;
        for (size_t i=0; token[i]; ++i) {
            if (token[i] < '0' || token[i] > '9') return false;
            const uint32_t digit = static_cast<uint32_t>(token[i]-'0');
            if (n > (65535U-digit)/10U) return false;
            n = n*10U+digit;
        }
        value=n;
        return true;
    }

    static bool decode_wallpaper_ppm(const BootWallpaper& image) {
        if (!image.data || image.size == 0 || image.size > 1024U*1024U)
            return false;
        size_t pos=0; char magic[8]; uint32_t w=0,h=0,maxv=0;
        if(!ppm_token(image.data,image.size,pos,magic,sizeof(magic)) ||
           magic[0]!='P' || magic[1]!='3' || magic[2]!=0 ||
           !ppm_number(image.data,image.size,pos,w) ||
           !ppm_number(image.data,image.size,pos,h) ||
           !ppm_number(image.data,image.size,pos,maxv) ||
           w==0 || h==0 || w>MAX_WALLPAPER_DIMENSION ||
           h>MAX_WALLPAPER_DIMENSION || maxv==0 || maxv>65535)
            return false;
        for(uint32_t y=0;y<h;++y) for(uint32_t x=0;x<w;++x) {
            uint32_t r=0,g=0,b=0;
            if(!ppm_number(image.data,image.size,pos,r) ||
               !ppm_number(image.data,image.size,pos,g) ||
               !ppm_number(image.data,image.size,pos,b) ||
               r>maxv || g>maxv || b>maxv) return false;
            r=(r*255U+maxv/2U)/maxv;
            g=(g*255U+maxv/2U)/maxv;
            b=(b*255U+maxv/2U)/maxv;
            decoded_wallpaper[y*MAX_WALLPAPER_DIMENSION+x]=(r<<16)|(g<<8)|b;
        }
        decoded_width=w; decoded_height=h;
        return true;
    }

    static bool apply_boot_wallpaper(size_t index) {
        if(index>=boot_wallpaper_count || !decode_wallpaper_ppm(boot_wallpapers[index]))
            return false;
        custom_wallpaper=true;
        return true;
    }

    static void initialize_wallpaper_files() {
        boot_wallpaper_count=0;
        auto* response=wallpaper_module_request.response;
        if(response && response->modules) {
            const uint64_t count=response->module_count<MAX_BOOT_WALLPAPERS
                ? response->module_count : MAX_BOOT_WALLPAPERS;
            for(uint64_t i=0;i<count;++i) {
                auto* file=response->modules[i];
                if(!file || !file->address || !file->path || !file->size ||
                   file->size>1024U*1024U) continue;
                const char* path=file->path;
                size_t start=0;
                for(size_t p=0;path[p];++p) if(path[p]=='/') start=p+1;
                size_t n=0;
                while(path[start+n] && n+1<sizeof(boot_wallpapers[0].name)) {
                    boot_wallpapers[boot_wallpaper_count].name[n]=path[start+n]; ++n;
                }
                boot_wallpapers[boot_wallpaper_count].name[n]=0;
                if(n<5 || boot_wallpapers[boot_wallpaper_count].name[n-4]!='.' ||
                   (boot_wallpapers[boot_wallpaper_count].name[n-3]!='p' &&
                    boot_wallpapers[boot_wallpaper_count].name[n-3]!='P') ||
                   (boot_wallpapers[boot_wallpaper_count].name[n-2]!='p' &&
                    boot_wallpapers[boot_wallpaper_count].name[n-2]!='P') ||
                   (boot_wallpapers[boot_wallpaper_count].name[n-1]!='m' &&
                    boot_wallpapers[boot_wallpaper_count].name[n-1]!='M')) continue;
                boot_wallpapers[boot_wallpaper_count].data=
                    static_cast<const uint8_t*>(file->address);
                boot_wallpapers[boot_wallpaper_count].size=static_cast<size_t>(file->size);
                ++boot_wallpaper_count;
            }
        }
        size_t valid_count=0;
        for(size_t i=0;i<boot_wallpaper_count;++i) {
            if(!decode_wallpaper_ppm(boot_wallpapers[i])) continue;
            if(valid_count!=i) boot_wallpapers[valid_count]=boot_wallpapers[i];
            ++valid_count;
        }
        boot_wallpaper_count=valid_count;
        decoded_width=0;
        decoded_height=0;
        Serial::print("UNIVERSEOS: wallpaper modules loaded=");
        Serial::print_u64(boot_wallpaper_count);
        Serial::print("\nUNIVERSEOS: wallpaper images validated=");
        Serial::print_u64(valid_count);
        Serial::print("\n");
    }

    static void set_status(const char* message) {
        size_t i = 0;
        while (message[i] && i < sizeof(status) - 1) {
            status[i] = message[i]; ++i;
        }
        status[i] = 0;
    }
    static bool inside(int px, int py, int x, int y, int w, int h) {
        return px >= x && py >= y && px < x + w && py < y + h;
    }
    static void copy_text(char* dst, size_t cap, const char* src) {
        if (!cap) return;
        size_t i = 0;
        while (src && src[i] && i + 1 < cap) { dst[i] = src[i]; ++i; }
        dst[i] = 0;
    }
    static bool equal_ci(const char* a, const char* b) {
        size_t i = 0;
        while (a[i] && b[i]) {
            char ca = a[i], cb = b[i];
            if (ca >= 'a' && ca <= 'z') ca -= 32;
            if (cb >= 'a' && cb <= 'z') cb -= 32;
            if (ca != cb) return false;
            ++i;
        }
        return a[i] == 0 && b[i] == 0;
    }
    static void number_text(uint64_t value, char* out, size_t cap) {
        if (!cap) return;
        char tmp[24]; size_t n = 0;
        do { tmp[n++] = static_cast<char>('0' + value % 10); value /= 10; }
        while (value && n < sizeof(tmp));
        size_t i = 0;
        while (n && i + 1 < cap) out[i++] = tmp[--n];
        out[i] = 0;
    }
    static uint8_t cmos_read(uint8_t reg) {
        const uint8_t previous = inb(0x70);
        outb(0x70, static_cast<uint8_t>((previous & 0x80) | (reg & 0x7F)));
        return inb(0x71);
    }
    static uint8_t from_bcd(uint8_t value) {
        return static_cast<uint8_t>((value & 0x0F) + ((value >> 4) * 10));
    }
    static void read_clock(char* time_out, size_t time_cap,
                           char* date_out, size_t date_cap,
                           bool use24 = true, bool day_first = false) {
        uint8_t sec=0, min=0, hour=0, day=1, month=1, year=0, status_b=0;
        bool stable = false;
        for (int attempt = 0; attempt < 8; ++attempt) {
            if (cmos_read(0x0A) & 0x80) continue;
            sec=cmos_read(0x00); min=cmos_read(0x02); hour=cmos_read(0x04);
            day=cmos_read(0x07); month=cmos_read(0x08); year=cmos_read(0x09);
            status_b=cmos_read(0x0B);
            if (!(cmos_read(0x0A) & 0x80)) { stable=true; break; }
        }
        if (!stable) {
            copy_text(time_out,time_cap,"RTC BUSY");
            copy_text(date_out,date_cap,"DATE UNAVAILABLE");
            return;
        }
        const bool binary = (status_b & 0x04) != 0;
        const bool mode24 = (status_b & 0x02) != 0;
        const bool pm = (hour & 0x80) != 0;
        hour &= 0x7F;
        if (!binary) {
            sec=from_bcd(sec); min=from_bcd(min); hour=from_bcd(hour);
            day=from_bcd(day); month=from_bcd(month); year=from_bcd(year);
        }
        if (!mode24) {
            if (hour == 12) hour = 0;
            if (pm) hour = static_cast<uint8_t>(hour + 12);
        }
        const uint8_t hour24 = hour;
        if (!use24) {
            const bool is_pm = hour24 >= 12;
            hour = static_cast<uint8_t>(hour24 % 12);
            if (hour == 0) hour = 12;
        }
        char tmp[16];
        size_t p=0;
        tmp[p++]=static_cast<char>('0'+hour/10); tmp[p++]=static_cast<char>('0'+hour%10);
        tmp[p++]=':'; tmp[p++]=static_cast<char>('0'+min/10); tmp[p++]=static_cast<char>('0'+min%10);
        tmp[p++]=':'; tmp[p++]=static_cast<char>('0'+sec/10); tmp[p++]=static_cast<char>('0'+sec%10);
        if (!use24) {
            tmp[p++]=' ';
            tmp[p++]=(hour24 >= 12) ? 'P' : 'A';
            tmp[p++]='M';
        }
        tmp[p]=0; copy_text(time_out,time_cap,tmp);
        char date[16]; size_t d=0;
        const uint16_t full_year=static_cast<uint16_t>(2000+year);
        if (day_first) {
            date[d++]=static_cast<char>('0'+day/10);
            date[d++]=static_cast<char>('0'+day%10); date[d++]='-';
            date[d++]=static_cast<char>('0'+month/10);
            date[d++]=static_cast<char>('0'+month%10); date[d++]='-';
            date[d++]=static_cast<char>('0'+full_year/1000);
            date[d++]=static_cast<char>('0'+(full_year/100)%10);
            date[d++]=static_cast<char>('0'+(full_year/10)%10);
            date[d++]=static_cast<char>('0'+full_year%10);
        } else {
            date[d++]=static_cast<char>('0'+full_year/1000);
            date[d++]=static_cast<char>('0'+(full_year/100)%10);
            date[d++]=static_cast<char>('0'+(full_year/10)%10);
            date[d++]=static_cast<char>('0'+full_year%10); date[d++]='-';
            date[d++]=static_cast<char>('0'+month/10);
            date[d++]=static_cast<char>('0'+month%10); date[d++]='-';
            date[d++]=static_cast<char>('0'+day/10);
            date[d++]=static_cast<char>('0'+day%10);
        }
        date[d]=0;
        copy_text(date_out,date_cap,date);
    }
    static void draw_multiline(const char* value, int x, int y, int max_chars,
                               int max_lines, uint32_t color) {
        char line[88]; int col=0, row=0;
        for (size_t i=0; value && value[i] && row<max_lines; ++i) {
            if (value[i]=='\n' || col>=max_chars) {
                line[col]=0; Graphics::text(x,y+row*12,line,color);
                ++row; col=0;
                if (value[i]=='\n') continue;
            }
            if (row>=max_lines) break;
            line[col++]=value[i];
        }
        if (row<max_lines) { line[col]=0; Graphics::text(x,y+row*12,line,color); }
    }
    static void initialize() {
        wx=((int)Graphics::width-WW)/2; wy=((int)Graphics::height-WH)/2;
        if (wx < 0) wx = 0;
        if (wy < 36) wy = 36;
    }
    static void draw_raven_mark(int x,int y) {
        static const char* const mark[22] = {
            "..............####....",".............#######..","............#########.",
            "...........#######....","...........#######....","..........########....",
            ".........##########...","........###########...",".......############...",
            "......#############...",".....#############....","....##############....",
            "...#############......","..############........",".############.........",
            ".##########............","..####.####............","........##.............",
            ".........###...........","..........###..........","...........##..........",
            "......................"
        };
        for(int r=0;r<22;++r) for(int c=0;c<22;++c)
            if(mark[r][c]=='#') Graphics::pixel(x+c,y+r,Color::GOLD);
        Graphics::pixel(x+17,y+4,0x101A28);
    }
    static const char* app_name() {
        switch(active_app) {
            case App::Files:return "FILES";
            case App::Terminal:return "TERMINAL";
            case App::Clock:return "CLOCK";
            case App::Notepad:return "NOTEPAD";
            case App::Settings:return "Settings";
            case App::Calendar:return "Calendar";
            case App::SystemInfo:return "System information";
            default:return "UniverseOS Home";
        }
    }
    static void draw_background() {
        const int sw=(int)Graphics::width, sh=(int)Graphics::height;
        // Deep-space wallpaper with layered aurora ribbons and a restrained
        // constellation pattern. All drawing stays inside the framebuffer.
        if(custom_wallpaper && decoded_width && decoded_height) {
            for(int y=0;y<sh;++y) {
                const uint32_t sy=static_cast<uint32_t>((static_cast<uint64_t>(y)*decoded_height)/sh);
                for(int x=0;x<sw;++x) {
                    const uint32_t sx=static_cast<uint32_t>((static_cast<uint64_t>(x)*decoded_width)/sw);
                    Graphics::pixel(x,y,decoded_wallpaper[sy*MAX_WALLPAPER_DIMENSION+sx]);
                }
            }
        } else {
            if (wallpaper == 1) Graphics::gradient_v(0,0,sw,sh,0x172947,0x070B18);
            else if (wallpaper == 2) Graphics::gradient_v(0,0,sw,sh,0x42263C,0x100D1B);
            else Graphics::gradient_v(0,0,sw,sh,0x103744,0x080D1B);
        }
        // Fine highlights add depth without expensive per-pixel blending.
        for (int i=0;i<42;++i) {
            const int sx=(i*173+41)%(sw>1?sw:1);
            const int sy=48+((i*97+23)%(sh>100?sh-100:1));
            const uint32_t star=(i%4==0)?0xE5D5A7:0x829BB4;
            Graphics::pixel(sx,sy,star);
            if(i%7==0) Graphics::pixel(sx+1,sy,star);
        }
        // Glass-like system bar.
        Graphics::gradient_v(0,0,sw,40,0x263B52,0x111B2A);
        Graphics::rect(0,39,sw,1,0xD0AE68);
        draw_raven_mark(12,9);
        Graphics::text_shadow(45,11,"UNIVERSEOS",Color::WHITE,2);
        Graphics::text(sw/2-42,15,"WORKSPACE",0xAFC0D2);
        Graphics::rect(sw-105,9,92,22,0x1B3040);
        Graphics::outline(sw-105,9,92,22,0x526B7D);
        Graphics::rect(sw-97,17,5,5,0x7ED5A7);
        Graphics::text(sw-86,16,"ONLINE",0xD5E5E9);
        // Bottom shelf and centered app dock.
        Graphics::gradient_v(0,sh-65,sw,65,0x142237,0x080E18);
        Graphics::rect(0,sh-65,sw,1,0x52647B);
        const int dock_w=396,dock_x=(sw-dock_w)/2,dock_y=sh-56;
        Graphics::gradient_v(dock_x,dock_y,dock_w,44,0x354C65,0x111D2D);
        Graphics::outline(dock_x,dock_y,dock_w,44,0x71869D);
        Graphics::rect(dock_x+2,dock_y+1,dock_w-4,1,0xE0C17D);
        const int ix[5]={dock_x+18,dock_x+94,dock_x+170,dock_x+246,dock_x+322};
        for(int i=0;i<5;++i) {
            Graphics::gradient_v(ix[i],dock_y+3,40,32,0x526B85,0x1B2D43);
            Graphics::outline(ix[i],dock_y+3,40,32,0x8194A8);
        }
        // Files, terminal, clock, notes and settings icons.
        Graphics::rect(ix[0]+8,dock_y+14,24,13,0xE0B965);
        Graphics::rect(ix[0]+8,dock_y+10,12,6,0xF0D28D);
        Graphics::outline(ix[0]+8,dock_y+14,24,13,0xF6DDA5);
        Graphics::text(ix[1]+8,dock_y+12,">_",0xE5F0F7,2);
        Graphics::outline(ix[2]+10,dock_y+8,20,20,0xE1EAF2);
        Graphics::rect(ix[2]+19,dock_y+11,2,8,0xE4C477);
        Graphics::rect(ix[2]+19,dock_y+18,7,2,0xE4C477);
        Graphics::rect(ix[3]+11,dock_y+8,19,22,0xE8EDF4);
        Graphics::rect(ix[3]+11,dock_y+8,4,22,0xD9B66E);
        for(int k=0;k<3;++k) Graphics::rect(ix[3]+18,dock_y+14+k*5,9,1,0x64768B);
        Graphics::outline(ix[4]+11,dock_y+9,18,18,0xE5C477);
        Graphics::rect(ix[4]+17,dock_y+6,6,24,0xE5C477);
        Graphics::rect(ix[4]+8,dock_y+15,24,6,0xE5C477);
        Graphics::rect(ix[4]+16,dock_y+14,8,8,0x263A50);
        const int labels_x[5]={ix[0]+15,ix[1]+15,ix[2]+15,ix[3]+15,ix[4]+15};
        const char* labels[5]={"F","T","C","N","S"};
        for(int i=0;i<5;++i) Graphics::text(labels_x[i],dock_y+32,labels[i],i==0||i==4?0xF0D18A:0xEAF1F7);
    }
    static void draw_home() {
        // Refined dashboard: compact hero, two-column app cards and a
        // dedicated system-status strip. Geometry is sized for the 520x350
        // desktop window and keeps the status footer clear.
        Graphics::gradient_v(wx+16,wy+48,WW-32,103,0x304D68,0x14263A);
        Graphics::outline(wx+16,wy+48,WW-32,103,0x718CA2);
        Graphics::rect(wx+17,wy+49,4,101,0xE6C47D);
        draw_raven_mark(wx+WW-74,wy+67);
        Graphics::text(wx+31,wy+63,"YOUR DESKTOP, REIMAGINED",0xE8C982,1);
        Graphics::text_shadow(wx+31,wy+83,"Welcome to UniverseOS",Color::WHITE,2);
        Graphics::text(wx+31,wy+111,"A calm space for everyday work.",0xD0DCE7);
        Graphics::rect(wx+31,wy+128,145,13,0x213B50);
        Graphics::text(wx+38,wy+131,"X86-64 WORKSPACE",0xB9D1DD);
        Graphics::text(wx+22,wy+164,"QUICK LAUNCH",0xAFC0D2);
        const int card_x[4]={wx+22,wx+264,wx+22,wx+264};
        const int card_y[4]={wy+181,wy+181,wy+239,wy+239};
        const int card_x[6]={wx+22,wx+186,wx+350,wx+22,wx+186,wx+350};
        const int card_y[6]={wy+181,wy+181,wy+181,wy+239,wy+239,wy+239};
        const char* names[6]={"Files","Terminal","Clock","Notepad","Calendar","System info"};
        const char* descriptions[6]={
            "Browse files and themes","Run shell commands","Time and uptime",
            "Write a quick note","View today's date","Hardware overview"
        };
        const char* marks[6]={"F",">_","C","N","D","i"};
        const uint32_t accents[6]={0xE5BF70,0x79B9D7,0x83C9AA,0xB8A2E4,0xE6A878,0x8AB6E8};
        for(int i=0;i<6;++i) {
            const int x=card_x[i], y=card_y[i];
            Graphics::gradient_v(x,y,WW/3-28,49,0x263D53,0x17283B);
            Graphics::outline(x,y,WW/3-28,49,0x526A80);
            Graphics::rect(x+1,y+1,3,47,accents[i]);
            Graphics::rect(x+9,y+10,27,29,0x344D64);
            Graphics::outline(x+9,y+10,27,29,accents[i]);
            Graphics::text(x+18,y+21,marks[i],Color::WHITE,1);
            Graphics::text(x+43,y+10,names[i],Color::WHITE,1);
            Graphics::text(x+43,y+31,descriptions[i],0xB7C7D6);
        }
        Graphics::rect(wx+22,wy+300,WW-44,1,0x40566B);
        Graphics::rect(wx+22,wy+307,6,6,0x83C9AA);
        Graphics::text(wx+35,wy+307,"SYSTEM READY",0xC9D9E4);
        Graphics::text(wx+WW-190,wy+307,"PERSONALIZE IN SETTINGS",0xE4C477);
    }
    static const char* file_content(int index) {
        if(index==0) return "UNIVERSEOS\nX86-64 KERNEL PROTOTYPE\nBOOTED THROUGH LIMINE.\n";
        if(index==1) return "WELCOME TO UNIVERSEOS.\nUSE THE DOCK TO OPEN APPS.\n";
        if(index==2) return "BOOT: OK\nMEMORY: INITIALIZED\nACPI: PARSED\n";
        if(index==4) return "SYSTEM WALLPAPER: AURORA\nA COOL TEAL DESKTOP THEME.";
        if(index==5) return "SYSTEM WALLPAPER: MIDNIGHT\nA DEEP BLUE DESKTOP THEME.";
        if(index==6) return "SYSTEM WALLPAPER: EMBER\nA WARM DUSK DESKTOP THEME.";
        return saved_note_length ? saved_note : "NO SAVED NOTE YET.\nOPEN NOTEPAD TO WRITE ONE.";
    }
    static void draw_files() {
        Graphics::text(wx+20,wy+55,"System files",Color::GOLD);
        Graphics::text(wx+20,wy+77,"Select a file - wall files apply themes",Color::MUTED);
        if(file_view_open) {
            Graphics::rect(wx+18,wy+92,WW-36,1,0x40516A);
            Graphics::text(wx+22,wy+104,"BACKSPACE: BACK TO FILE LIST",Color::GOLD);
            draw_multiline(file_content(selected_file),wx+22,wy+132,78,14,Color::WHITE);
        } else {
            const size_t total=7+boot_wallpaper_count;
            for(size_t i=0;i<total;++i) {
                const int y=wy+98+static_cast<int>(i)*20;
                const char* name=i<7?FILE_NAMES[i]:boot_wallpapers[i-7].name;
                Graphics::rect(wx+20,y-3,WW-40,18,static_cast<int>(i)==selected_file?0x26384D:0x152236);
                Graphics::outline(wx+20,y-3,WW-40,18,static_cast<int>(i)==selected_file?Color::GOLD:0x34465D);
                Graphics::text(wx+34,y+1,name,Color::WHITE);
                Graphics::text(wx+WW-95,y+1,i>=7?"WALLPAPER":(i>=4?"APPLY":"OPEN"),Color::GOLD);
            }
        }
        Graphics::text(wx+20,wy+322,"BOOT FILES: P3 PPM WALLPAPERS",Color::MUTED);
    }
    static void terminal_command() {
        terminal_output[0]=0;
        char cmd[96]; copy_text(cmd,sizeof(cmd),terminal_input);
        while(cmd[0]==' ') {
            size_t i=0; while(cmd[i]) { cmd[i]=cmd[i+1]; ++i; }
        }
        if(equal_ci(cmd,"HELP")) copy_text(terminal_output,sizeof(terminal_output),"HELP LS CLEAR DATE TIME UPTIME ABOUT CAT README.TXT ECHO");
        else if(equal_ci(cmd,"LS")) copy_text(terminal_output,sizeof(terminal_output),"README.TXT WELCOME.TXT SYSTEM.LOG NOTES.TXT");
        else if(equal_ci(cmd,"CLEAR")) copy_text(terminal_output,sizeof(terminal_output),"TERMINAL CLEARED.");
        else if(equal_ci(cmd,"DATE") || equal_ci(cmd,"TIME")) {
            char t[16],d[20]; read_clock(t,sizeof(t),d,sizeof(d));
            copy_text(terminal_output,sizeof(terminal_output),equal_ci(cmd,"DATE")?d:t);
        } else if(equal_ci(cmd,"UPTIME")) {
            char n[24]; number_text(Timer::ticks()/100,n,sizeof(n));
            copy_text(terminal_output,sizeof(terminal_output),"UPTIME SECONDS: ");
            size_t p=0; while(terminal_output[p])++p;
            size_t q=0; while(n[q]&&p+1<sizeof(terminal_output))terminal_output[p++]=n[q++];
            terminal_output[p]=0;
        } else if(equal_ci(cmd,"ABOUT")) copy_text(terminal_output,sizeof(terminal_output),"UNIVERSEOS X86-64 KERNEL - RAVEN SOFTWARE");
        else if(equal_ci(cmd,"CAT README.TXT")) copy_text(terminal_output,sizeof(terminal_output),"UNIVERSEOS X86-64 PROTOTYPE. BOOTS IN QEMU.");
        else if(cmd[0]==0) copy_text(terminal_output,sizeof(terminal_output),"");
        else { char e0=cmd[0],e1=cmd[1],e2=cmd[2],e3=cmd[3]; if(e0>='a'&&e0<='z')e0-=32; if(e1>='a'&&e1<='z')e1-=32; if(e2>='a'&&e2<='z')e2-=32; if(e3>='a'&&e3<='z')e3-=32; if(e0=='E'&&e1=='C'&&e2=='H'&&e3=='O'&&cmd[4]==' ') copy_text(terminal_output,sizeof(terminal_output),cmd+5); else copy_text(terminal_output,sizeof(terminal_output),"UNKNOWN COMMAND - TYPE HELP"); }
        terminal_input[0]=0; terminal_length=0;
    }
    static void draw_terminal() {
        Graphics::text(wx+20,wy+55,"Universe Shell",Color::GOLD);
        Graphics::rect(wx+18,wy+78,WW-36,1,0x40516A);
        Graphics::text(wx+22,wy+100,"UniverseOS terminal - type help",Color::MUTED);
        Graphics::text(wx+22,wy+145,">",Color::GOLD);
        Graphics::text(wx+34,wy+145,terminal_input,Color::WHITE);
        Graphics::text(wx+22,wy+190,"OUTPUT:",Color::MUTED);
        draw_multiline(terminal_output,wx+22,wy+215,78,4,Color::WHITE);
        Graphics::text(wx+20,wy+322,"ENTER RUNS COMMAND - BACKSPACE EDITS",Color::MUTED);
    }
    static void draw_clock() {
        char time[16],date[20],uptime[24];
        read_clock(time,sizeof(time),date,sizeof(date),clock_24_hour,date_day_first);
        number_text(Timer::ticks()/100,uptime,sizeof(uptime));
        Graphics::text(wx+20,wy+60,"System clock",Color::GOLD);
        Graphics::rect(wx+20,wy+91,WW-40,1,0x40516A);
        Graphics::clock_text(wx+45,wy+119,time,Color::WHITE,4);
        Graphics::clock_text(wx+45,wy+190,date,Color::MUTED,2);
        Graphics::text(wx+20,wy+253,"KERNEL UPTIME (SECONDS):",Color::MUTED);
        Graphics::text(wx+220,wy+278,uptime,Color::GOLD);
        Graphics::text(wx+20,wy+322,"TIME READ FROM CMOS REAL-TIME CLOCK",Color::MUTED);
    }
    static void draw_settings() {
        Graphics::text(wx+20,wy+52,"Personalize your desktop",Color::GOLD);
        Graphics::text(wx+20,wy+76,"APPEARANCE  /  WALLPAPER",Color::MUTED);
        const char* names[3]={"AURORA - TEAL","MIDNIGHT - BLUE","EMBER - DUSK"};
        for(int i=0;i<3;++i){
            const int y=wy+88+i*31;
            Graphics::rect(wx+20,y,WW-40,27,i==wallpaper?0x30445A:0x17263A);
            Graphics::outline(wx+20,y,WW-40,27,i==wallpaper?Color::GOLD:0x40516A);
            Graphics::rect(wx+28,y+5,24,17,i==0?0x17616A:(i==1?0x273B68:0x9A4C48));
            Graphics::text(wx+64,y+10,names[i],Color::WHITE);
            if(i==wallpaper) Graphics::text(wx+WW-82,y+10,"ACTIVE",Color::GOLD);
        }
        Graphics::rect(wx+20,wy+187,WW-40,27,0x24364B);
        Graphics::outline(wx+20,wy+187,WW-40,27,Color::GOLD);
        Graphics::text(wx+32,wy+197,"CHOOSE WALLPAPER FILE  >",Color::WHITE);
        Graphics::text(wx+20,wy+224,"CLOCK & DATE",Color::MUTED);
        Graphics::rect(wx+20,wy+238,WW-40,30,0x17263A);
        Graphics::outline(wx+20,wy+238,WW-40,30,0x40516A);
        Graphics::text(wx+30,wy+250,"TIME FORMAT",Color::WHITE);
        Graphics::text(wx+WW-112,wy+250,clock_24_hour?"24 HOUR":"12 HOUR",Color::GOLD);
        Graphics::rect(wx+20,wy+273,WW-40,30,0x17263A);
        Graphics::outline(wx+20,wy+273,WW-40,30,0x40516A);
        Graphics::text(wx+30,wy+285,"DATE FORMAT",Color::WHITE);
        Graphics::text(wx+WW-112,wy+285,date_day_first?"DD-MM-YYYY":"YYYY-MM-DD",Color::GOLD);
        Graphics::text(wx+20,wy+311,"DEVICE: x86-64  |  FRAMEBUFFER DESKTOP",Color::MUTED);
    }
    static void draw_calendar() {
        char time[16], date[20];
        read_clock(time,sizeof(time),date,sizeof(date),true,false);
        Graphics::text(wx+22,wy+60,"TODAY",Color::GOLD,2);
        Graphics::gradient_v(wx+20,wy+91,WW-40,112,0x263D53,0x17283B);
        Graphics::outline(wx+20,wy+91,WW-40,112,0x526A80);
        Graphics::text(wx+38,wy+116,date,Color::WHITE,3);
        Graphics::text(wx+38,wy+163,"DATE FROM SYSTEM REAL-TIME CLOCK",Color::MUTED);
        Graphics::text(wx+22,wy+232,"CALENDAR",Color::GOLD);
        Graphics::text(wx+22,wy+260,"A simple date viewer. Full month view",Color::WHITE);
        Graphics::text(wx+22,wy+278,"will arrive with persistent date services.",Color::MUTED);
    }
    static void draw_system_info() {
        const CPU::Information& cpu = CPU::information();
        Graphics::text(wx+22,wy+58,"DEVICE SUMMARY",Color::GOLD,2);
        Graphics::text(wx+22,wy+101,"ARCHITECTURE",Color::MUTED);
        Graphics::text(wx+210,wy+101,"x86-64",Color::WHITE);
        Graphics::text(wx+22,wy+137,"CPU VENDOR",Color::MUTED);
        Graphics::text(wx+210,wy+137,cpu.vendor,Color::WHITE);
        Graphics::text(wx+22,wy+173,"MEMORY MANAGER",Color::MUTED);
        Graphics::text(wx+210,wy+173,"ACTIVE",0x83C9AA);
        Graphics::text(wx+22,wy+209,"GRAPHICS",Color::MUTED);
        Graphics::text(wx+210,wy+209,"FRAMEBUFFER",Color::WHITE);
        Graphics::text(wx+22,wy+245,"TIMER",Color::MUTED);
        Graphics::text(wx+210,wy+245,"100 HZ PIT",Color::WHITE);
        Graphics::text(wx+22,wy+286,"QEMU-TESTED BASELINE - HARDWARE SUPPORT VARIES",Color::GOLD);
    }
    static void save_note() {
        copy_text(saved_note,sizeof(saved_note),note_buffer);
        saved_note_length=note_length;
        set_status("NOTE SAVED IN RAM");
    }
    static void draw_notepad() {
        Graphics::text(wx+20,wy+55,"Untitled.txt",Color::GOLD);
        Graphics::rect(wx+WW-104,wy+45,78,24,0x27384D);
        Graphics::outline(wx+WW-104,wy+45,78,24,Color::GOLD);
        Graphics::text(wx+WW-91,wy+53,"SAVE",Color::WHITE);
        Graphics::rect(wx+18,wy+80,WW-36,WH-112,Color::INPUT);
        Graphics::outline(wx+18,wy+80,WW-36,WH-112,Color::MUTED);
        draw_multiline(note_buffer,wx+28,wy+94,78,18,Color::WHITE);
        Graphics::text(wx+20,wy+322,"Type to edit - save stores note in RAM",Color::MUTED);
    }
    static void draw_window() {
        if(!window_open)return;
        // Layered frame, slim accent rail and cleaner title strip.
        Graphics::rect(wx+7,wy+8,WW,WH,0x030812);
        Graphics::rect(wx+4,wy+4,WW,WH,0x09111E);
        Graphics::gradient_v(wx,wy,WW,WH,0x1C2D42,0x0C1523);
        Graphics::outline(wx,wy,WW,WH,0x6A8095);
        Graphics::gradient_v(wx,wy,WW,38,0x405B76,0x22364D);
        Graphics::rect(wx,wy+37,WW,2,0xD7B46F);
        Graphics::rect(wx+1,wy+1,WW-2,1,0x91A8B8);
        Graphics::text_shadow(wx+17,wy+11,app_name(),0xF1F5FA,2);
        // Window controls.
        Graphics::rect(wx+WW-91,wy+9,20,20,0x344B62);
        Graphics::outline(wx+WW-91,wy+9,20,20,0x8195A8);
        Graphics::rect(wx+WW-85,wy+19,8,2,0xEAF1F7);
        Graphics::rect(wx+WW-61,wy+9,20,20,0x344B62);
        Graphics::outline(wx+WW-61,wy+9,20,20,0x8195A8);
        Graphics::outline(wx+WW-56,wy+14,10,10,0xEAF1F7);
        Graphics::rect(wx+WW-31,wy+9,20,20,0x8C4853);
        Graphics::outline(wx+WW-31,wy+9,20,20,0xD78A8D);
        Graphics::rect(wx+WW-25,wy+15,8,2,0xFFF0EF);
        switch(active_app) {
            case App::Files:draw_files();break;
            case App::Terminal:draw_terminal();break;
            case App::Clock:draw_clock();break;
            case App::Notepad:draw_notepad();break;
            case App::Settings:draw_settings();break;
            case App::Calendar:draw_calendar();break;
            case App::SystemInfo:draw_system_info();break;
            default:draw_home();break;
        }
        Graphics::rect(wx+16,wy+WH-25,WW-32,1,0x354A60);
        Graphics::text(wx+20,wy+WH-17,status,0xE4C477);
    }
    static constexpr int WINDOW_SAVE_W=2056, WINDOW_SAVE_H=1208;
    static int window_save_w=0,window_save_h=0;
    static uint32_t window_under[WINDOW_SAVE_H][WINDOW_SAVE_W]={};
    static int window_under_x=0,window_under_y=0;
    static bool window_under_valid=false;
    static void restore_window_under() {
        if(!window_under_valid)return;
        for(int r=0;r<window_save_h;++r)for(int c=0;c<window_save_w;++c)
            Graphics::pixel(window_under_x+c,window_under_y+r,window_under[r][c]);
        window_under_valid=false;
    }
    static void capture_window_under() {
        window_under_x=wx;window_under_y=wy;
        window_save_w=WW+8;window_save_h=WH+8;
        if(window_save_w>WINDOW_SAVE_W)window_save_w=WINDOW_SAVE_W;
        if(window_save_h>WINDOW_SAVE_H)window_save_h=WINDOW_SAVE_H;
        for(int r=0;r<window_save_h;++r)for(int c=0;c<window_save_w;++c)
            window_under[r][c]=Graphics::read_pixel(wx+c,wy+r);
        window_under_valid=true;
    }
    static void draw_window_layer(){if(window_open){capture_window_under();draw_window();}}
    static void redraw_window_layer(){if(window_open)draw_window();}
    static void move_window_layer(){if(window_open){restore_window_under();draw_window_layer();}}
    static void render(){draw_background();if(window_open)draw_window_layer();}
    static void launch(App app) {
        const bool was_open=window_open;
        active_app=app;window_open=true;minimized=false;dragging=false;input_focused=true;
        if(fullscreen){WW=NORMAL_WW;WH=NORMAL_WH;fullscreen=false;}
        if(app==App::Files)file_view_open=false;
        set_status("APP OPENED");
        if(was_open)redraw_window_layer();else draw_window_layer();
    }
    static void close_window(){restore_window_under();window_open=false;minimized=false;dragging=false;fullscreen=false;WW=NORMAL_WW;WH=NORMAL_WH;set_status("WINDOW CLOSED");}
    static void minimize_window(){restore_window_under();window_open=false;minimized=true;dragging=false;set_status("WINDOW MINIMIZED");}
    static void toggle_fullscreen(){
        restore_window_under();
        if(!fullscreen){WW=(int)Graphics::width;WH=(int)Graphics::height-105;wx=0;wy=40;fullscreen=true;}
        else {WW=NORMAL_WW;WH=NORMAL_WH;wx=((int)Graphics::width-WW)/2;wy=((int)Graphics::height-WH)/2;if(wy<40)wy=40;fullscreen=false;}
        if(wx<0)wx=0;if(wy<40)wy=40;
        if(wx+WW>(int)Graphics::width)wx=(int)Graphics::width-WW;
        if(wy+WH>(int)Graphics::height-65)wy=(int)Graphics::height-65-WH;
        window_open=true;minimized=false;draw_window_layer();
    }
    static void mouse_event() {
        const int mx=Mouse::x,my=Mouse::y;
        const bool pressed=Mouse::left&&!left_was_down;
        left_was_down=Mouse::left;
        const int dock_x=((int)Graphics::width-396)/2,dock_y=(int)Graphics::height-54;
        if(pressed&&inside(mx,my,dock_x+12,dock_y+3,48,34)){launch(App::Files);return;}
        if(pressed&&inside(mx,my,dock_x+90,dock_y+3,48,34)){launch(App::Terminal);return;}
        if(pressed&&inside(mx,my,dock_x+166,dock_y+3,48,34)){launch(App::Clock);return;}
        if(pressed&&inside(mx,my,dock_x+242,dock_y+3,48,34)){launch(App::Notepad);return;}
        if(pressed&&inside(mx,my,dock_x+318,dock_y+3,48,34)){launch(App::Settings);return;}
        if(pressed&&window_open&&active_app==App::Home) {
            const int hx=mx-wx, hy=my-wy;
            if(hy>=181&&hy<230) {
                if(hx>=22&&hx<176) launch(App::Files);
                else if(hx>=186&&hx<340) launch(App::Terminal);
                else if(hx>=350&&hx<504) launch(App::Clock);
                return;
            }
            if(hy>=239&&hy<288) {
                if(hx>=22&&hx<176) launch(App::Notepad);
                else if(hx>=186&&hx<340) launch(App::Calendar);
                else if(hx>=350&&hx<504) launch(App::SystemInfo);
                return;
            }
        }
        if(!window_open){if(!Mouse::left)dragging=false;return;}
        if(pressed) {
            if(inside(mx,my,wx+WW-29,wy+4,24,24)){close_window();return;}
            if(inside(mx,my,wx+WW-91,wy+4,24,24)){minimize_window();return;}
            if(inside(mx,my,wx+WW-61,wy+4,24,24)){toggle_fullscreen();return;}
            if(inside(mx,my,wx,wy,WW-96,32)){dragging=true;drag_x=mx-wx;drag_y=my-wy;return;}
            if(active_app==App::Files) {
                if(file_view_open&&inside(mx,my,wx+15,wy+94,WW-30,34)){file_view_open=false;redraw_window_layer();return;}
                if(!file_view_open)for(size_t i=0;i<7+boot_wallpaper_count;++i)
                    if(inside(mx,my,wx+20,wy+95+static_cast<int>(i)*20,WW-40,18)){
                    selected_file=static_cast<int>(i);
                    if(i>=7) {
                        if(apply_boot_wallpaper(i-7)){set_status("IMAGE WALLPAPER APPLIED");render();}
                        else {set_status("UNSUPPORTED OR INVALID PPM IMAGE");redraw_window_layer();}
                    } else if(i>=4){custom_wallpaper=false;wallpaper=static_cast<uint8_t>(i-4);set_status("WALLPAPER APPLIED");render();}
                    else {file_view_open=true;redraw_window_layer();}
                    return;
                }
            } else if(active_app==App::Notepad&&inside(mx,my,wx+WW-108,wy+42,86,30)) {
                save_note();redraw_window_layer();return;
            } else if(active_app==App::Settings) {
                if(inside(mx,my,wx+20,wy+88,WW-40,27)){custom_wallpaper=false;wallpaper=0;set_status("AURORA WALLPAPER");render();return;}
                if(inside(mx,my,wx+20,wy+119,WW-40,27)){custom_wallpaper=false;wallpaper=1;set_status("MIDNIGHT WALLPAPER");render();return;}
                if(inside(mx,my,wx+20,wy+150,WW-40,27)){custom_wallpaper=false;wallpaper=2;set_status("EMBER WALLPAPER");render();return;}
                if(inside(mx,my,wx+20,wy+187,WW-40,27)){launch(App::Files);set_status("SELECT A .WALL FILE");redraw_window_layer();return;}
                if(inside(mx,my,wx+20,wy+238,WW-40,30)){clock_24_hour=!clock_24_hour;set_status(clock_24_hour?"24-HOUR CLOCK":"12-HOUR CLOCK");redraw_window_layer();return;}
                if(inside(mx,my,wx+20,wy+273,WW-40,30)){date_day_first=!date_day_first;set_status(date_day_first?"DAY-MONTH-YEAR":"YEAR-MONTH-DAY");redraw_window_layer();return;}
            } else if(active_app==App::Terminal) input_focused=inside(mx,my,wx+15,wy+125,WW-30,50);
            else input_focused=inside(mx,my,wx,wy,WW,WH);
        }
        if(!Mouse::left)dragging=false;
        if(dragging) {
            int oldx=wx,oldy=wy;wx=mx-drag_x;wy=my-drag_y;
            int maxx=(int)Graphics::width-WW,maxy=(int)Graphics::height-WH-62;
            if (maxx < 0) maxx = 0;
            if (maxy < 36) maxy = 36;
            if (wx < 0) wx = 0;
            if (wy < 36) wy = 36;
            if (wx > maxx) wx = maxx;
            if (wy > maxy) wy = maxy;
            if(wx!=oldx||wy!=oldy)move_window_layer();
        }
    }
    static void keyboard_event(char c) {
        if(c==27){if(window_open)close_window();else launch(App::Home);return;}
        if(!window_open||!input_focused)return;
        if(active_app==App::Terminal) {
            if(c=='\b'){if(terminal_length){terminal_input[--terminal_length]=0;}redraw_window_layer();return;}
            if(c=='\n'){terminal_command();set_status("COMMAND EXECUTED");redraw_window_layer();return;}
            if(c>=32&&c<=126&&terminal_length<sizeof(terminal_input)-1){
                terminal_input[terminal_length++]=c;terminal_input[terminal_length]=0;redraw_window_layer();
            }
        } else if(active_app==App::Notepad) {
            if(c=='\b'){if(note_length){note_buffer[--note_length]=0;}set_status("EDITING NOTE");redraw_window_layer();return;}
            if(c=='\n'&&note_length<sizeof(note_buffer)-1){note_buffer[note_length++]='\n';note_buffer[note_length]=0;redraw_window_layer();return;}
            if(c>=32&&c<=126&&note_length<sizeof(note_buffer)-1){
                note_buffer[note_length++]=c;note_buffer[note_length]=0;set_status("EDITING NOTE");redraw_window_layer();
            }
        } else if(active_app==App::Files&&c=='\b'&&file_view_open){file_view_open=false;redraw_window_layer();}
    }
    static void tick() {
        if(active_app!=App::Clock||!window_open)return;
        const uint64_t second=Timer::ticks()/100;
        if(second!=last_clock_second){last_clock_second=second;redraw_window_layer();}
    }
}
// ---------------- INPUT POLLING ----------------

static void poll_input() {
    bool pointer_needs_redraw = false;
    bool mouse_motion_pending = false;

    // Bound each pass so a noisy or malfunctioning device cannot starve the
    // rest of the kernel's main loop.
    for (int budget = 0; budget < 64; ++budget) {
        uint8_t status = 0;
        uint8_t value = 0;
        bool from_mouse = false;

        // Keyboard bytes buffered during mouse initialization are processed
        // before reading more hardware data, preserving their original order.
        if (!PS2::pop_keyboard_byte(value)) {
            status = inb(PS2::STATUS);
            if (!(status & 1))
                break;
            value = inb(PS2::DATA);
            from_mouse = (status & 0x20) != 0;
        }

        if (from_mouse) {
            const bool old_left = Mouse::left;
            const bool old_right = Mouse::right;
            const bool old_middle = Mouse::middle;

            if (Mouse::process(value)) {
                if (!pointer_needs_redraw) {
                    Cursor::erase();
                    pointer_needs_redraw = true;
                }

                const bool button_changed =
                    old_left != Mouse::left ||
                    old_right != Mouse::right ||
                    old_middle != Mouse::middle;

                // Preserve press/release edges immediately, but coalesce
                // ordinary motion into one window update per polling pass.
                if (button_changed) {
                    Desktop::mouse_event();
                    mouse_motion_pending = false;
                } else {
                    mouse_motion_pending = true;
                }
            }
        } else {
            const char c = Keyboard::process(value);

            if (c) {
                if (!pointer_needs_redraw) {
                    Cursor::erase();
                    pointer_needs_redraw = true;
                }

                Desktop::keyboard_event(c);
            }
        }
    }

    if (mouse_motion_pending)
        Desktop::mouse_event();

    if (pointer_needs_redraw)
        Cursor::draw();
}


static bool discover_and_initialize_apic(
    const uint8_t* root_bytes, size_t root_available,
    const ACPI::RootTableInfo& root_info
) {
    constexpr uint64_t TABLE_VA = 0x0000500000200000ULL;
    const uint64_t readonly_flags = VirtualMemory::PAGE_PRESENT |
        (VirtualMemory::supports_no_execute() ? VirtualMemory::PAGE_NO_EXECUTE : 0);
    for (uint32_t index = 0; index < root_info.entry_count; ++index) {
        uint64_t physical = 0;
        if (!ACPI::read_root_table_entry(root_bytes, root_available, index, physical))
            continue;
        const uint64_t page = physical & ~(VirtualMemory::PAGE_SIZE - 1);
        const uint64_t offset = physical & (VirtualMemory::PAGE_SIZE - 1);
        if (page > UINT64_MAX - VirtualMemory::PAGE_SIZE)
            continue;
        bool mapped = VirtualMemory::map_page(TABLE_VA, page, readonly_flags);
        if (mapped)
            mapped = VirtualMemory::map_page(TABLE_VA + VirtualMemory::PAGE_SIZE,
                page + VirtualMemory::PAGE_SIZE, readonly_flags);
        if (!mapped) {
            (void)VirtualMemory::unmap_page(TABLE_VA);
            (void)VirtualMemory::unmap_page(TABLE_VA + VirtualMemory::PAGE_SIZE);
            continue;
        }
        const auto* bytes = reinterpret_cast<const uint8_t*>(TABLE_VA + offset);
        const bool is_madt = bytes[0]=='A' && bytes[1]=='P' &&
            bytes[2]=='I' && bytes[3]=='C';
        const uint32_t length = static_cast<uint32_t>(bytes[4]) |
            (static_cast<uint32_t>(bytes[5]) << 8) |
            (static_cast<uint32_t>(bytes[6]) << 16) |
            (static_cast<uint32_t>(bytes[7]) << 24);
        bool madt_valid = false;
        ACPI::MadtInfo madt{};
        uint64_t pages = 2;
        if (is_madt && length >= 44 && length <= 1024 * 1024) {
            const uint64_t bytes_needed = offset + length;
            pages = (bytes_needed + VirtualMemory::PAGE_SIZE - 1) /
                VirtualMemory::PAGE_SIZE;
            bool all_mapped = pages <= 257;
            for (uint64_t p = 2; all_mapped && p < pages; ++p) {
                if (page > UINT64_MAX - p * VirtualMemory::PAGE_SIZE) {
                    all_mapped = false;
                    break;
                }
                all_mapped = VirtualMemory::map_page(
                    TABLE_VA + p * VirtualMemory::PAGE_SIZE,
                    page + p * VirtualMemory::PAGE_SIZE, readonly_flags);
            }
            if (all_mapped) {
                const size_t available = static_cast<size_t>(
                    pages * VirtualMemory::PAGE_SIZE - offset);
                madt_valid = ACPI::inspect_madt(bytes, available, madt);
            }
        }
        for (uint64_t p = 0; p < pages && p < 257; ++p)
            (void)VirtualMemory::unmap_page(TABLE_VA + p * VirtualMemory::PAGE_SIZE);
        if (!madt_valid)
            continue;
        Serial::print("UNIVERSEOS: MADT parsed LAPIC processors=");
        Serial::print_u64(madt.processor_local_apic_count + madt.x2apic_count);
        Serial::print(" IOAPICs=");
        Serial::print_u64(madt.io_apic_count);
        Serial::print("\n");
        if (!APIC::initialize(madt)) {
            Serial::print("UNIVERSEOS: LAPIC/IOAPIC activation unavailable; PIC fallback retained\n");
            return false;
        }
        Serial::print("UNIVERSEOS: LAPIC enabled; IOAPIC inputs masked=");
        Serial::print_u64(APIC::io_apic_count());
        Serial::print("\n");
        return true;
    }
    Serial::print("UNIVERSEOS: MADT not found; PIC fallback retained\n");
    return false;
}

// ---------------- KERNEL ENTRY ----------------

extern "C" void kernel_main() {

    // Keep external interrupts disabled until the kernel has configured its controllers.
    asm volatile("cli" : : : "memory");
    Serial::initialize();
    Serial::print("UNIVERSEOS: kernel entry\n");
    const uint32_t pci_devices = PCI::enumerate(report_pci_device);
    Serial::print("UNIVERSEOS: PCI functions discovered=");
    Serial::print_u64(pci_devices);
    Serial::print("\\n");

    if (!CPU::initialize()) {
        Serial::print("UNIVERSEOS: CPUID discovery unavailable\n");
        halt_forever();
    }
    if (!CPU::self_test()) {
        Serial::print("UNIVERSEOS: CPU discovery self-test failed\n");
        halt_forever();
    }
    Serial::print("UNIVERSEOS: CPU discovery self-test passed\n");
    if (!IDT::initialize()) {
        Serial::print("UNIVERSEOS: IDT initialization failed\n");
        halt_forever();
    }
    Serial::print("UNIVERSEOS: exception IDT installed\n");


    const CPU::Information& cpu = CPU::information();
    Serial::print("UNIVERSEOS: CPU vendor=");
    Serial::print(cpu.vendor);
    Serial::print(" family=");
    Serial::print_u64(cpu.family);
    Serial::print(" model=");
    Serial::print_u64(cpu.model);
    Serial::print(" stepping=");
    Serial::print_u64(cpu.stepping);
    Serial::print("\n");
    Serial::print("UNIVERSEOS: CPU features TSC=");
    Serial::print(cpu.has_tsc ? "yes" : "no");
    Serial::print(" APIC=");
    Serial::print(cpu.has_apic ? "yes" : "no");
    Serial::print(" NX=");
    Serial::print(cpu.has_nx ? "yes" : "no");
    Serial::print(" SSE2=");
    Serial::print(cpu.has_sse2 ? "yes" : "no");
    Serial::print(" AVX-hardware=");
    Serial::print(cpu.has_avx_hardware ? "yes" : "no");
    Serial::print(" AVX-usable=");
    Serial::print(cpu.has_avx ? "yes" : "no");
    Serial::print(" SMEP=");
    Serial::print(cpu.has_smep ? "yes" : "no");
    Serial::print(" SMAP=");
    Serial::print(cpu.has_smap ? "yes" : "no");
    Serial::print("\n");

    if (!memory_map_request.response ||
        !PhysicalMemory::initialize(memory_map_request.response)) {
        Serial::print("UNIVERSEOS: physical memory map unavailable\n");
        halt_forever();
    }

    Serial::print("UNIVERSEOS: physical memory manager initialized\n");
    Serial::print("UNIVERSEOS: usable pages=");
    Serial::print_u64(PhysicalMemory::usable_page_count());
    Serial::print(" free pages=");
    Serial::print_u64(PhysicalMemory::free_page_count());
    Serial::print("\n");

    if (!PhysicalMemory::self_test()) {
        Serial::print("UNIVERSEOS: physical memory self-test failed\n");
        halt_forever();
    }
    Serial::print("UNIVERSEOS: physical memory self-test passed\n");

    if (!VirtualMemory::initialize()) {
        Serial::print("UNIVERSEOS: virtual memory initialization failed\n");
        halt_forever();
    }
    Serial::print("UNIVERSEOS: virtual memory manager initialized\n");
    Serial::print("UNIVERSEOS: NX page protection ");
    Serial::print(VirtualMemory::supports_no_execute() ? "enabled\n" : "unavailable\n");
    if (!VirtualMemory::self_test()) {
        Serial::print("UNIVERSEOS: virtual memory self-test failed\n");
        halt_forever();
    }
    Serial::print("UNIVERSEOS: virtual memory self-test passed\n");

    // Base revision 3 returns physical ACPI addresses. ACPI reclaimable
    // memory is not guaranteed to be covered by the HHDM, so map firmware
    // tables read-only into a reserved kernel virtual range.
    constexpr uint64_t ACPI_RSDP_VA = 0x0000500000000000ULL;
    constexpr uint64_t ACPI_ROOT_VA =
        ACPI_RSDP_VA + 2 * VirtualMemory::PAGE_SIZE;
    const uint64_t acpi_readonly_flags = VirtualMemory::PAGE_PRESENT |
        (VirtualMemory::supports_no_execute() ? VirtualMemory::PAGE_NO_EXECUTE : 0);

    if (rsdp_request.response && rsdp_request.response->address) {
        const uint64_t rsdp_physical = static_cast<uint64_t>(
            reinterpret_cast<uintptr_t>(rsdp_request.response->address));
        const uint64_t rsdp_page = rsdp_physical &
            ~(VirtualMemory::PAGE_SIZE - 1);
        const uint64_t rsdp_offset = rsdp_physical &
            (VirtualMemory::PAGE_SIZE - 1);
        bool rsdp_mapped = rsdp_page <=
            UINT64_MAX - VirtualMemory::PAGE_SIZE;

        for (uint64_t i = 0; rsdp_mapped && i < 2; ++i) {
            rsdp_mapped = VirtualMemory::map_page(
                ACPI_RSDP_VA + i * VirtualMemory::PAGE_SIZE,
                rsdp_page + i * VirtualMemory::PAGE_SIZE,
                acpi_readonly_flags);
        }

        if (rsdp_mapped) {
            const auto* rsdp_virtual = reinterpret_cast<const void*>(
                ACPI_RSDP_VA + rsdp_offset);
            ACPI::RsdpInfo firmware_acpi{};
            if (ACPI::inspect_rsdp(rsdp_virtual, firmware_acpi)) {
                Serial::print("UNIVERSEOS: ACPI RSDP validated revision=");
                Serial::print_u64(firmware_acpi.revision);
                Serial::print(firmware_acpi.has_xsdt
                    ? " XSDT available\n" : " RSDT available\n");

                const uint64_t root_physical = firmware_acpi.has_xsdt
                    ? firmware_acpi.xsdt_address
                    : firmware_acpi.rsdt_address;
                const uint64_t root_page = root_physical &
                    ~(VirtualMemory::PAGE_SIZE - 1);
                const uint64_t root_offset = root_physical &
                    (VirtualMemory::PAGE_SIZE - 1);
                bool root_mapped = root_physical != 0 &&
                    root_page <= UINT64_MAX - VirtualMemory::PAGE_SIZE;

                // Two pages are enough to read the fixed SDT header even when
                // the physical table begins near the end of a page.
                for (uint64_t i = 0; root_mapped && i < 2; ++i) {
                    root_mapped = VirtualMemory::map_page(
                        ACPI_ROOT_VA + i * VirtualMemory::PAGE_SIZE,
                        root_page + i * VirtualMemory::PAGE_SIZE,
                        acpi_readonly_flags);
                }

                if (root_mapped) {
                    const auto* root_bytes =
                        reinterpret_cast<const uint8_t*>(ACPI_ROOT_VA + root_offset);
                    const uint32_t table_length =
                        static_cast<uint32_t>(root_bytes[4]) |
                        (static_cast<uint32_t>(root_bytes[5]) << 8) |
                        (static_cast<uint32_t>(root_bytes[6]) << 16) |
                        (static_cast<uint32_t>(root_bytes[7]) << 24);

                    if (table_length < 36 || table_length > 1024 * 1024) {
                        Serial::print("UNIVERSEOS: ACPI root table length invalid\n");
                    } else {
                        const uint64_t required_bytes =
                            root_offset + table_length;
                        const uint64_t required_pages =
                            (required_bytes + VirtualMemory::PAGE_SIZE - 1) /
                            VirtualMemory::PAGE_SIZE;
                        bool all_root_pages_mapped = required_pages <= 257;

                        for (uint64_t i = 2;
                             all_root_pages_mapped && i < required_pages; ++i) {
                            if (root_page > UINT64_MAX -
                                i * VirtualMemory::PAGE_SIZE) {
                                all_root_pages_mapped = false;
                                break;
                            }
                            all_root_pages_mapped = VirtualMemory::map_page(
                                ACPI_ROOT_VA + i * VirtualMemory::PAGE_SIZE,
                                root_page + i * VirtualMemory::PAGE_SIZE,
                                acpi_readonly_flags);
                        }

                        if (all_root_pages_mapped) {
                            ACPI::RootTableInfo root_info{};
                            const size_t available = static_cast<size_t>(
                                required_pages * VirtualMemory::PAGE_SIZE -
                                root_offset);
                            if (ACPI::inspect_root_table(
                                    root_bytes, available, root_info)) {
                                Serial::print("UNIVERSEOS: ACPI root table validated ");
                                Serial::print(root_info.is_xsdt ? "XSDT entries=" : "RSDT entries=");
                                Serial::print_u64(root_info.entry_count);
                                Serial::print("\n");
                                (void)discover_and_initialize_apic(root_bytes, available, root_info);
                            } else {
                                Serial::print("UNIVERSEOS: ACPI root table invalid\n");
                            }
                        } else {
                            Serial::print("UNIVERSEOS: ACPI root table mapping failed\n");
                        }
                    }
                } else {
                    Serial::print("UNIVERSEOS: ACPI root table header mapping failed\n");
                }
            } else {
                Serial::print("UNIVERSEOS: ACPI RSDP present but invalid\n");
            }
        } else {
            Serial::print("UNIVERSEOS: ACPI RSDP mapping failed\n");
        }
    } else {
        Serial::print("UNIVERSEOS: ACPI RSDP unavailable from bootloader\n");
    }

    if (!KernelHeap::initialize()) {
        Serial::print("UNIVERSEOS: kernel heap initialization failed\n");
        halt_forever();
    }
    Serial::print("UNIVERSEOS: kernel heap initialized (16 MiB)\n");
    if (!KernelHeap::self_test()) {
        Serial::print("UNIVERSEOS: kernel heap self-test failed\n");
        halt_forever();
    }
    Serial::print("UNIVERSEOS: kernel heap self-test passed\n");

    if (!Timer::initialize()) {
        Serial::print("UNIVERSEOS: PIC/PIT timer initialization failed\n");
        halt_forever();
    }
    Serial::print("UNIVERSEOS: legacy PIC remapped; PIT configured at 100 Hz\n");
    if (!Timer::self_test()) {
        Serial::print("UNIVERSEOS: timer interrupt self-test failed\n");
        halt_forever();
    }
    Serial::print("UNIVERSEOS: timer interrupt self-test passed\n");

    if (!Graphics::initialize()) {
        Serial::print("UNIVERSEOS: framebuffer initialization failed\n");
        halt_forever();
    }

    Desktop::initialize_wallpaper_files();
    Desktop::initialize();
    Mouse::initialize_position();

    if (PS2::initialize_mouse()) {
        Serial::print("UNIVERSEOS: PS/2 mouse initialized\n");
    } else {
        Serial::print("UNIVERSEOS: PS/2 mouse unavailable; continuing without mouse input\n");
    }

    Serial::print("UNIVERSEOS_BOOT_OK\n");

    // Draw the base desktop once; subsequent updates are confined to the
    // pointer rectangle or the window's save-under rectangle.
    Desktop::render();
    Cursor::draw();
    Serial::print("UNIVERSEOS: desktop apps ready Files Terminal Clock Notepad\n");

    for (;;) {
        poll_input();
        Desktop::tick();
        cpu_pause();
    }
}
