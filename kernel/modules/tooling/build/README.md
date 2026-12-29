# Build system

- **Module ID:** `tooling.build`
- **Subsystem:** Developer Tooling
- **Status:** ACTIVE
- **Catalogue path:** `kernel/modules/tooling/build`
- **Current implementation reference:** `Makefile; scripts/build.sh`

Make-based freestanding build, ISO generation, and dependency checks.

This subsystem is included in the active kernel build and has associated host or emulator validation. The status only covers the scope described above.

## Next engineering milestone
Expand tests, document interfaces, and add hardware-specific validation before claiming broader compatibility.
