# Command shell

- **Module ID:** `userland.shell`
- **Subsystem:** User Space
- **Status:** EXPERIMENTAL
- **Catalogue path:** `kernel/modules/userland/shell`
- **Current implementation reference:** `shell/shell.cpp; shell/commands.lisp`

Built-in kernel-mode command shell is wired into the desktop and uses the RAM filesystem; it is not yet an isolated ring-3 user process.

Prototype code or a partial implementation exists, but this subsystem is not a complete production feature. It may not be linked into the booted kernel.

## Next engineering milestone
Move command execution into a ring-3 user process behind a validated syscall ABI, then add per-process address spaces and user-mode tests.
