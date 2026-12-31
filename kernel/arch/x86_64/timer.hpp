#pragma once
#include <stdint.h>

namespace Timer {
// Configure the legacy 8259 PIC and PIT channel 0 at approximately 100 Hz.
// Enables only IRQ0; all other legacy IRQ lines remain masked.
bool initialize();
bool is_initialized();
uint64_t ticks();

// Diagnostic counters for real IRQ deliveries and spurious IRQ7/IRQ15 events.
// Out-of-range IRQ queries return zero.
uint64_t irq_count(uint8_t irq);
uint64_t spurious_irq_count();

bool self_test();
}
