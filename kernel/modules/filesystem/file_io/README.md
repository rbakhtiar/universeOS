# File read/write

- **Module ID:** `filesystem.file_io`
- **Subsystem:** Filesystem Services
- **Status:** ACTIVE
- **Catalogue path:** `kernel/modules/filesystem/file_io`
- **Current implementation reference:** `kernel/vfs.c`

Offset-based file reads and writes spanning physical pages.

This subsystem is included in the active kernel build and has associated host or emulator validation. The status only covers the scope described above.

## Next engineering milestone
Expand tests, document interfaces, and add hardware-specific validation before claiming broader compatibility.
