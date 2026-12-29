# Block-device layer

UniverseOS has a generic block-device registry for ATA/AHCI, NVMe, USB
mass-storage, and RAM-disk drivers. The registry is brought online by its
module runtime initialization (and `universe_block_init()` is idempotent). A registered endpoint supplies a required whole-sector read callback, an
optional write callback for read-only media, an optional flush callback, an
opaque context pointer, a sector size, and a sector count.

The registry validates unique names, power-of-two sector sizes from 512 to
4096 bytes, nonzero capacities, capacity multiplication overflow, device IDs,
and LBA/count bounds before invoking a driver callback. Read-only state is
reported in device metadata and write attempts against read-only endpoints
are rejected. Devices marked FLUSH_REQUIRED must provide a flush callback;
optional flush on devices without a callback is a no-op. Zero-sector transfers
are successful no-ops when the LBA is within or at the end of the device.
Unregistered IDs are rejected. The registry is single-core and has no locking. Drivers must not register or
unregister devices concurrently with I/O or with one another.

Host tests use a mock RAM-backed endpoint to exercise registration, duplicate
names, metadata, multi-sector transfers, out-of-range requests, callback
failures, flush, unregister, and stale IDs.

This is an I/O contract, not a disk driver or persistent filesystem. UniverseOS
does not yet discover/use AHCI or NVMe controllers through this layer, and the
current RAM filesystem remains volatile.
