# Mouse input

- **Module ID:** `drivers.mouse`
- **Subsystem:** Hardware Drivers
- **Status:** EXPERIMENTAL
- **Catalogue path:** `kernel/modules/drivers/mouse`
- **Current implementation reference:** `kernel/kernel.cpp`

Current three-byte PS/2 packet decoding and pointer state.

Prototype code or a partial implementation exists, but this subsystem is not a complete production feature. It may not be linked into the booted kernel.

## Next engineering milestone
Define a stable API, add isolated tests, integrate it through the kernel build, and verify the behaviour under QEMU.
