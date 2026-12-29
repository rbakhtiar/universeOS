# C library

- **Module ID:** `userland.libc`
- **Subsystem:** User Space
- **Status:** PLANNED
- **Catalogue path:** `kernel/modules/userland/libc`
- **Current implementation reference:** Not implemented yet

User-space ABI wrappers, memory routines, and formatted I/O.

This folder currently contains its catalogue descriptor and design contract only. The feature is planned, not implemented; do not treat this directory as working kernel functionality.

## Next engineering milestone
Implement the smallest testable vertical slice, add host tests, integrate behind a stable interface, and verify it in the emulator.
