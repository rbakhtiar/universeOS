# Block-device layer

UniverseOS has a generic block-device registry for future ATA/AHCI, NVMe, USB
mass-storage, and RAM-disk drivers. A registered endpoint supplies whole-sector
read and write callbacks, optional flush, an opaque context pointer, a sector
size, and a sector count.

The registry validates unique names, power-of-two sector sizes from 512 to
4096 bytes, nonzero capacities, capacity multiplication overflow, device IDs,
and LBA/count bounds before invoking a driver callback. Zero-sector transfers
are successful no-ops when the LBA is within or at the end of the device.
Unregistered IDs are rejected. The registry is single-core and has no locking.

Host tests use a mock RAM-backed endpoint to exercise registration, duplicate
names, metadata, multi-sector transfers, out-of-range requests, callback
failures, flush, unregister, and stale IDs.

This is an I/O contract, not a disk driver or persistent filesystem. UniverseOS
does not yet discover/use AHCI or NVMe controllers through this layer, and the
current RAM filesystem remains volatile.
