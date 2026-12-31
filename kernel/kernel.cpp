
#include <stdint.h>
#include <stddef.h>
#include <limine.h>
#include "pmm.hpp"
#include "arch/x86_64/cpu.hpp"
#include "arch/x86_64/idt.hpp"
#include "arch/x86_64/vmm.hpp"
#include "mm/heap.hpp"
#include "arch/x86_64/timer.hpp"
#include "arch/x86_64/acpi.hpp"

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

        if (c >= 'a' && c <= 'z')
            c -= 32;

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
            default: return blank;
        }
    }

    static void character(int x, int y, char c,
                          uint32_t color, int scale = 1) {
        const uint8_t* data = glyph(c);

        for (int col = 0; col < 5; col++) {
            for (int row = 0; row < 7; row++) {
                if (data[col] & (1 << row))
                    rect(x + col * scale, y + row * scale,
                         scale, scale, color);
            }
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

    static int wx = 0;
    static int wy = 0;

    static constexpr int WW = 440;
    static constexpr int WH = 250;

    static bool window_open = true;
    static bool dragging = false;
    static bool left_was_down = false;
    static bool input_focused = true;

    static int drag_x = 0;
    static int drag_y = 0;

    static char input[128] = {};
    static size_t input_length = 0;

    static char status[64] = "SYSTEM READY";

    static void set_status(const char* message) {
        size_t i = 0;

        while (message[i] && i < sizeof(status) - 1) {
            status[i] = message[i];
            i++;
        }

        status[i] = 0;
    }

    static bool inside(int px, int py,
                       int x, int y, int w, int h) {
        return px >= x && py >= y &&
               px < x + w && py < y + h;
    }

    static void initialize() {
        wx = ((int)Graphics::width - WW) / 2;
        wy = ((int)Graphics::height - WH) / 2;

        if (wx < 0) wx = 0;
        if (wy < 36) wy = 36;
    }

    static void draw_raven_mark(int x, int y) {
        static const char* const mark[22] = {
            "..............####....",
            ".............#######..",
            "............#########.",
            "...........#######....",
            "...........#######....",
            "..........########....",
            ".........##########...",
            "........###########...",
            ".......############...",
            "......#############...",
            ".....#############....",
            "....##############....",
            "...#############......",
            "..############........",
            ".############.........",
            ".##########............",
            "..####.####............",
            "........##.............",
            ".........###...........",
            "..........###..........",
            "...........##..........",
            "......................"
        };

        for (int row = 0; row < 22; ++row) {
            for (int col = 0; col < 22; ++col) {
                if (mark[row][col] == '#')
                    Graphics::pixel(x + col, y + row, Color::GOLD);
            }
        }

        Graphics::pixel(x + 17, y + 4, 0x101A28);
    }

    static void draw_background() {
        const int screen_w = (int)Graphics::width;
        const int screen_h = (int)Graphics::height;

        Graphics::gradient_v(
            0, 0, screen_w, screen_h,
            0x142136, 0x080D17
        );

        // Restrained midnight top bar with a fine gold divider.
        Graphics::gradient_v(
            0, 0, screen_w, 36,
            0x22344A, 0x111B2A
        );
        Graphics::rect(0, 35, screen_w, 1, Color::GOLD);

        draw_raven_mark(10, 7);
        Graphics::text(40, 14, "UNIVERSEOS", Color::WHITE);

        Graphics::text(
            screen_w - 115,
            14,
            "KERNEL",
            Color::MUTED
        );

        // The dock uses one quiet gradient and a single metallic accent.
        int dock_width = 220;
        int dock_x = (screen_w - dock_width) / 2;
        int dock_y = screen_h - 52;

        Graphics::gradient_v(
            0, screen_h - 62, screen_w, 62,
            0x101A29, 0x080E18
        );

        Graphics::gradient_v(
            dock_x, dock_y, dock_width, 40,
            0x27384D, 0x121D2C
        );
        Graphics::outline(dock_x, dock_y, dock_width, 40, 0x46556B);
        Graphics::rect(dock_x + 1, dock_y + 1, dock_width - 2, 1,
                       Color::GOLD);

        // Simple, consistent launcher marks rather than bright toy-like tiles.
        Graphics::outline(dock_x + 16, dock_y + 10, 20, 20, Color::GOLD);
        Graphics::rect(dock_x + 23, dock_y + 17, 6, 6, Color::GOLD);
        Graphics::outline(dock_x + 54, dock_y + 10, 20, 20, Color::MUTED);
        Graphics::rect(dock_x + 61, dock_y + 17, 6, 6, Color::MUTED);
        Graphics::outline(dock_x + 92, dock_y + 10, 20, 20, Color::MUTED);
        Graphics::rect(dock_x + 98, dock_y + 17, 8, 6, Color::MUTED);
        Graphics::outline(dock_x + 130, dock_y + 10, 20, 20, Color::MUTED);
        Graphics::rect(dock_x + 138, dock_y + 13, 4, 14, Color::MUTED);
        Graphics::outline(dock_x + 168, dock_y + 10, 20, 20, Color::MUTED);
        Graphics::rect(dock_x + 174, dock_y + 17, 8, 6, Color::MUTED);
    }

    static void draw_window() {
        if (!window_open)
            return;

        Graphics::rect(wx + 5, wy + 5, WW, WH, Color::SHADOW);
        Graphics::gradient_v(
            wx, wy, WW, WH,
            0x172539, 0x0D1522
        );
        Graphics::outline(wx, wy, WW, WH, 0x40516A);

        // Window title bar.
        Graphics::gradient_v(wx, wy, WW, 32, 0x2A3D55, 0x1A293C);
        Graphics::rect(wx, wy + 31, WW, 1, Color::GOLD);

        Graphics::text(
            wx + 13,
            wy + 12,
            "UNIVERSE TERMINAL",
            Color::WHITE
        );

        // Close button.
        Graphics::rect(wx + WW - 25, wy + 8, 12, 12, Color::RED);

        // Welcome.
        Graphics::text(
            wx + 18,
            wy + 52,
            "WELCOME TO UNIVERSEOS",
            Color::GOLD,
            2
        );

        Graphics::text(
            wx + 18,
            wy + 85,
            "YOUR SYSTEM IS RUNNING.",
            Color::MUTED
        );

        Graphics::text(
            wx + 18,
            wy + 105,
            "KEYBOARD AND MOUSE READY.",
            Color::MUTED
        );

        Graphics::text(
            wx + 18,
            wy + 135,
            "TYPE SOMETHING BELOW:",
            Color::WHITE
        );

        // Input box.
        Graphics::rect(
            wx + 16, wy + 153,
            WW - 32, 32,
            Color::INPUT
        );

        Graphics::outline(
            wx + 16, wy + 153,
            WW - 32, 32,
            input_focused ? Color::GOLD : Color::MUTED
        );

        Graphics::text(
            wx + 23,
            wy + 166,
            input,
            Color::WHITE
        );

        Graphics::text(
            wx + 18,
            wy + 205,
            status,
            Color::GOLD
        );

        Graphics::text(
            wx + 18,
            wy + 225,
            "ESC CLOSES OR OPENS WINDOW",
            Color::MUTED
        );
    }

    // Keep a save-under copy of only the window rectangle. Moving, closing or
    // updating the window restores/repaints this area instead of redrawing the
    // entire framebuffer.
    static constexpr int WINDOW_SAVE_W = WW + 5;
    static constexpr int WINDOW_SAVE_H = WH + 5;
    static uint32_t window_under[WINDOW_SAVE_H][WINDOW_SAVE_W] = {};
    static int window_under_x = 0;
    static int window_under_y = 0;
    static bool window_under_valid = false;

    static void restore_window_under() {
        if (!window_under_valid)
            return;

        for (int row = 0; row < WINDOW_SAVE_H; ++row) {
            for (int col = 0; col < WINDOW_SAVE_W; ++col) {
                Graphics::pixel(window_under_x + col,
                                window_under_y + row,
                                window_under[row][col]);
            }
        }

        window_under_valid = false;
    }

    static void capture_window_under() {
        window_under_x = wx;
        window_under_y = wy;

        for (int row = 0; row < WINDOW_SAVE_H; ++row) {
            for (int col = 0; col < WINDOW_SAVE_W; ++col) {
                window_under[row][col] =
                    Graphics::read_pixel(wx + col, wy + row);
            }
        }

        window_under_valid = true;
    }

    static void draw_window_layer() {
        if (!window_open)
            return;

        capture_window_under();
        draw_window();
    }

    static void redraw_window_layer() {
        if (!window_open)
            return;

        restore_window_under();
        draw_window_layer();
    }

    static void render() {
        draw_background();
        if (window_open)
            draw_window_layer();
    }

    static void open_window() {
        window_open = true;
        dragging = false;
        set_status("WINDOW OPENED");
        draw_window_layer();
    }

    static void close_window() {
        restore_window_under();
        window_open = false;
        dragging = false;
        set_status("WINDOW CLOSED");
    }

    static void mouse_event() {
        int mx = Mouse::x;
        int my = Mouse::y;
        bool left_pressed = Mouse::left && !left_was_down;
        left_was_down = Mouse::left;

        int dock_x = ((int)Graphics::width - 220) / 2;
        int dock_y = (int)Graphics::height - 52;

        if (left_pressed && !window_open &&
            inside(mx, my, dock_x + 16, dock_y + 10, 20, 20)) {
            open_window();
        }

        if (!window_open) {
            if (!Mouse::left)
                dragging = false;
            return;
        }

        if (left_pressed) {
            if (inside(mx, my, wx + WW - 29, wy + 4, 24, 24)) {
                close_window();
                return;
            }

            if (inside(mx, my, wx, wy, WW, 32)) {
                dragging = true;
                drag_x = mx - wx;
                drag_y = my - wy;
            } else if (inside(mx, my, wx, wy, WW, WH)) {
                bool next_focus = inside(
                    mx, my,
                    wx + 16, wy + 153,
                    WW - 32, 32
                );

                if (next_focus != input_focused) {
                    input_focused = next_focus;
                    redraw_window_layer();
                }
            }
        }

        if (!Mouse::left)
            dragging = false;

        if (dragging) {
            int old_wx = wx;
            int old_wy = wy;

            wx = mx - drag_x;
            wy = my - drag_y;

            int max_x = (int)Graphics::width - WW;
            int max_y = (int)Graphics::height - WH - 62;

            if (max_x < 0) max_x = 0;
            if (max_y < 36) max_y = 36;

            if (wx < 0) wx = 0;
            if (wy < 36) wy = 36;
            if (wx > max_x) wx = max_x;
            if (wy > max_y) wy = max_y;

            if (wx != old_wx || wy != old_wy)
                redraw_window_layer();
        }
    }

    static void keyboard_event(char c) {
        if (c == 27) {
            if (window_open)
                close_window();
            else
                open_window();

            return;
        }

        if (!window_open || !input_focused)
            return;

        if (c == '\b') {
            if (input_length > 0) {
                input[--input_length] = 0;
            }

            set_status("TEXT EDITED");
            redraw_window_layer();
            return;
        }

        if (c == '\n') {
            set_status("ENTER PRESSED");
            input_length = 0;
            input[0] = 0;
            redraw_window_layer();
            return;
        }

        if (c >= 32 && c <= 126 &&
            input_length < sizeof(input) - 1) {
            input[input_length++] = c;
            input[input_length] = 0;
            set_status("KEYBOARD INPUT RECEIVED");
            redraw_window_layer();
        }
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

// ---------------- KERNEL ENTRY ----------------

extern "C" void kernel_main() {

    Serial::initialize();
    Serial::print("UNIVERSEOS: kernel entry\n");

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

    for (;;) {
        poll_input();
        cpu_pause();
    }
}
