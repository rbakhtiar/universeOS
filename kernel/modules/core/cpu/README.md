# CPU discovery

- **Module ID:** `core.cpu`
- **Subsystem:** Kernel Core
- **Status:** EXPERIMENTAL
- **Catalogue path:** `kernel/modules/core/cpu`
- **Current implementation reference:** `kernel/src/cpu.cpp`

CPUID feature discovery and processor identity reporting.

Prototype code or a partial implementation exists, but this subsystem is not a complete production feature. It may not be linked into the booted kernel.

## Next engineering milestone
Define a stable API, add isolated tests, integrate it through the kernel build, and verify the behaviour under QEMU.
