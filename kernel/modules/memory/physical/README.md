# Physical frame allocator

- **Module ID:** `memory.physical`
- **Subsystem:** Memory Management
- **Status:** ACTIVE
- **Catalogue path:** `kernel/modules/memory/physical`
- **Current implementation reference:** `kernel/memory.c`

Bounded 4 KiB frame allocator populated from Limine usable regions.

This subsystem is included in the active kernel build and has associated host or emulator validation. The status only covers the scope described above.

## Next engineering milestone
Expand tests, document interfaces, and add hardware-specific validation before claiming broader compatibility.
