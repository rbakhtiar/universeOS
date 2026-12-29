# RAM filesystem

- **Module ID:** `storage.ramfs`
- **Subsystem:** Storage Devices
- **Status:** ACTIVE
- **Catalogue path:** `kernel/modules/storage/ramfs`
- **Current implementation reference:** `kernel/vfs.c`

Volatile filesystem with directories and page-backed files.

This subsystem is included in the active kernel build and has associated host or emulator validation. The status only covers the scope described above.

## Next engineering milestone
Expand tests, document interfaces, and add hardware-specific validation before claiming broader compatibility.
