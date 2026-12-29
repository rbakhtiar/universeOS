# Package manager

- **Module ID:** `userland.packages`
- **Subsystem:** User Space
- **Status:** EXPERIMENTAL
- **Catalogue path:** `kernel/modules/userland/packages`
- **Current implementation reference:** `tools/packages.java`

Package install/update/remove workflows and dependency checks.

Prototype code or a partial implementation exists, but this subsystem is not a complete production feature. It may not be linked into the booted kernel.

## Next engineering milestone
Define a stable API, add isolated tests, integrate it through the kernel build, and verify the behaviour under QEMU.
