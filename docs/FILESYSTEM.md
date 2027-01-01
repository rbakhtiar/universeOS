# Filesystem

## Current status

The Files app currently displays demo files held in RAM. Notepad notes are also RAM-backed. These are volatile prototype features, not a persistent on-disk filesystem. Data may be lost on restart.

The current kernel does not yet include a block-device interface or storage driver. It therefore does not establish support for a physical disk, partition format, FAT, ext4, NTFS, or another persistent filesystem. Do not store important data in the current prototype.

## Planned implementation

The proposed first target is a VirtIO block device in QEMU, using disposable disk-image files. This gives the project a controllable test device before attempting physical storage hardware.

The work is split into layers:

1. A bounded block-device API with explicit error reporting.
2. A VirtIO block driver, initially tested only in QEMU.
3. A bounds-checked, CRC-validating GPT partition parser.
4. A small, documented filesystem implementation with read/write and metadata validation.
5. A virtual filesystem (VFS) interface for mount, lookup, open, read, write, create, list, and close.
6. Files and Notepad integration after storage and filesystem tests pass.

The detailed architecture, safety requirements, and test sequence are in [Persistent Storage Design](STORAGE_DESIGN.md).

## Required tests before claiming persistence

- Sector reads and writes against a disposable QEMU disk image.
- Invalid LBA, length overflow, out-of-range partition, and malformed GPT rejection.
- Filesystem create/read/write/delete and directory traversal tests.
- Full-disk and read-only-device behavior.
- Flush and reboot-persistence test: write a known file, flush, reboot, remount, and compare its contents.
- Corrupted metadata and interrupted-write tests.

## Safety boundary

Early testing must use disposable virtual disk images, never a real drive containing important files. Unsupported filesystems must not be mounted read/write. Applications must use the VFS rather than issuing raw device I/O.

**Status remains planned, not implemented, until code is integrated and the tests above pass.**
