
#include <stdint.h>
#include <stddef.h>
#include <limine.h>

// ============================================================
// UNIVERSEOS — GRAPHICAL KERNEL
// Text rendering, PS/2 keyboard, PS/2 mouse, cursor and windows
// ============================================================

// ---------------- LIMINE REQUESTS ----------------

#define USED __attribute__((used))
#define SECTION(x) __attribute__((section(x)))

USED SECTION(".limine_requests_start")
static volatile LIMINE_REQUESTS_START_MARKER;

USED SECTION(".limine_requests")
static volatile LIMINE_BASE_REVISION(3);

USED SECTION(".limine_requests")
static volatile struct limine_framebuffer_request framebuffer_request = {
    .id = LIMINE_FRAMEBUFFER_REQUEST,
    .revision = 0
};

USED SECTION(".limine_requests_end")
static volatile LIMINE_REQUESTS_END_MARKER;

// ---------------- PORT I/O ----------------

static inline uint8_t inb(uint16_t port) {
    uint8_t value;
    asm volatile("inb %1, %0" : "=a"(value) : "Nd"(port));
    return value;
}

static inline void outb(uint16_t port, uint8_t value) {
    asm volatile("outb %0, %1" : : "a"(value), "Nd"(port));
}

static inline void io_wait() {
    outb(0x80, 0);
}

static void pause_cpu() {
    asm volatile("pause");
}

// ---------------- COLORS ----------------

namespace Colors {
    constexpr uint32_t BLACK       = 0x050D0A;
    constexpr uint32_t BACKGROUND  = 0x071A13;
    constexpr uint32_t PANEL       = 0x10271D;
    constexpr uint32_t WINDOW      = 0x10251C;
    constexpr uint32_t TITLEBAR    = 0x193D2E;
    constexpr uint32_t EMERALD     = 0x00D6A0;
    constexpr uint32_t LIGHT_GREEN = 0x9CC8B4;
    constexpr uint32_t WHITE       = 0xEAF4ED;
    constexpr uint32_t MUTED       = 0x729181;
    constexpr uint32_t GOLD        = 0xD6B66F;
    constexpr uint32_t RED         = 0xD85C5C;
    constexpr uint32_t INPUT       = 0x091A13;
}

// ---------------- FRAMEBUFFER ----------------

namespace Graphics {

    static limine_framebuffer* fb = nullptr;

    static uint64_t width = 0;
    static uint64_t height = 0;
    static uint64_t pitch = 0;

    static bool initialize() {
        if (!framebuffer_request.response)
            return false;

        if (framebuffer_request.response->framebuffer_count == 0)
            return false;

        fb = framebuffer_request.response->framebuffers[0];

        if (!fb || !fb->address)
            return false;

        width = fb->width;
        height = fb->height;
        pitch = fb->pitch;

        return fb->bpp == 32;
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

    static void rectangle(
        int x, int y,
        int w, int h,
        uint32_t color
    ) {
        if (w <= 0 || h <= 0)
            return;

        for (int py = y; py < y + h; py++) {
            for (int px = x; px < x + w; px++) {
                pixel(px, py, color);
            }
        }
    }

    static void outline(
        int x, int y,
        int w, int h,
        uint32_t color
    ) {
        rectangle(x, y, w, 1, color);
        rectangle(x, y + h - 1, w, 1, color);
        rectangle(x, y, 1, h, color);
        rectangle(x + w - 1, y, 1, h, color);
    }

    // ---------------- 5x7 FONT ----------------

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
        static const uint8_t W[5] = {0x3F,0x40,0x38,0x40,0x3F};
        static const uint8_t X[5] = {0x63,0x14,0x08,0x14,0x63};
        static const uint8_t Y[5] = {0x07,0x08,0x70,0x08,0x07};
        static const uint8_t Z[5] = {0x61,0x51,0x49,0x45,0x43};

        static const uint8_t N0[5] = {0x3E,0x45,0x49,0x51,0x3E};
        static const uint8_t N1[5] = {0x00,0x21,0x7F,0x01,0x00};
        static const uint8_t N2[5] = {0x23,0x45,0x49,0x51,0x21};
        static const uint8_t N3[5] = {0x42,0x41,0x51,0x69,0x46};
        static const uint8_t N4[5] = {0x0C,0x14,0x24,0x7F,0x04};
        static const uint8_t N5[5] = {0x72,0x51,0x51,0x51,0x4E};
        static const uint8_t N6[5] = {0x1E,0x29,0x49,0x49,0x06};
        static const uint8_t N7[5] = {0x40,0x47,0x48,0x50,0x60};
        static const uint8_t N8[5] = {0x36,0x49,0x49,0x49,0x36};
        static const uint8_t N9[5] = {0x30,0x49,0x49,0x4A,0x3C};

        static const uint8_t DOT[5] = {0,0x60,0x60,0,0};
        static const uint8_t COMMA[5] = {0,0x40,0x60,0,0};
        static const uint8_t COLON[5] = {0,0x36,0x36,0,0};
        static const uint8_t DASH[5] = {0x08,0x08,0x08,0x08,0x08};
        static const uint8_t EXCL[5] = {0,0,0x5F,0,0};
        static const uint8_t QUESTION[5] = {0x02,0x01,0x51,0x09,0x06};
        static const uint8_t SLASH[5] = {0x20,0x10,0x08,0x04,0x02};

        if (c >= 'a' && c <= 'z')
            c -= 32;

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

            case '0': return N0; case '1': return N1;
            case '2': return N2; case '3': return N3;
            case '4': return N4; case '5': return N5;
            case '6': return N6; case '7': return N7;
            case '8': return N8; case '9': return N9;

            case '.': return DOT;
            case ',': return COMMA;
            case ':': return COLON;
            case '-': return DASH;
            case '!': return EXCL;
            case '?': return QUESTION;
            case '/': return SLASH;
            default: return blank;
        }
    }

    static void character(
        int x, int y,
        char c,
        uint32_t color,
        int scale = 1
    ) {
        const uint8_t* data = glyph(c);

        for (int col = 0; col < 5; col++) {
            for (int row = 0; row < 7; row++) {
                if (data[col] & (1 << row)) {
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
    }

    static void text(
        int x, int y,
        const char* value,
        uint32_t color,
        int scale = 1
    ) {
        if (!value) return;

        int start_x = x;

        for (size_t i = 0; value[i]; i++) {
            if (value[i] == '\n') {
                y += 10 * scale;
                x = start_x;
                continue;
            }

            character(x, y, value[i], color, scale);
            x += 6 * scale;
        }
    }
}

// ---------------- PS/2 CONTROLLER ----------------

namespace PS2 {

    static constexpr uint16_t DATA = 0x60;
    static constexpr uint16_t STATUS = 0x64;
    static constexpr uint16_t COMMAND = 0x64;

    static bool available = false;

    static bool wait_input() {
        for (int i = 0; i < 100000; i++) {
            if (!(inb(STATUS) & 2))
                return true;
            pause_cpu();
        }
        return false;
    }

    static bool wait_output() {
        for (int i = 0; i < 100000; i++) {
            if (inb(STATUS) & 1)
                return true;
            pause_cpu();
        }
        return false;
    }

    static void command(uint8_t value) {
        if (wait_input())
            outb(COMMAND, value);
    }

    static void write_data(uint8_t value) {
        if (wait_input())
            outb(DATA, value);
    }

    static bool read_data(uint8_t& value) {
        if (!wait_output())
            return false;

        value = inb(DATA);
        return true;
    }

    static void mouse_write(uint8_t value) {
        command(0xD4);
        write_data(value);
    }

    static void initialize() {
        // Enable auxiliary PS/2 device.
        command(0xA8);

        // Disable mouse streaming while configuring.
        mouse_write(0xF5);

        uint8_t response = 0;

        // Reset mouse defaults.
        mouse_write(0xF6);
        read_data(response);

        // Enable mouse streaming.
        mouse_write(0xF4);
        read_data(response);

        available = true;
    }

}

// ---------------- KEYBOARD ----------------

namespace Keyboard {

    static bool shift = false;
    static bool caps = false;
    static bool control = false;
    static bool alt = false;

    static bool key_pressed[256] = {};

    static char translate(uint8_t code) {
        static const char normal[128] = {
            0, 27,
            '1','2','3','4','5','6','7','8','9','0',
            '-','=',
            '\b','\t',
            'q','w','e','r','t','y','u','i','o','p',
            '[',']','\n',0,
            'a','s','d','f','g','h','j','k','l',
            ';','\'','`',
            0,'\\',
            'z','x','c','v','b','n','m',
            ',','.','/',
            0,'*',0,' '
        };

        static const char shifted[128] = {
            0, 27,
            '!','@','#','$','%','^','&','*','(',')',
            '_','+',
            '\b','\t',
            'Q','W','E','R','T','Y','U','I','O','P',
            '{','}','\n',0,
            'A','S','D','F','G','H','J','K','L',
            ':','"','~',
            0,'|',
            'Z','X','C','V','B','N','M',
            '<','>','?',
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
        bool released = (code & 0x80) != 0;
        uint8_t key = code & 0x7F;

        if (key == 0x2A || key == 0x36) {
            shift = !released;
            return 0;
        }

        if (key == 0x1D) {
            control = !released;
            return 0;
        }

        if (key == 0x38) {
            alt = !released;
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
    static int packet_index = 0;

    static void initialize_position() {
        x = Graphics::width / 2;
        y = Graphics::height / 2;
    }

    static bool process(uint8_t value) {
        if (packet_index == 0 && !(value & 0x08))
            return false;

        packet[packet_index++] = value;

        if (packet_index < 3)
            return false;

        packet_index = 0;

        uint8_t flags = packet[0];

        if (flags & 0xC0)
            return false;

        int dx = static_cast<int8_t>(packet[1]);
        int dy = static_cast<int8_t>(packet[2]);

        x += dx;
        y -= dy;

        if (x < 0) x = 0;
        if (y < 0) y = 0;

        if (x >= (int)Graphics::width)
            x = (int)Graphics::width - 1;

        if (y >= (int)Graphics::height)
            y = (int)Graphics::height - 1;

        bool old_left = left;

        left = (flags & 1) != 0;
        right = (flags & 2) != 0;
        middle = (flags & 4) != 0;

        return old_left != left || dx != 0 || dy != 0;
    }

    static void draw_cursor() {
        Graphics::rectangle(x, y, 2, 15, Colors::WHITE);
        Graphics::rectangle(x, y, 9, 2, Colors::WHITE);
        Graphics::rectangle(x + 2, y + 5, 5, 2, Colors::WHITE);
        Graphics::rectangle(x + 4, y + 8, 3, 2, Colors::WHITE);
    }

}

// ---------------- DESKTOP ----------------

namespace Desktop {

    static int window_x = 0;
    static int window_y = 0;

    static int window_w = 440;
    static int window_h = 250;

    static bool window_open = true;
    static bool dragging = false;
    static bool focused = true;

    static int drag_offset_x = 0;
    static int drag_offset_y = 0;

    static bool input_focused = true;

    static char input_buffer[128] = {};
    static size_t input_length = 0;

    static char status_message[64] = "SYSTEM READY";

    static void set_status(const char* message) {
        size_t i = 0;

        while (message[i] && i < sizeof(status_message) - 1) {
            status_message[i] = message[i];
            i++;
        }

        status_message[i] = 0;
    }

    static bool inside(
        int px, int py,
        int x, int y,
        int w, int h
    ) {
        return px >= x && py >= y &&
               px < x + w && py < y + h;
    }

    static void initialize() {
        window_x = ((int)Graphics::width - window_w) / 2;
        window_y = ((int)Graphics::height - window_h) / 2;

        if (window_x < 10) window_x = 10;
        if (window_y < 45) window_y = 45;
    }

    static void draw_background() {
        Graphics::rectangle(
            0, 0,
            (int)Graphics::width,
            (int)Graphics::height,
            Colors::BACKGROUND
        );

        // Top system bar.
        Graphics::rectangle(
            0, 0,
            (int)Graphics::width,
            36,
            Colors::PANEL
        );

        Graphics::rectangle(15, 12, 12, 12, Colors::EMERALD);

        Graphics::text(
            36, 14,
            "UNIVERSEOS",
            Colors::WHITE
        );

        Graphics::text(
            (int)Graphics::width - 130,
            14,
            "KERNEL",
            Colors::LIGHT_GREEN
        );

        // Bottom dock.
        int dock_width = 220;
        int dock_x = ((int)Graphics::width - dock_width) / 2;
        int dock_y = (int)Graphics::height - 52;

        Graphics::rectangle(
            0,
            (int)Graphics::height - 62,
            (int)Graphics::width,
            62,
            Colors::PANEL
        );

        Graphics::rectangle(
            dock_x,
            dock_y,
            dock_width,
            40,
            0x18392B
        );

        Graphics::outline(
            dock_x,
            dock_y,
            dock_width,
            40,
            0x315B45
        );

        Graphics::rectangle(dock_x + 15, dock_y + 10, 20, 20, Colors::EMERALD);
        Graphics::rectangle(dock_x + 53, dock_y + 10, 20, 20, Colors::GOLD);
        Graphics::rectangle(dock_x + 91, dock_y + 10, 20, 20, Colors::WHITE);
        Graphics::rectangle(dock_x + 129, dock_y + 10, 20, 20, 0x557CA1);
        Graphics::rectangle(dock_x + 167, dock_y + 10, 20, 20, 0x9C77A8);
    }

    static void draw_window() {
        if (!window_open)
            return;

        Graphics::rectangle(
            window_x + 4,
            window_y + 5,
            window_w,
            window_h,
            Colors::BLACK
        );

        Graphics::rectangle(
            window_x,
            window_y,
            window_w,
            window_h,
            Colors::WINDOW
        );

        Graphics::outline(
            window_x,
            window_y,
            window_w,
            window_h,
            0x315B45
        );

        // Title bar.
        Graphics::rectangle(
            window_x,
            window_y,
            window_w,
            32,
            Colors::TITLEBAR
        );

        Graphics::text(
            window_x + 13,
            window_y + 12,
            "UNIVERSE TERMINAL",
            Colors::WHITE
        );

        // Close button.
        Graphics::rectangle(
            window_x + window_w - 25,
            window_y + 8,
            12,
            12,
            Colors::RED
        );

        // Window contents.
        Graphics::text(
            window_x + 18,
            window_y + 52,
            "WELCOME TO UNIVERSEOS",
            Colors::EMERALD,
            2
        );

        Graphics::text(
            window_x + 18,
            window_y + 82,
            "YOUR SYSTEM IS RUNNING.",
            Colors::LIGHT_GREEN
        );

        Graphics::text(
            window_x + 18,
            window_y + 105,
            "KEYBOARD AND MOUSE READY.",
            Colors::LIGHT_GREEN
        );

        Graphics::text(
            window_x + 18,
            window_y + 135,
            "TYPE SOMETHING BELOW:",
            Colors::WHITE
        );

        // Input field.
        Graphics::rectangle(
            window_x + 16,
            window_y + 153,
            window_w - 32,
            32,
            Colors::INPUT
        );

        Graphics::outline(
            window_x + 16,
            window_y + 153,
            window_w - 32,
            32,
            input_focused ? Colors::EMERALD : Colors::MUTED
        );

        Graphics::text(
            window_x + 23,
            window_y + 166,
            input_buffer,
            Colors::WHITE
        );

        Graphics::text(
            window_x + 18,
            window_y + 205,
            status_message,
            Colors::GOLD
        );

        Graphics::text(
            window_x + 18,
            window_y + 225,
            "ESC CLOSES WINDOW",
            Colors::MUTED
        );
    }

    static void render() {
        draw_background();
        draw_window();
        Mouse::draw_cursor();
    }

    static void reopen() {
        window_open = true;
        focused = true;
        set_status("WINDOW OPENED");
    }

    static void close() {
        window_open = false;
        dragging = false;
        set_status("WINDOW CLOSED");
    }

    static void mouse_event() {
        int mx = Mouse::x;
        int my = Mouse::y;

        int dock_width = 220;
        int dock_x = ((int)Graphics::width - dock_width) / 2;
        int dock_y = (int)Graphics::height - 52;

        if (!window_open && Mouse::left) {
            if (inside(mx, my, dock_x + 15, dock_y + 10, 20, 20)) {
                reopen();
            }
        }

        if (!window_open)
            return;

        if (Mouse::left && !dragging) {
            if (inside(
                mx, my,
                window_x + window_w - 29,
                window_y + 4,
                24, 24
            )) {
                close();
                return;
            }

            if (inside(
                mx, my,
                window_x,
                window_y,
                window_w,
                32
            )) {
                dragging = true;
                drag_offset_x = mx - window_x;
                drag_offset_y = my - window_y;
                focused = true;
            }
            else if (inside(
                mx, my,
                window_x,
                window_y,
                window_w,
                window_h
            )) {
                focused = true;
                input_focused = inside(
                    mx, my,
                    window_x + 16,
                    window_y + 153,
                    window_w - 32,
                    32
                );
            }
        }

        if (!Mouse::left)
            dragging = false;

        if (dragging) {
            window_x = mx - drag_offset_x;
            window_y = my - drag_offset_y;

            if (window_x < 0)
                window_x = 0;

            if (window_y < 36)
                window_y = 36;

            int max_x = (int)Graphics::width - window_w;
            int max_y = (int)Graphics::height - window_h - 62;

            if (max_x < 0) max_x = 0;
            if (max_y < 36) max_y = 36;

            if (window_x > max_x)
                window_x = max_x;

            if (window_y > max_y)
                window_y = max_y;
        }
    }

    static void keyboard_event(char c) {
        if (c == 27) {
            if (window_open)
                close();
            else
                reopen();

            return;
        }

        if (!window_open || !input_focused)
            return;

        if (c == '\b') {
            if (input_length > 0) {
                input_buffer[--input_length] = 0;
            }
            set_status("TEXT EDITED");
            return;
        }

        if (c == '\n') {
            set_status("ENTER PRESSED");
            input_length = 0;
            input_buffer[0] = 0;
            return;
        }

        if (c >= 32 && c <= 126 &&
            input_length < sizeof(input_buffer) - 1) {
            input_buffer[input_length++] = c;
            input_buffer[input_length] = 0;
            set_status("KEYBOARD INPUT RECEIVED");
        }
    }

}

// ---------------- INPUT POLLING ----------------

static void poll_input() {
    while (inb(PS2::STATUS) & 1) {
        uint8_t status = inb(PS2::STATUS);
        uint8_t value = inb(PS2::DATA);

        if (status & 0x20) {
            Mouse::process(value);
            Desktop::mouse_event();
        } else {
            char c = Keyboard::process(value);

            if (c)
                Desktop::keyboard_event(c);
        }
    }
}

// ---------------- KERNEL ENTRY ----------------

extern "C" void kernel_main() {

    // Initialize graphics.
    if (!Graphics::initialize()) {
        for (;;) {
            asm volatile("hlt");
        }
    }

    // Initialize desktop.
    Desktop::initialize();

    // Initialize mouse and keyboard controller.
    PS2::initialize();

    Mouse::initialize_position();

    // First desktop frame.
    Desktop::render();

    // Main kernel loop.
    for (;;) {
        poll_input();

        // Redraw after processing input.
        Desktop::render();

        pause_cpu();
    }
}
