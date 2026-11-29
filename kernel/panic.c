#include <stdint.h>

extern void universe_console_write(const char *text);
extern void universe_console_hex(uint64_t value);

static volatile int kernel_panicked = 0;

static void stop_cpu(void) {
#if defined(__x86_64__)
    for (;;) {
        __asm__ volatile("cli; hlt");
    }
#else
    for (;;) { }
#endif
}

void universe_panic(const char *reason) {
    if (kernel_panicked)
        stop_cpu();

    kernel_panicked = 1;

    universe_console_write("\n");
    universe_console_write("================================\n");
    universe_console_write("          UNIVERSEOS PANIC       \n");
    universe_console_write("================================\n");
    universe_console_write("A fatal kernel error occurred.\n");
    universe_console_write("Reason: ");

    if (reason)
        universe_console_write(reason);
    else
        universe_console_write("Unknown error");

    universe_console_write("\nSystem halted.\n");
    stop_cpu();
}

void universe_assert_failed(
    const char *expression,
    const char *file,
    uint64_t line
) {
    universe_console_write("ASSERTION FAILED\nExpression: ");
    universe_console_write(expression);
    universe_console_write("\nFile: ");
    universe_console_write(file);
    universe_console_write("\nLine: ");
    universe_console_hex(line);
    universe_console_write("\n");

    universe_panic("Kernel assertion failure");
}
