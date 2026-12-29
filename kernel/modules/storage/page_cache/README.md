# File page cache

- **Module ID:** `storage.page_cache`
- **Subsystem:** Storage Devices
- **Status:** PLANNED
- **Catalogue path:** `kernel/modules/storage/page_cache`
- **Current implementation reference:** Not implemented yet

Caching of file-backed pages and writeback policies.

This folder currently contains its catalogue descriptor and design contract only. The feature is planned, not implemented; do not treat this directory as working kernel functionality.

## Next engineering milestone
Implement the smallest testable vertical slice, add host tests, integrate behind a stable interface, and verify it in the emulator.
