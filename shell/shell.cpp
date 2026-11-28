#include <stddef.h>

namespace UniverseShell {

static bool running = false;

static bool equals(const char* a, const char* b) {
    if (!a || !b) return false;

    while (*a && *b) {
        if (*a != *b) return false;
        ++a;
        ++b;
    }

    return *a == *b;
}

void initialize() {
    running = true;
}

const char* execute(const char* command) {
    if (!running || !command) {
        return "Shell is not running.";
    }

    if (equals(command, "help")) {
        return "Commands: help, about, version, clear, shutdown";
    }

    if (equals(command, "about")) {
        return "universeOS: a custom operating system.";
    }

    if (equals(command, "version")) {
        return "universeOS Genesis 0.1";
    }

    if (equals(command, "clear")) {
        return "[CLEAR]";
    }

    if (equals(command, "shutdown")) {
        running = false;
        return "Shell stopped.";
    }

    return "Unknown command. Type help.";
}

}
