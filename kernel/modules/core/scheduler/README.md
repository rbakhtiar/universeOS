# Cooperative task scheduler

- **Module ID:** `core.scheduler`
- **Subsystem:** Kernel Core
- **Status:** ACTIVE
- **Catalogue path:** `kernel/modules/core/scheduler`
- **Current implementation reference:** `kernel/task.c; kernel/arch.asm`

Single-core cooperative kernel tasks with private stacks and context switching.

This subsystem is included in the active kernel build and has associated host or emulator validation. The status only covers the scope described above.

## Next engineering milestone
Expand tests, document interfaces, and add hardware-specific validation before claiming broader compatibility.
