# Virtual memory mappings

- **Module ID:** `memory.virtual`
- **Subsystem:** Memory Management
- **Status:** ACTIVE
- **Catalogue path:** `kernel/modules/memory/virtual`
- **Current implementation reference:** `kernel/vmm.c`

Four-level x86-64 page-table map, unmap, and translation helpers.

This subsystem is included in the active kernel build and has associated host or emulator validation. The status only covers the scope described above.

## Next engineering milestone
Expand tests, document interfaces, and add hardware-specific validation before claiming broader compatibility.
