# NVMe controller

- **Module ID:** `storage.nvme`
- **Subsystem:** Storage Devices
- **Status:** PLANNED
- **Catalogue path:** `kernel/modules/storage/nvme`
- **Current implementation reference:** Not implemented yet

PCI NVMe queue setup, namespaces, and asynchronous I/O.

This folder currently contains its catalogue descriptor and design contract only. The feature is planned, not implemented; do not treat this directory as working kernel functionality.

## Next engineering milestone
Implement the smallest testable vertical slice, add host tests, integrate behind a stable interface, and verify it in the emulator.
