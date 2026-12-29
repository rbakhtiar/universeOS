# System clock and timers

- **Module ID:** `core.clock`
- **Subsystem:** Kernel Core
- **Status:** ACTIVE
- **Catalogue path:** `kernel/modules/core/clock`
- **Current implementation reference:** `kernel/interrupts.cpp; kernel/device.c`

PIT tick source and timer-device reporting; high-resolution clocks remain future work.

This subsystem is included in the active kernel build and has associated host or emulator validation. The status only covers the scope described above.

## Next engineering milestone
Expand tests, document interfaces, and add hardware-specific validation before claiming broader compatibility.
