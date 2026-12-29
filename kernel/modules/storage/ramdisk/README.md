# RAM disk

- **Module ID:** `storage.ramdisk`
- **Subsystem:** Storage Devices
- **Status:** PLANNED
- **Catalogue path:** `kernel/modules/storage/ramdisk`
- **Current implementation reference:** Not implemented yet

Block-device adapter backed by reserved memory.

This folder currently contains its catalogue descriptor and design contract only. The feature is planned, not implemented; do not treat this directory as working kernel functionality.

## Next engineering milestone
Implement the smallest testable vertical slice, add host tests, integrate behind a stable interface, and verify it in the emulator.
