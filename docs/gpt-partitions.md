# GPT partition discovery

The partition scanner reads GPT metadata from a registered block device without
writing to it. It validates the EFI PART signature, header revision and size,
header CRC32, primary/backup header locations, usable LBA bounds, entry-array
size, and entry-array CRC32. It prefers the primary header and falls back to
the backup header at the last LBA when the primary metadata cannot be validated.

The parser accepts at most 128 entries and a 64 KiB partition table, exposes at
most 32 non-empty partitions, validates unique partition GUIDs, and rejects
out-of-range or overlapping partition extents. It reads UTF-16 partition names
as ASCII where possible and substitutes '?' for non-ASCII code points.

The API is read-only and does not mount filesystems. It uses shared static
scratch buffers, so scans must be serialized. Host tests cover primary GPT,
backup-header fallback, both table CRC failures, overlap rejection, partition
metadata, and bounds. Run `make test-gpt`.

Limitations: legacy MBR parsing, protective-MBR validation, filesystem drivers,
partition mounts, boot-time hardware discovery, and physical SATA/AHCI/NVMe
drivers are not yet implemented.
