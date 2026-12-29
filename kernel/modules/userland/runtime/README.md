# Process runtime

- **Module ID:** `userland.runtime`
- **Subsystem:** User Space
- **Status:** EXPERIMENTAL
- **Catalogue path:** `kernel/modules/userland/runtime`
- **Current implementation reference:** `system/runtime.cpp`

Existing process/message prototype; not yet a user-mode execution environment.

Prototype code or a partial implementation exists, but this subsystem is not a complete production feature. It may not be linked into the booted kernel.

## Next engineering milestone
Define a stable API, add isolated tests, integrate it through the kernel build, and verify the behaviour under QEMU.
