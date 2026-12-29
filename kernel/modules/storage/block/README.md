# Block-device abstraction

- **Module ID:** `storage.block`
- **Subsystem:** Storage Devices
- **Status:** EXPERIMENTAL
- **Catalogue path:** `kernel/modules/storage/block`
- **Implementation:** `kernel/block.c; kernel/block.h`
- **Host tests:** `tests/block_test.c`

A generic registry for whole-sector block endpoints. Drivers provide a required
read callback, an optional write callback for read-only media, an optional
flush callback, context, sector size, and capacity. The registry validates
device identity, names, sector-size constraints, capacity overflow, transfer
bounds, and stale IDs. IDs avoid collisions with currently registered devices,
including across counter wraparound.

The abstraction is compiled into the kernel and host-tested with a mock
RAM-backed endpoint. It is not yet connected to a physical ATA/AHCI, NVMe, USB
mass-storage, or boot-time RAM-disk driver. The current RAM filesystem remains
volatile, and the registry is single-core without internal locking.

## Next engineering milestone

Add a hardware-backed or boot-provided block driver, then layer a persistent
filesystem and mount lifecycle over this interface.
