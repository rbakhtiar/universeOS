# RAM disk

- **Module ID:** `storage.ramdisk`
- **Subsystem:** Storage Devices
- **Status:** EXPERIMENTAL
- **Catalogue path:** `kernel/modules/storage/ramdisk`
- **Implementation:** `kernel/ramdisk.c; kernel/ramdisk.h`
- **Host tests:** `tests/ramdisk_test.c`

A memory-backed block-device driver built on the generic block registry. It
registers caller-owned memory as a whole-sector device, supports writable and
read-only modes, and validates sector size, backing length, and memory address
range before registration. The block layer handles transfer-bound checks.
The backing memory must remain valid until the device is unregistered.

The driver is compiled into the kernel and host-tested for registration,
sector I/O, read-only behavior, capacity limits, and unregister lifecycle.
It is not yet initialized during boot, does not reserve memory automatically,
and does not provide persistence across reboot. A physical ATA/AHCI/NVMe/USB
driver remains necessary for real storage.

## Next engineering milestone

Connect a boot-provided memory range or physical storage driver, register it
during storage discovery, then run the GPT parser and mount a filesystem.
