# Desktop input events

- **Module ID:** `graphics.input_events`
- **Subsystem:** Graphics and Desktop
- **Status:** EXPERIMENTAL
- **Catalogue path:** `kernel/modules/graphics/input_events`
- **Current implementation reference:** `kernel/kernel.cpp`

Keyboard and mouse events delivered to desktop interaction logic.

Prototype code or a partial implementation exists, but this subsystem is not a complete production feature. It may not be linked into the booted kernel.

## Next engineering milestone
Define a stable API, add isolated tests, integrate it through the kernel build, and verify the behaviour under QEMU.
