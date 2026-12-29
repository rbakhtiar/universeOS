# Window manager

- **Module ID:** `graphics.window_manager`
- **Subsystem:** Graphics and Desktop
- **Status:** EXPERIMENTAL
- **Catalogue path:** `kernel/modules/graphics/window_manager`
- **Current implementation reference:** `desktop/desktop.cpp; kernel/kernel.cpp`

Existing desktop window state and layout prototype.

Prototype code or a partial implementation exists, but this subsystem is not a complete production feature. It may not be linked into the booted kernel.

## Next engineering milestone
Define a stable API, add isolated tests, integrate it through the kernel build, and verify the behaviour under QEMU.
