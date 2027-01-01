# Persistent Storage Design

## Status

**Block API stage.** A checked synchronous block-device interface and host-side test program have been added. No hardware driver is connected yet: UniverseOS still cannot read or write a disk, and Files/Notepad remain RAM-backed. The VirtIO driver, GPT parser, filesystem, and VFS are still planned.

## Goals

The first persistent-storage milestone should let the kernel safely read and write sectors on a supported virtual disk, mount a simple filesystem, and preserve files across a reboot in QEMU. Physical disks must not be used for early testing.

## Proposed layers

1. **Block-device interface** — a small kernel API for device capacity, logical sector size, bounded reads, and bounded writes. Device errors and timeouts must be reported.
2. **VirtIO block driver (first target)** — implement a QEMU-friendly storage device before attempting AHCI/SATA or NVMe. Validate device discovery, queue setup, DMA constraints, request completion, and error paths against the selected VirtIO specification.
3. **Partition discovery** — begin with a read-only, bounds-checked GPT parser; validate header and entry-array CRCs, sizes, offsets, and overflow before accepting a partition. Keep the whole-disk device distinct from partition devices.
4. **Filesystem implementation** — begin with a deliberately small, documented filesystem or a carefully scoped FAT32 read/write implementation. Do not claim FAT32 support until long-file-name rules, allocation chains, directory updates, and failure cases are tested. Avoid writing to unknown or unsupported filesystems.
5. **VFS layer** — provide kernel-facing mount, lookup, open, read, write, create, list, and close operations so desktop applications do not depend directly on a disk format.
6. **Desktop integration** — replace demo RAM files with mounted storage only after the lower layers pass tests. Notepad should report write failures and only show a save as successful after data has reached the device.

## Safety requirements

- Test first with disposable QEMU disk-image files. Never point experimental code at a real laptop drive or USB disk containing important data.
- Validate every LBA, byte count, sector-size calculation, partition boundary, pointer, and integer operation before I/O.
- Handle partial transfers, timeouts, device removal, read-only media, and I/O errors.
- Use explicit flush/barrier semantics where the device supports them; document the durability guarantees.
- Do not mount unknown filesystems read/write. Prefer read-only mode until a format is fully implemented.
- Keep filesystem metadata updates recoverable where possible; add consistency checks and corruption tests before storing valuable user data.
- Do not let user applications issue raw device I/O.

## Implementation and test sequence

- [x] Add the checked block-device API and host-side boundary/error tests (`make storage-test`).
- [ ] Add a VirtIO block driver and test sector reads/writes in QEMU.
- [ ] Add GPT parsing and malformed-table tests.
- [ ] Implement and test the first filesystem format.
- [ ] Add a VFS interface and mount/unmount lifecycle.
- [ ] Connect Files and Notepad to persistent storage.
- [ ] Add reboot-persistence, full-disk, read-only, interrupted-write, and corrupted-image tests.
- [ ] Update the README only after the corresponding code and CI tests actually pass.

## Initial QEMU test concept

Use a separate disposable raw disk image attached to QEMU as a VirtIO block device, alongside the boot ISO. The exact QEMU device arguments should be added with the driver implementation and validated against the QEMU version used by CI. The test should write a known pattern, flush, reboot the guest, read it back, and compare the bytes.

## Non-goals for the first milestone

The first milestone is not a general-purpose storage stack. It does not promise USB mass storage, SATA/AHCI, NVMe, encryption, journaling, RAID, hot-plug, or physical-laptop compatibility.
