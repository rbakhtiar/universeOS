
#include <stdint.h>
#include <stddef.h>
#include <limine.h>
#include "memory.h"
#include "heap.h"
#include "vmm.h"
#include "task.h"
#include "process.h"
#include "vfs.h"
#include "drivers/ps2.h"
#include "device.h"
#include "pci.h"
#include "block.h"
#include "ata_pio.h"
#include "fat32.h"
#include "gpt.h"
#include "modules/module.h"
#include "modules/core/module_registry/runtime.h"
#include "kernel/interrupts.hpp"
#include "kernel/serial.hpp"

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

USED SECTION(".limine_requests")
static volatile struct limine_memmap_request memory_map_request = {
    .id = LIMINE_MEMMAP_REQUEST,
    .revision = 0
};

USED SECTION(".limine_requests")
static volatile struct limine_hhdm_request hhdm_request = {
    .id = LIMINE_HHDM_REQUEST,
    .revision = 0
};

USED SECTION(".limine_requests_end")
static volatile uint64_t requests_end[2] = {
    0xadc0e0531bb10d03,
    0x9572709f31764c62
};

// ---------------- CPU RELAXATION ----------------

static inline void cpu_pause() {
    asm volatile("pause");
}

static inline void cpu_wait_for_interrupt() {
    asm volatile("hlt" ::: "memory");
}

// ---------------- COLOR PALETTE ----------------

namespace Color {
    constexpr uint32_t BACKGROUND = 0x071A13;
    constexpr uint32_t PANEL      = 0x10271D;
    constexpr uint32_t WINDOW     = 0x10251C;
    constexpr uint32_t TITLEBAR   = 0x193D2E;
    constexpr uint32_t EMERALD    = 0x00D6A0;
    constexpr uint32_t WHITE      = 0xEAF4ED;
    constexpr uint32_t MUTED      = 0x789688;
    constexpr uint32_t GOLD       = 0xD6B66F;
    constexpr uint32_t RED        = 0xD85C5C;
    constexpr uint32_t INPUT      = 0x091A13;
    constexpr uint32_t SHADOW     = 0x030A07;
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

        width = fb->width;
        height = fb->height;
        pitch = fb->pitch;

        return true;
    }

    static void pixel(int x, int y, uint32_t color) {
        if (!fb || x < 0 || y < 0)
            return;

        if ((uint64_t)x >= width || (uint64_t)y >= height)
            return;

        volatile uint32_t* buffer =
            static_cast<volatile uint32_t*>(fb->address);

        buffer[(uint64_t)y * (pitch / 4) + (uint64_t)x] = color;
    }

    static void rect(int x, int y, int w, int h, uint32_t color) {
        if (w <= 0 || h <= 0)
            return;

        int x1 = x < 0 ? 0 : x;
        int y1 = y < 0 ? 0 : y;
        int x2 = x + w;
        int y2 = y + h;

        if (x2 > (int)width) x2 = (int)width;
        if (y2 > (int)height) y2 = (int)height;

        for (int py = y1; py < y2; py++)
            for (int px = x1; px < x2; px++)
                pixel(px, py, color);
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

// ---------------- KEYBOARD ----------------

namespace Keyboard {

    static bool shift = false;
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

        if (key == 0x2A || key == 0x36) {
            shift = !released;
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

        if (flags & 0xC0)
            return false;

        int dx = (int8_t)packet[1];
        int dy = (int8_t)packet[2];

        int old_x = x;
        int old_y = y;

        bool old_left = left;
        bool old_right = right;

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

        return old_x != x || old_y != y ||
               old_left != left || old_right != right;
    }

    static void draw() {
        Graphics::rect(x, y, 2, 16, Color::WHITE);
        Graphics::rect(x, y, 10, 2, Color::WHITE);
        Graphics::rect(x + 2, y + 5, 6, 2, Color::WHITE);
        Graphics::rect(x + 4, y + 9, 4, 2, Color::WHITE);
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

    static void draw_background() {
        Graphics::rect(0, 0,
                       (int)Graphics::width,
                       (int)Graphics::height,
                       Color::BACKGROUND);

        // Top bar.
        Graphics::rect(0, 0, (int)Graphics::width, 36, Color::PANEL);

        Graphics::rect(15, 12, 12, 12, Color::EMERALD);

        Graphics::text(36, 14, "UNIVERSEOS", Color::WHITE);

        Graphics::text(
            (int)Graphics::width - 115,
            14,
            "KERNEL",
            Color::MUTED
        );

        // Dock.
        int dock_width = 220;
        int dock_x = ((int)Graphics::width - dock_width) / 2;
        int dock_y = (int)Graphics::height - 52;

        Graphics::rect(
            0,
            (int)Graphics::height - 62,
            (int)Graphics::width,
            62,
            Color::PANEL
        );

        Graphics::rect(dock_x, dock_y, dock_width, 40, 0x18392B);
        Graphics::outline(dock_x, dock_y, dock_width, 40, 0x315B45);

        Graphics::rect(dock_x + 15, dock_y + 10, 20, 20, Color::EMERALD);
        Graphics::rect(dock_x + 53, dock_y + 10, 20, 20, Color::GOLD);
        Graphics::rect(dock_x + 91, dock_y + 10, 20, 20, Color::WHITE);
        Graphics::rect(dock_x + 129, dock_y + 10, 20, 20, 0x557CA1);
        Graphics::rect(dock_x + 167, dock_y + 10, 20, 20, 0x9C77A8);
    }

    static void draw_window() {
        if (!window_open)
            return;

        Graphics::rect(wx + 5, wy + 5, WW, WH, Color::SHADOW);
        Graphics::rect(wx, wy, WW, WH, Color::WINDOW);
        Graphics::outline(wx, wy, WW, WH, 0x315B45);

        // Window title bar.
        Graphics::rect(wx, wy, WW, 32, Color::TITLEBAR);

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
            Color::EMERALD,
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
            input_focused ? Color::EMERALD : Color::MUTED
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

    static void render() {
        draw_background();
        draw_window();
        Mouse::draw();
    }

    static void open_window() {
        window_open = true;
        dragging = false;
        set_status("WINDOW OPENED");
    }

    static void close_window() {
        window_open = false;
        dragging = false;
        set_status("WINDOW CLOSED");
    }

    static void mouse_event() {
        int mx = Mouse::x;
        int my = Mouse::y;

        int dock_x = ((int)Graphics::width - 220) / 2;
        int dock_y = (int)Graphics::height - 52;

        if (!window_open && Mouse::left &&
            inside(mx, my, dock_x + 15, dock_y + 10, 20, 20)) {
            open_window();
        }

        if (!window_open)
            return;

        if (Mouse::left && !dragging) {
            if (inside(mx, my, wx + WW - 29, wy + 4, 24, 24)) {
                close_window();
                return;
            }

            if (inside(mx, my, wx, wy, WW, 32)) {
                dragging = true;
                drag_x = mx - wx;
                drag_y = my - wy;
            } else if (inside(mx, my, wx, wy, WW, WH)) {
                input_focused = inside(
                    mx, my,
                    wx + 16, wy + 153,
                    WW - 32, 32
                );
            }
        }

        if (!Mouse::left)
            dragging = false;

        if (dragging) {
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
        }
    }

    static bool text_equals(const char* left, const char* right) {
        if (!left || !right) return false;
        size_t i = 0;
        while (left[i] && right[i] && left[i] == right[i]) ++i;
        return left[i] == '\0' && right[i] == '\0';
    }

    static bool text_starts_with(const char* value, const char* prefix) {
        if (!value || !prefix) return false;
        size_t i = 0;
        while (prefix[i]) {
            if (value[i] != prefix[i]) return false;
            ++i;
        }
        return true;
    }

    static void append_number(char* output, size_t capacity, uint64_t value) {
        if (!output || capacity == 0) return;
        char digits[21];
        size_t count = 0;
        do {
            digits[count++] = static_cast<char>('0' + (value % 10));
            value /= 10;
        } while (value && count < sizeof(digits));
        size_t position = 0;
        while (count && position + 1 < capacity)
            output[position++] = digits[--count];
        output[position] = '\0';
    }

    static void execute_command() {
        if (input_length == 0) {
            set_status("EMPTY COMMAND");
            return;
        }
        if (text_equals(input, "help")) {
            set_status("HELP: help uname meminfo uptime devices modules module-status ls cat write mkdir touch echo clear");
            return;
        }
        if (text_equals(input, "uname")) {
            set_status("UniverseOS x86_64 Limine kernel");
            return;
        }
        if (text_equals(input, "meminfo")) {
            char message[64] = "FREE PAGES: ";
            append_number(message + 12, sizeof(message) - 12,
                          universe_memory_free_pages());
            size_t position = 12;
            while (message[position]) ++position;
            const char suffix[] = " / ";
            for (size_t i = 0; i < sizeof(suffix); ++i)
                message[position++] = suffix[i];
            append_number(message + position, sizeof(message) - position,
                          universe_memory_total_pages());
            set_status(message);
            return;
        }
        if (text_equals(input, "uptime")) {
            char message[64] = "UPTIME: ";
            append_number(message + 8, sizeof(message) - 8,
                          universe::interrupts::timer_ticks() / 100);
            size_t position = 8;
            while (message[position]) ++position;
            const char suffix[] = " SECONDS";
            for (size_t i = 0; i < sizeof(suffix); ++i)
                message[position++] = suffix[i];
            set_status(message);
            return;
        }
        if (text_equals(input, "devices")) {
            set_status("DEVICES: serial0 framebuffer0 pit0 ps2-controller");
            return;
        }
        if (text_equals(input, "modules")) {
            size_t count = 0;
            const UniverseModuleDescriptor *const *catalog =
                universe_module_catalog(&count);

            if (!catalog || count != UNIVERSE_MODULE_EXPECTED_COUNT) {
                set_status("MODULE CATALOG INVALID");
                return;
            }

            size_t active = 0;
            size_t experimental = 0;
            size_t planned = 0;

            for (size_t i = 0; i < count; ++i) {
                if (!catalog[i])
                    continue;

                if (catalog[i]->state == UNIVERSE_MODULE_ACTIVE)
                    ++active;
                else if (catalog[i]->state == UNIVERSE_MODULE_EXPERIMENTAL)
                    ++experimental;
                else if (catalog[i]->state == UNIVERSE_MODULE_PLANNED)
                    ++planned;
            }

            char message[64] = "MODULES: ";
            size_t position = 9;
            append_number(message + position, sizeof(message) - position, count);
            while (message[position])
                ++position;

            const char* labels[] = {" A:", " E:", " P:"};
            const size_t values[] = {active, experimental, planned};

            for (size_t i = 0; i < 3; ++i) {
                for (size_t j = 0; labels[i][j]; ++j)
                    message[position++] = labels[i][j];
                message[position] = '\0';
                append_number(message + position, sizeof(message) - position,
                              values[i]);
                while (message[position])
                    ++position;
            }

            set_status(message);
            return;
        }
        if (text_equals(input, "module-status")) {
            const size_t ready =
                universe_module_runtime_count(UNIVERSE_MODULE_RUNTIME_READY);
            const size_t bound = universe_module_runtime_bound_count();
            const size_t failed =
                universe_module_runtime_count(UNIVERSE_MODULE_RUNTIME_FAILED);

            char message[64] = "RUNTIME READY ";
            size_t position = 14;
            append_number(message + position, sizeof(message) - position, ready);
            while (message[position]) ++position;

            message[position++] = '/';
            message[position] = '\0';
            append_number(message + position, sizeof(message) - position, bound);
            while (message[position]) ++position;

            const char failed_label[] = " FAILED ";
            for (size_t i = 0; i < sizeof(failed_label); ++i)
                message[position++] = failed_label[i];

            append_number(message + position, sizeof(message) - position, failed);
            set_status(message);
            return;
        }

        if (text_equals(input, "clear")) {
            set_status("TERMINAL STATUS CLEARED");
            return;
        }
        if (text_starts_with(input, "echo ")) {
            set_status(input + 5);
            return;
        }
        if (text_equals(input, "ls") || text_starts_with(input, "ls ")) {
            const char* path = text_equals(input, "ls") ? "/" : input + 3;
            char listing[sizeof(status)] = {};
            int64_t listed = universe_vfs_list(path, listing, sizeof(listing));
            if (listed < 0 || listing[0] == '\0')
                listed = universe_fat32_list_directory(
                    path, listing, sizeof(listing));
            if (listed < 0)
                set_status("LS: PATH INVALID OR LIST TOO LONG");
            else if (listing[0] == '\0')
                set_status("DIRECTORY EMPTY");
            else
                set_status(listing);
            return;
        }
        if (text_starts_with(input, "cat ")) {
            char contents[sizeof(status)] = {};
            int64_t count = universe_vfs_read(
                input + 4, 0, contents, sizeof(contents) - 1);
            if (count < 0)
                count = universe_fat32_read_file(
                    input + 4, 0, contents, sizeof(contents) - 1);
            if (count < 0) {
                set_status("CAT: FILE NOT FOUND");
                return;
            }
            if (count == 0) {
                set_status("FILE EMPTY");
                return;
            }
            for (int64_t i = 0; i < count; ++i) {
                const unsigned char c = static_cast<unsigned char>(contents[i]);
                if (c < 32 || c > 126) contents[i] = '.';
            }
            contents[count] = '\0';
            set_status(contents);
            return;
        }
        if (text_starts_with(input, "mkdir ")) {
            set_status(universe_vfs_mkdir(input + 6) ?
                       "DIRECTORY CREATED" : "MKDIR: FAILED");
            return;
        }
        if (text_starts_with(input, "touch ")) {
            set_status(universe_vfs_create_file(input + 6) ?
                       "FILE CREATED" : "TOUCH: FAILED");
            return;
        }
        if (text_starts_with(input, "write ")) {
            const char* arguments = input + 6;
            size_t path_length = 0;
            while (arguments[path_length] && arguments[path_length] != ' ')
                ++path_length;

            if (path_length == 0 || arguments[path_length] == '\0' ||
                path_length >= 96) {
                set_status("WRITE: USE write /path text");
                return;
            }

            char path[96];
            for (size_t i = 0; i < path_length; ++i)
                path[i] = arguments[i];
            path[path_length] = '\0';

            const char* data = arguments + path_length + 1;
            uint64_t existing_size = 0;
            if (!universe_vfs_get_size(path, &existing_size) &&
                !universe_vfs_create_file(path)) {
                set_status("WRITE: FILE CREATE FAILED");
                return;
            }

            size_t data_length = 0;
            while (data[data_length]) ++data_length;
            if (!universe_vfs_truncate(path, 0)) {
                set_status("WRITE: TRUNCATE FAILED");
                return;
            }

            const int64_t written =
                universe_vfs_write(path, 0, data, data_length);
            set_status(written == static_cast<int64_t>(data_length) ?
                       "FILE WRITTEN" : "WRITE: FAILED");
            return;
        }

        set_status("UNKNOWN COMMAND - TYPE help");
    }

    static bool shell_self_test() {
        const char* commands[] = {
            "help", "modules", "ls /etc", "write /etc/shell.txt ready",
            "cat /etc/shell.txt"
        };
        const char* expected[] = {
            "HELP:", "MODULES: 100", "boot.txt", "FILE WRITTEN", "ready"
        };

        for (size_t command_index = 0; command_index < 5; ++command_index) {
            size_t length = 0;
            while (commands[command_index][length] &&
                   length < sizeof(input) - 1) {
                input[length] = commands[command_index][length];
                ++length;
            }
            input[length] = '\0';
            input_length = length;

            universe::serial::print("[UniverseOS] shell self-test command ");
            universe::serial::print_dec(command_index + 1);
            universe::serial::print(": ");
            universe::serial::print(commands[command_index]);
            universe::serial::print("\n");

            execute_command();

            universe::serial::print("[UniverseOS] shell self-test result: ");
            universe::serial::print(status);
            universe::serial::print("\n");

            if (!text_starts_with(status, expected[command_index]))
                return false;
        }

        input_length = 0;
        input[0] = '\0';
        return true;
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
            return;
        }

        if (c == '\n') {
            execute_command();
            input_length = 0;
            input[0] = 0;
            return;
        }

        if (c >= 32 && c <= 126 &&
            input_length < 54) {
            input[input_length++] = c;
            input[input_length] = 0;
            set_status("KEYBOARD INPUT RECEIVED");
        }
    }
}

// ---------------- DEVICE REGISTRY ADAPTERS ----------------

static int serial_device_write(void*, const void* buffer, size_t size) {
    if (!buffer && size != 0) return 0;
    const char* bytes = static_cast<const char*>(buffer);
    for (size_t i = 0; i < size; ++i) universe::serial::write(bytes[i]);
    return 1;
}

static int timer_device_read(void*, void* buffer, size_t size) {
    if (!buffer || size < sizeof(uint64_t)) return 0;
    *static_cast<uint64_t*>(buffer) = universe::interrupts::timer_ticks();
    return 1;
}

static int ps2_device_read(void* context, void* buffer, size_t size) {
    return universe_ps2_read_event(context, buffer, size);
}

static bool initialize_device_registry() {
    universe_device_registry_init();
    if (!universe_device_register("serial0", UNIVERSE_DEVICE_CONSOLE,
            UNIVERSE_DEVICE_ONLINE, nullptr, nullptr,
            serial_device_write, nullptr)) return false;
    if (!universe_device_register("framebuffer0", UNIVERSE_DEVICE_DISPLAY,
            UNIVERSE_DEVICE_ONLINE, nullptr, nullptr, nullptr, nullptr)) return false;
    if (!universe_device_register("pit0", UNIVERSE_DEVICE_TIMER,
            UNIVERSE_DEVICE_OFFLINE, nullptr, timer_device_read, nullptr, nullptr)) return false;
    if (!universe_device_register("ps2-controller", UNIVERSE_DEVICE_INPUT,
            UNIVERSE_DEVICE_DEGRADED, nullptr, ps2_device_read, nullptr, nullptr)) return false;
    return true;
}

// ---------------- INPUT POLLING ----------------

static bool poll_input() {
    bool changed = false;
    UniversePs2Event event = {};
    while (universe_device_read("ps2-controller", &event, sizeof(event))) {
        if (event.source) {
            if (Mouse::process(event.value)) {
                Desktop::mouse_event();
                changed = true;
            }
        } else {
            char c = Keyboard::process(event.value);
            if (c) {
                Desktop::keyboard_event(c);
                changed = true;
            }
        }
    }
    return changed;
}

// ---------------- PHYSICAL MEMORY INITIALIZATION ----------------

static bool initialize_physical_memory() {
    limine_memmap_response* response = memory_map_request.response;
    limine_hhdm_response* hhdm = hhdm_request.response;

    if (!response || !response->entries || response->entry_count == 0 || !hhdm)
        return false;

    universe_memory_init();
    universe_memory_set_hhdm_offset(hhdm->offset);

    for (uint64_t i = 0; i < response->entry_count; ++i) {
        limine_memmap_entry* entry = response->entries[i];

        if (entry && entry->type == LIMINE_MEMMAP_USABLE)
            universe_memory_add_region(entry->base, entry->length);
    }

    return universe_memory_total_pages() != 0;
}

// ---------------- COOPERATIVE KERNEL TASK TEST ----------------

static uint64_t scheduler_task_a_runs = 0;
static uint64_t scheduler_task_b_runs = 0;

static void scheduler_task_a(void*) {
    for (uint32_t i = 0; i < 4; ++i) {
        ++scheduler_task_a_runs;
        universe_task_yield();
    }
}

static void scheduler_task_b(void*) {
    for (uint32_t i = 0; i < 4; ++i) {
        ++scheduler_task_b_runs;
        universe_task_yield();
    }
}

static volatile uint32_t timer_callback_count = 0;
static void kernel_timer_callback(void*) {
    timer_callback_count = timer_callback_count + 1;
}

// ---------------- KERNEL ENTRY ----------------

extern "C" void kernel_main() {

    universe::serial::initialize();
    universe::serial::print("\n[UniverseOS] kernel entry reached\n");

    if (!universe::interrupts::initialize()) {
        universe::serial::print("[UniverseOS] IDT initialization failed\n");
        for (;;) {
            cpu_pause();
        }
    }

    universe::serial::print("[UniverseOS] IDT installed; IRQs remain disabled\n");

    if (!Graphics::initialize()) {
        universe::serial::print("[UniverseOS] framebuffer unavailable\n");
        for (;;) {
            cpu_pause();
        }
    }

    if (!initialize_physical_memory()) {
        universe::serial::print("[UniverseOS] memory map or HHDM unavailable\n");
        for (;;) {
            cpu_pause();
        }
    }

    universe_heap_init();

    void* heap_probe = universe_kmalloc(64);
    if (!heap_probe) {
        universe::serial::print("[UniverseOS] kernel heap allocation failed\n");
        for (;;) {
            cpu_pause();
        }
    }

    volatile uint8_t* heap_probe_bytes =
        static_cast<volatile uint8_t*>(heap_probe);
    heap_probe_bytes[0] = 0xA5;
    heap_probe_bytes[63] = 0x5A;

    if (heap_probe_bytes[0] != 0xA5 ||
        heap_probe_bytes[63] != 0x5A ||
        !universe_kfree(heap_probe)) {
        universe::serial::print("[UniverseOS] kernel heap self-test failed\n");
        for (;;) {
            cpu_pause();
        }
    }

    universe::serial::print("[UniverseOS] kernel heap online\n");

    if (!universe_vmm_init()) {
        universe::serial::print("[UniverseOS] virtual memory manager init failed\n");
        for (;;) {
            cpu_pause();
        }
    }

    constexpr uint64_t VMM_PROBE_VIRTUAL = 0x0000400000000000ULL;
    uint64_t existing_mapping = 0;

    if (universe_vmm_translate(VMM_PROBE_VIRTUAL, &existing_mapping)) {
        universe::serial::print("[UniverseOS] VMM probe address already mapped\n");
        for (;;) {
            cpu_pause();
        }
    }

    const uint64_t vmm_probe_physical = universe_page_alloc_zero();
    if (!vmm_probe_physical ||
        !universe_vmm_map_page(VMM_PROBE_VIRTUAL,
                               vmm_probe_physical,
                               UNIVERSE_VMM_WRITE)) {
        universe::serial::print("[UniverseOS] VMM page-map self-test failed\n");
        for (;;) {
            cpu_pause();
        }
    }

    volatile uint64_t* vmm_probe =
        reinterpret_cast<volatile uint64_t*>(VMM_PROBE_VIRTUAL);
    vmm_probe[0] = 0x554E495645525345ULL;
    vmm_probe[511] = 0x4F535F564D4D5F31ULL;

    uint64_t translated = 0;
    const bool vmm_valid =
        vmm_probe[0] == 0x554E495645525345ULL &&
        vmm_probe[511] == 0x4F535F564D4D5F31ULL &&
        universe_vmm_translate(VMM_PROBE_VIRTUAL + 0x123, &translated) &&
        translated == vmm_probe_physical + 0x123;

    uint64_t unmapped_physical = 0;
    const bool unmapped =
        universe_vmm_unmap_page(VMM_PROBE_VIRTUAL, &unmapped_physical) &&
        unmapped_physical == vmm_probe_physical &&
        !universe_vmm_translate(VMM_PROBE_VIRTUAL, &translated);

    if (!vmm_valid || !unmapped ||
        !universe_page_free(vmm_probe_physical)) {
        universe::serial::print("[UniverseOS] VMM page-map self-test failed\n");
        for (;;) {
            cpu_pause();
        }
    }

    universe::serial::print("[UniverseOS] virtual memory manager online\n");

    if (!universe_process_init()) {
        universe::serial::print("[UniverseOS] process manager initialization failed\n");
        for (;;) {
            cpu_pause();
        }
    }
    universe::serial::print("[UniverseOS] process manager online\n");

    universe_task_init();
    if (!universe_task_create(scheduler_task_a, nullptr) ||
        !universe_task_create(scheduler_task_b, nullptr)) {
        universe::serial::print("[UniverseOS] task creation failed\n");
        for (;;) {
            cpu_pause();
        }
    }

    universe_task_run_until_idle();

    if (scheduler_task_a_runs != 4 || scheduler_task_b_runs != 4 ||
        universe_task_current_id() != 0) {
        universe::serial::print("[UniverseOS] cooperative scheduler self-test failed\n");
        for (;;) {
            cpu_pause();
        }
    }

    /*
     * Reuse every task slot after completion. This exercises reaping from the
     * real kernel stack and catches stale/unfinished task records at boot.
     */
    for (uint32_t i = 0; i < 8; ++i) {
        if (!universe_task_create(scheduler_task_a, nullptr)) {
            universe::serial::print("[UniverseOS] scheduler slot reuse failed\n");
            for (;;) cpu_pause();
        }
    }

    if (universe_task_create(scheduler_task_a, nullptr)) {
        universe::serial::print("[UniverseOS] scheduler capacity check failed\n");
        for (;;) cpu_pause();
    }

    universe_task_run_until_idle();

    if (scheduler_task_a_runs != 36 || scheduler_task_b_runs != 4 ||
        universe_task_current_id() != 0) {
        universe::serial::print("[UniverseOS] scheduler reuse self-test failed\n");
        for (;;) cpu_pause();
    }

    universe::serial::print("[UniverseOS] cooperative scheduler online\n");

    static const char vfs_message[] = "UniverseOS RAM filesystem is operational.";
    char vfs_readback[sizeof(vfs_message)];

    if (!universe_vfs_init() ||
        !universe_vfs_mkdir("/etc") ||
        !universe_vfs_create_file("/etc/boot.txt") ||
        universe_vfs_write("/etc/boot.txt", 0,
                           vfs_message, sizeof(vfs_message)) !=
                           (int64_t)sizeof(vfs_message) ||
        universe_vfs_read("/etc/boot.txt", 0,
                          vfs_readback, sizeof(vfs_readback)) !=
                          (int64_t)sizeof(vfs_message)) {
        universe::serial::print("[UniverseOS] VFS self-test failed\n");
        for (;;) {
            cpu_pause();
        }
    }

    bool vfs_matches = true;
    for (size_t i = 0; i < sizeof(vfs_message); ++i) {
        if (vfs_readback[i] != vfs_message[i])
            vfs_matches = false;
    }

    if (!vfs_matches) {
        universe::serial::print("[UniverseOS] VFS data verification failed\n");
        for (;;) {
            cpu_pause();
        }
    }

    universe::serial::print("[UniverseOS] RAM filesystem online\n");

    if (!Desktop::shell_self_test()) {
        universe::serial::print("[UniverseOS] shell self-test failed\n");
        for (;;) cpu_pause();
    }
    universe::serial::print("[UniverseOS] shell ready\n");

    universe::serial::print("[UniverseOS] physical memory manager online; managed pages=");
    universe::serial::print_dec(universe_memory_total_pages());
    universe::serial::print(", free pages=");
    universe::serial::print_dec(universe_memory_free_pages());
    universe::serial::print("\n");

    if (!initialize_device_registry()) {
        universe::serial::print("[UniverseOS] device registry initialization failed\n");
        for (;;) cpu_pause();
    }
    universe::serial::print("[UniverseOS] device registry online; devices=");
    universe::serial::print_dec(universe_device_count());
    universe::serial::print("\n");

    if (!universe_block_init()) {
        universe::serial::print("[UniverseOS] block registry initialization failed\\n");
        for (;;) cpu_pause();
    }
    universe::serial::print("[UniverseOS] block-device registry initialized\\n");

    const uint32_t pci_count = universe_pci_scan();
    const int ata_count = universe_ata_pio_init();
    universe::serial::print("[UniverseOS] legacy ATA PIO devices=");
    universe::serial::print_dec(ata_count < 0 ? 0U : (uint64_t)ata_count);
    universe::serial::print("\n");
    bool fat32_mounted = false;
    if (ata_count > 0) {
        for (uint32_t disk_index = 0;
             disk_index < static_cast<uint32_t>(ata_count) && !fat32_mounted;
             ++disk_index) {
            uint32_t block_id = 0;
            if (!universe_ata_pio_get_device_id(disk_index, &block_id))
                continue;

            if (universe_fat32_mount(block_id)) {
                fat32_mounted = true;
                break;
            }
            if (!universe_gpt_scan(block_id))
                continue;

            const uint32_t partition_count = universe_gpt_count();
            for (uint32_t partition_index = 0;
                 partition_index < partition_count && !fat32_mounted;
                 ++partition_index) {
                UniverseGptPartition partition = {};
                if (!universe_gpt_get(partition_index, &partition) ||
                    partition.last_lba < partition.first_lba)
                    continue;
                const uint64_t sectors =
                    partition.last_lba - partition.first_lba + 1ULL;
                fat32_mounted = universe_fat32_mount_partition(
                    block_id, partition.first_lba, sectors) != 0;
            }
        }
    }
    universe::serial::print(fat32_mounted ?
        "[UniverseOS] FAT32 volume mounted\n" :
        "[UniverseOS] no mountable FAT32 volume found\n");

    universe::serial::print("[UniverseOS] PCI scan complete; devices=");
    universe::serial::print_dec(pci_count);
    universe::serial::print("\n");
    for (uint32_t i = 0; i < pci_count; ++i) {
        UniversePciDevice pci = {};
        if (!universe_pci_get(i, &pci)) continue;
        universe::serial::print("[UniverseOS] PCI ");
        universe::serial::print_dec(pci.bus);
        universe::serial::print(":");
        universe::serial::print_dec(pci.device);
        universe::serial::print(".");
        universe::serial::print_dec(pci.function);
        universe::serial::print(" id=");
        universe::serial::print_hex(pci.vendor_id);
        universe::serial::print(":");
        universe::serial::print_hex(pci.device_id);
        universe::serial::print(" class=");
        universe::serial::print_hex(pci.class_code);
        universe::serial::print(":");
        universe::serial::print_hex(pci.subclass);
        universe::serial::print("\n");
    }

    size_t module_count = 0;
    const UniverseModuleDescriptor *const *modules =
        universe_module_catalog(&module_count);
    size_t active_modules = 0;
    size_t experimental_modules = 0;
    size_t planned_modules = 0;

    if (!modules || module_count != UNIVERSE_MODULE_EXPECTED_COUNT) {
        universe::serial::print("[UniverseOS] module catalogue validation failed\n");
        for (;;) cpu_pause();
    }

    for (size_t i = 0; i < module_count; ++i) {
        if (!modules[i] || !modules[i]->id || !modules[i]->module_path) {
            universe::serial::print("[UniverseOS] invalid module descriptor\n");
            for (;;) cpu_pause();
        }

        if (modules[i]->state == UNIVERSE_MODULE_ACTIVE)
            ++active_modules;
        else if (modules[i]->state == UNIVERSE_MODULE_EXPERIMENTAL)
            ++experimental_modules;
        else if (modules[i]->state == UNIVERSE_MODULE_PLANNED)
            ++planned_modules;
        else {
            universe::serial::print("[UniverseOS] unknown module state\n");
            for (;;) cpu_pause();
        }
    }

    universe::serial::print("[UniverseOS] 100-module catalogue online; active=");
    universe::serial::print_dec(active_modules);
    universe::serial::print(", experimental=");
    universe::serial::print_dec(experimental_modules);
    universe::serial::print(", planned=");
    universe::serial::print_dec(planned_modules);
    universe::serial::print("\n");

    Desktop::initialize();
    Desktop::set_status("KERNEL HEAP ONLINE");
    Mouse::initialize_position();

    if (universe_ps2_initialize_mouse()) {
        universe_device_set_state("ps2-controller", UNIVERSE_DEVICE_ONLINE);
        universe::serial::print("[UniverseOS] PS/2 mouse driver ready\n");
    } else {
        universe_device_set_state("ps2-controller", UNIVERSE_DEVICE_DEGRADED);
        universe::serial::print("[UniverseOS] PS/2 mouse unavailable; keyboard polling remains active\n");
    }

    // Draw the desktop once.
    Desktop::render();

    if (!universe::interrupts::register_irq_handler(
            0, kernel_timer_callback, nullptr)) {
        universe::serial::print("[UniverseOS] timer IRQ handler registration failed\n");
        for (;;) cpu_pause();
    }

    if (!universe::interrupts::enable_timer()) {
        universe::serial::print("[UniverseOS] PIT timer setup failed\n");
        for (;;) {
            cpu_pause();
        }
    }

    /* Wait for real periodic PIT interrupts before entering the desktop loop. */
    while (universe::interrupts::timer_ticks() < 3 || timer_callback_count < 3)
        cpu_wait_for_interrupt();

    universe_device_set_state("pit0", UNIVERSE_DEVICE_ONLINE);
    universe::serial::print("[UniverseOS] timer IRQ online; callback verified; ticks=");
    universe::serial::print_dec(universe::interrupts::timer_ticks());
    universe::serial::print("\n");

    if (!universe_module_runtime_init() ||
        !universe_module_runtime_register("core.boot", &universe_module_ops_core_boot) ||
        !universe_module_runtime_register("core.module_registry", &universe_module_ops_core_module_registry) ||
        !universe_module_runtime_register("core.interrupts", &universe_module_ops_core_interrupts) ||
        !universe_module_runtime_register("core.clock", &universe_module_ops_core_clock) ||
        !universe_module_runtime_register("core.scheduler", &universe_module_ops_core_scheduler) ||
        !universe_module_runtime_register("memory.physical", &universe_module_ops_memory_physical) ||
        !universe_module_runtime_register("memory.virtual", &universe_module_ops_memory_virtual) ||
        !universe_module_runtime_register("memory.heap", &universe_module_ops_memory_heap) ||
        !universe_module_runtime_register("storage.block", &universe_module_ops_storage_block) ||
        !universe_module_runtime_register("storage.ramfs", &universe_module_ops_storage_ramfs) ||
        !universe_module_runtime_register("drivers.ps2", &universe_module_ops_drivers_ps2) ||
        !universe_module_runtime_start_all()) {
        universe::serial::print("[UniverseOS] module runtime startup failed\n");
        for (;;) cpu_pause();
    }

    const size_t runtime_ready =
        universe_module_runtime_count(UNIVERSE_MODULE_RUNTIME_READY);
    const size_t runtime_bound =
        universe_module_runtime_bound_count();

    if (runtime_ready != 11 || runtime_bound != 11) {
        universe::serial::print("[UniverseOS] module runtime validation failed\n");
        for (;;) cpu_pause();
    }

    universe::serial::print("[UniverseOS] block-device layer online; devices=");
    universe::serial::print_dec(universe_block_count());
    universe::serial::print("\n");

    universe::serial::print("[UniverseOS] module runtime online; ready=");
    universe::serial::print_dec(runtime_ready);
    universe::serial::print("/");
    universe::serial::print_dec(module_count);
    universe::serial::print("\n");

    // Dirty-rendering loop.
    // No full-screen redraw while the system is idle.
    for (;;) {
        if (poll_input())
            Desktop::render();

        /* PIT IRQ wakes the CPU every 10 ms while input remains polled. */
        cpu_wait_for_interrupt();
    }
}
