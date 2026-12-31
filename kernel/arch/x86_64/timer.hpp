#pragma once
#include <stdint.h>

namespace Timer {
// Configure the legacy 8259 PIC and PIT channel 0 at 100 Hz.
// Enables only IRQ0; all other legacy IRQ lines remain masked.
bool initialize();
bool is_initialized();
uint64_t ticks();
bool self_test();
}
