# Read-only FAT32 filesystem

UniverseOS provides a read-only FAT32 reader over the generic block-device
registry. A caller can mount a whole block device or an LBA range within one
(for example, a partition located by the GPT scanner), inspect volume geometry,
stat a path, and read a file at an arbitrary byte offset.

The reader validates the BPB signature and geometry, device/partition bounds,
FAT capacity, root cluster, and selected FAT index. It follows FAT32 cluster
chains with bounds and cycle detection, skips deleted entries, volume labels,
and long-file-name entries, and supports case-insensitive ASCII 8.3 path
components through nested directories. Empty files with a zero first cluster
are supported. Corrupt or prematurely terminated chains return an error or
the valid prefix already read.

Current limits are intentional: the filesystem is read-only; path names use
8.3 short names only; LFN/Unicode names, writes, timestamps, permissions,
journaling, exFAT, FAT12, and FAT16 are not implemented. The FAT32 layer does
not itself provide a physical storage controller driver; it consumes a block
device registered by another driver. Host tests build a FAT32 image on the
RAM-disk device and exercise partition offsets, nested lookup, cross-cluster
reads, empty files, and cycle corruption.

## Boot integration

At boot, after legacy ATA detection, the kernel first tries each detected disk
as a FAT32 superfloppy. If that fails, it scans GPT and tries each discovered
partition range as a FAT32 volume. The first volume that validates is mounted.
The shell's `ls` and `cat` commands fall back to this read-only filesystem
when the in-memory VFS cannot resolve the requested path. Writes remain
available only through the in-memory VFS; FAT32 writes are not implemented.
