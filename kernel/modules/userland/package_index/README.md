# Package index

- **Module ID:** `userland.package_index`
- **Subsystem:** User Space
- **Status:** EXPERIMENTAL
- **Catalogue path:** `kernel/modules/userland/package_index`
- **Current implementation reference:** `tools/PackageIndex/PackageIndex.java; packages/index.psv`

Existing package catalogue and index tooling.

Prototype code or a partial implementation exists, but this subsystem is not a complete production feature. It may not be linked into the booted kernel.

## Next engineering milestone
Define a stable API, add isolated tests, integrate it through the kernel build, and verify the behaviour under QEMU.
