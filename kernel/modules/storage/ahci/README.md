# AHCI controller

- **Module ID:** `storage.ahci`
- **Subsystem:** Storage Devices
- **Status:** PLANNED
- **Catalogue path:** `kernel/modules/storage/ahci`
- **Current implementation reference:** Not implemented yet

SATA host-controller discovery, command lists, and DMA.

This folder currently contains its catalogue descriptor and design contract only. The feature is planned, not implemented; do not treat this directory as working kernel functionality.

## Next engineering milestone
Implement the smallest testable vertical slice, add host tests, integrate behind a stable interface, and verify it in the emulator.
