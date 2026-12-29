# Multiprocessor startup

- **Module ID:** `core.smp`
- **Subsystem:** Kernel Core
- **Status:** PLANNED
- **Catalogue path:** `kernel/modules/core/smp`
- **Current implementation reference:** Not implemented yet

AP startup, per-CPU state, synchronization, and cross-CPU scheduling.

This folder currently contains its catalogue descriptor and design contract only. The feature is planned, not implemented; do not treat this directory as working kernel functionality.

## Next engineering milestone
Implement the smallest testable vertical slice, add host tests, integrate behind a stable interface, and verify it in the emulator.
