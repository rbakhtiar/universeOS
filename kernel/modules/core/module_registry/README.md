# Kernel module catalogue

- **Module ID:** `core.module_registry`
- **Subsystem:** Kernel Core
- **Status:** ACTIVE
- **Catalogue path:** `kernel/modules/core/module_registry`
- **Current implementation reference:** `kernel/modules/catalog.c; kernel/modules/*/*/module.c`

Compile-time catalogue of subsystem descriptors and implementation status.

This subsystem is included in the active kernel build and has associated host or emulator validation. The status only covers the scope described above.

## Next engineering milestone
Expand tests, document interfaces, and add hardware-specific validation before claiming broader compatibility.
