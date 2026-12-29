# Path resolver

- **Module ID:** `filesystem.path`
- **Subsystem:** Filesystem Services
- **Status:** ACTIVE
- **Catalogue path:** `kernel/modules/filesystem/path`
- **Current implementation reference:** `kernel/vfs.c`

Absolute-path traversal and rejection of dot/dot-dot components.

This subsystem is included in the active kernel build and has associated host or emulator validation. The status only covers the scope described above.

## Next engineering milestone
Expand tests, document interfaces, and add hardware-specific validation before claiming broader compatibility.
