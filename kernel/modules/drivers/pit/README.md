# Programmable interval timer

- **Module ID:** `drivers.pit`
- **Subsystem:** Hardware Drivers
- **Status:** ACTIVE
- **Catalogue path:** `kernel/modules/drivers/pit`
- **Current implementation reference:** `kernel/interrupts.cpp`

PIT channel 0 configured for a 100 Hz IRQ tick.

This subsystem is included in the active kernel build and has associated host or emulator validation. The status only covers the scope described above.

## Next engineering milestone
Expand tests, document interfaces, and add hardware-specific validation before claiming broader compatibility.
