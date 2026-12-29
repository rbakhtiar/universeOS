# Keyboard input

- **Module ID:** `drivers.keyboard`
- **Subsystem:** Hardware Drivers
- **Status:** EXPERIMENTAL
- **Catalogue path:** `kernel/modules/drivers/keyboard`
- **Current implementation reference:** `kernel/kernel.cpp`

Current scan-code translation and keyboard state handling.

Prototype code or a partial implementation exists, but this subsystem is not a complete production feature. It may not be linked into the booted kernel.

## Next engineering milestone
Define a stable API, add isolated tests, integrate it through the kernel build, and verify the behaviour under QEMU.
