#pragma once

#include <stdint.h>

namespace universe::interrupts {

/* Installs exception and remapped PIC IRQ gates. Leaves hardware IRQs masked. */
bool initialize();

/* Programs the PIT at 100 Hz, unmasks IRQ0, and enables CPU interrupts. */
bool enable_timer();
uint64_t timer_ticks();

}
