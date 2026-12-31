#pragma once
#include <stdint.h>

namespace IDT {
// Installs gates for the 32 architectural x86 exceptions.
// External interrupts remain disabled.
bool initialize();
}
