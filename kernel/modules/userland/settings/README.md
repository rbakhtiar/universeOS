# System settings

- **Module ID:** `userland.settings`
- **Subsystem:** User Space
- **Status:** EXPERIMENTAL
- **Catalogue path:** `kernel/modules/userland/settings`
- **Current implementation reference:** `tools/UniverseSettings/Program.cs`

Existing settings utility prototype for configuration management.

Prototype code or a partial implementation exists, but this subsystem is not a complete production feature. It may not be linked into the booted kernel.

## Next engineering milestone
Define a stable API, add isolated tests, integrate it through the kernel build, and verify the behaviour under QEMU.
