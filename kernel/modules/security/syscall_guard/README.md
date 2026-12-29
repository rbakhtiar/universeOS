# Syscall validation

- **Module ID:** `security.syscall_guard`
- **Subsystem:** Security
- **Status:** PLANNED
- **Catalogue path:** `kernel/modules/security/syscall_guard`
- **Current implementation reference:** Not implemented yet

Pointer, range, permission, and operation validation at syscall boundaries.

This folder currently contains its catalogue descriptor and design contract only. The feature is planned, not implemented; do not treat this directory as working kernel functionality.

## Next engineering milestone
Implement the smallest testable vertical slice, add host tests, integrate behind a stable interface, and verify it in the emulator.
