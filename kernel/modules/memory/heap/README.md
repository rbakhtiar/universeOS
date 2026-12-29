# Kernel heap

- **Module ID:** `memory.heap`
- **Subsystem:** Memory Management
- **Status:** ACTIVE
- **Catalogue path:** `kernel/modules/memory/heap`
- **Current implementation reference:** `kernel/heap.c`

Page-backed slab heap for small kernel allocations.

This subsystem is included in the active kernel build and has associated host or emulator validation. The status only covers the scope described above.

## Next engineering milestone
Expand tests, document interfaces, and add hardware-specific validation before claiming broader compatibility.
