# Ext2 filesystem

- **Module ID:** `filesystem.ext2`
- **Subsystem:** Filesystem Services
- **Status:** PLANNED
- **Catalogue path:** `kernel/modules/filesystem/ext2`
- **Current implementation reference:** Not implemented yet

Read/write support for a simple journaling-free disk filesystem.

This folder currently contains its catalogue descriptor and design contract only. The feature is planned, not implemented; do not treat this directory as working kernel functionality.

## Next engineering milestone
Implement the smallest testable vertical slice, add host tests, integrate behind a stable interface, and verify it in the emulator.
