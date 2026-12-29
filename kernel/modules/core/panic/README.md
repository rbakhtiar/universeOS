# Kernel panic path

- **Module ID:** `core.panic`
- **Subsystem:** Kernel Core
- **Status:** EXPERIMENTAL
- **Catalogue path:** `kernel/modules/core/panic`
- **Current implementation reference:** `kernel/panic.c; kernel/console.cpp`

Fatal error reporting, assertion failures, and safe CPU halt.

Prototype code or a partial implementation exists, but this subsystem is not a complete production feature. It may not be linked into the booted kernel.

## Next engineering milestone
Define a stable API, add isolated tests, integrate it through the kernel build, and verify the behaviour under QEMU.
