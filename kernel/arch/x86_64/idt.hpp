#pragma once
#include <stdint.h>

namespace IDT {
// Installs gates for 32 architectural exceptions and 16 remapped legacy PIC IRQs.
// External interrupts remain masked until the interrupt controller is initialized.
bool initialize();
}
