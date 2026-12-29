# Zeroed physical pages

- **Module ID:** `memory.page_zero`
- **Subsystem:** Memory Management
- **Status:** ACTIVE
- **Catalogue path:** `kernel/modules/memory/page_zero`
- **Current implementation reference:** `kernel/memory.c`

Physical page allocation through the HHDM with deterministic zero-fill.

This subsystem is included in the active kernel build and has associated host or emulator validation. The status only covers the scope described above.

## Next engineering milestone
Expand tests, document interfaces, and add hardware-specific validation before claiming broader compatibility.
