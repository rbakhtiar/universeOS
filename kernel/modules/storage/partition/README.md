# GPT partition parser

- **Module ID:** `storage.partition`
- **Subsystem:** Storage Devices
- **Status:** EXPERIMENTAL
- **Catalogue path:** `kernel/modules/storage/partition`
- **Implementation:** `kernel/gpt.c; kernel/gpt.h`
- **Host tests:** `tests/gpt_test.c`

A bounded, read-only GPT scanner built on the generic block-device API. It
validates primary and backup GPT headers, header CRCs, entry-array CRCs, usable
LBA bounds, partition GUIDs, and overlapping extents. It tries the backup GPT
when the primary header or array cannot be validated. It exposes up to 32
partition records with GUIDs, LBAs, attributes, and a basic ASCII rendering of
the GPT UTF-16 name field. The table is bounded to 64 KiB and at most 128 entries.

This implementation is compiled into the kernel and host-tested against
mock block devices. It is not yet wired into boot-time storage discovery,
does not parse legacy MBR partitions, does not mount filesystems, and depends
on a block device being registered by a driver. No SATA/AHCI/NVMe/USB storage
driver is included. The parser is single-core and uses shared static scratch
buffers, so callers must serialize scans.

## Next engineering milestone

Connect a real or boot-provided block driver, run GPT scanning during storage
discovery, then mount a read-only filesystem before implementing write support.
