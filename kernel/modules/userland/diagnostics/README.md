# System diagnostics

- **Module ID:** `userland.diagnostics`
- **Subsystem:** User Space
- **Status:** EXPERIMENTAL
- **Catalogue path:** `kernel/modules/userland/diagnostics`
- **Current implementation reference:** `tools/doctor.sh`

Existing environment-check script and diagnostics tooling.

Prototype code or a partial implementation exists, but this subsystem is not a complete production feature. It may not be linked into the booted kernel.

## Next engineering milestone
Define a stable API, add isolated tests, integrate it through the kernel build, and verify the behaviour under QEMU.
