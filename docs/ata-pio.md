# Legacy ATA PIO block driver

UniverseOS can probe the primary and secondary legacy IDE-compatible ATA
channels and register detected LBA28 ATA disks with the generic block-device
registry. Transfers use bounded polling, 512-byte sectors, PIO data words, and
the ATA cache-flush command. The driver supports reads, writes, and flushes;
it reports no device when IDENTIFY does not return a supported LBA disk.

The driver is intentionally a compatibility-mode fallback. It does not yet
configure PCI native-mode IDE BARs, AHCI, SATA, NVMe, USB mass storage, DMA,
LBA48, ATAPI optical drives, IRQ-driven transfers, hot-plug, or power
management. It is single-core polling code and does not yet provide a
concurrent channel lock. Physical drive compatibility and data safety still
need validation on real hardware; the automated tests use a mocked ATA
controller and validate block registration, sector reads/writes, flush,
range rejection, and absent-device handling.

A FAT32 volume can be mounted from an ATA block device or from a partition
LBA range once a partition has been selected by the GPT layer.
