
#include "kernel/panic.hpp"
#include "kernel/serial.hpp"

namespace universe::kernel {

[[noreturn]] void panic(const char* reason) {
    universe::serial::print(
        "\n[UNIVERSEOS] KERNEL PANIC\n"
    );

    universe::serial::print("Reason: ");

    universe::serial::print(
        reason ? reason : "Unknown error"
    );

    universe::serial::print("\nSystem halted.\n");

    asm volatile("cli");

    for (;;) {
        asm volatile("hlt");
    }
}

}
