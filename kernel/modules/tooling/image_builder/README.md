# Image builder

- **Module ID:** `tooling.image_builder`
- **Subsystem:** Developer Tooling
- **Status:** EXPERIMENTAL
- **Catalogue path:** `kernel/modules/tooling/image_builder`
- **Current implementation reference:** `tools/build.rb`

Existing build helper prototype for system image preparation.

Prototype code or a partial implementation exists, but this subsystem is not a complete production feature. It may not be linked into the booted kernel.

## Next engineering milestone
Define a stable API, add isolated tests, integrate it through the kernel build, and verify the behaviour under QEMU.
