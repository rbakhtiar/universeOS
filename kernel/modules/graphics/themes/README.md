# Theme engine

- **Module ID:** `graphics.themes`
- **Subsystem:** Graphics and Desktop
- **Status:** EXPERIMENTAL
- **Catalogue path:** `kernel/modules/graphics/themes`
- **Current implementation reference:** `config/universe.json; kernel/kernel.cpp`

Colour palette, style tokens, and desktop theme configuration.

Prototype code or a partial implementation exists, but this subsystem is not a complete production feature. It may not be linked into the booted kernel.

## Next engineering milestone
Define a stable API, add isolated tests, integrate it through the kernel build, and verify the behaviour under QEMU.
