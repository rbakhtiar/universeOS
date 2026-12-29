# Command shell

- **Module ID:** `userland.shell`
- **Subsystem:** User Space
- **Status:** EXPERIMENTAL
- **Catalogue path:** `kernel/modules/userland/shell`
- **Current implementation reference:** `shell/shell.cpp; shell/commands.lisp`

Existing command dispatch prototype; not yet wired into the booted desktop.

Prototype code or a partial implementation exists, but this subsystem is not a complete production feature. It may not be linked into the booted kernel.

## Next engineering milestone
Define a stable API, add isolated tests, integrate it through the kernel build, and verify the behaviour under QEMU.
