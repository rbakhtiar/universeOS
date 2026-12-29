# System-call ABI

- **Module ID:** `core.syscalls`
- **Subsystem:** Kernel Core
- **Status:** PLANNED
- **Catalogue path:** `kernel/modules/core/syscalls`
- **Current implementation reference:** Not implemented yet

Future user-to-kernel call boundary with validated arguments and return codes.

This folder currently contains its catalogue descriptor and design contract only. The feature is planned, not implemented; do not treat this directory as working kernel functionality.

## Next engineering milestone
Implement the smallest testable vertical slice, add host tests, integrate behind a stable interface, and verify it in the emulator.
