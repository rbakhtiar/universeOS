# Interrupt and exception core

- **Module ID:** `core.interrupts`
- **Subsystem:** Kernel Core
- **Status:** ACTIVE
- **Catalogue path:** `kernel/modules/core/interrupts`
- **Current implementation reference:** `kernel/interrupts.cpp; kernel/arch.asm`

IDT gates, CPU exception dispatch, PIC remapping, and PIT timer IRQ.

This subsystem is included in the active kernel build and has associated host or emulator validation. The status only covers the scope described above.

## Next engineering milestone
Expand tests, document interfaces, and add hardware-specific validation before claiming broader compatibility.
