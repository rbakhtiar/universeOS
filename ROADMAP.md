# UniverseOS Roadmap

This roadmap records intended engineering work. A checked box means the corresponding work has been implemented and verified to the level described in the relevant documentation; a roadmap item is not a claim that a feature already works.

## Current foundation

UniverseOS is a Limine-bootable x86-64 prototype. The current CI pipeline builds the ISO and smoke-boots it in QEMU q35. The kernel has basic CPU discovery, an IDT with fatal diagnostic exception stubs, physical and virtual memory foundations, a page-backed heap, a framebuffer desktop, and basic PS/2 input. Files and notes are currently RAM-backed.

## Milestone 1 — Persistent storage

- [x] Add a checked block-device API for capacity, sector size, bounded reads/writes, flushes, and error reporting; host tests are available via `make storage-test`.
- [ ] Implement VirtIO block-device discovery and initialization for QEMU.
- [ ] Implement safe VirtIO request queues, DMA/buffer constraints, completion handling, timeouts, and device-error paths.
- [ ] Test sector reads and writes against disposable QEMU disk images.
- [ ] Add a read-only GPT parser with header and entry-array CRC checks, overflow checks, and partition-boundary validation.
- [ ] Choose and document a small first filesystem format; implement mount, lookup, directory listing, file creation, reading, writing, and safe metadata updates.
- [ ] Add a VFS interface so applications do not depend on a particular disk format.
- [ ] Connect the Files app and Notepad to the VFS; show save failures accurately.
- [ ] Test persistence across guest reboot, full disks, read-only media, interrupted writes, malformed GPT data, and filesystem corruption.

**Acceptance test:** create a file in QEMU, write known contents, flush and shut down, reboot using the same disposable disk image, and read back identical contents.

## Milestone 2 — USB support

- [ ] Identify the USB controller type exposed by the target machine (begin with a documented QEMU controller configuration).
- [ ] Add PCI enumeration and USB host-controller detection.
- [ ] Implement the selected host-controller driver in stages, with bounded DMA, ownership, timeout, and reset handling.
- [ ] Enumerate USB devices and parse descriptors safely.
- [ ] Add USB HID keyboard support and test key events in QEMU.
- [ ] Add USB HID mouse support and test pointer movement and buttons in QEMU.
- [ ] Design USB mass-storage support as a later milestone, after the host controller and bulk-transfer paths are reliable.
- [ ] Test disconnects, malformed descriptors, stalled transfers, and unsupported devices.

USB storage is deliberately later than USB controller detection and HID input. Do not write to real USB media during early driver development.

## Milestone 3 — Desktop and application improvements

- [ ] Improve window focus, stacking, dragging, resizing, close/minimize behaviour, and input capture.
- [ ] Add reliable file operations through the VFS: create, open, rename, copy, move, and delete, with error handling.
- [ ] Make the Clock app use a validated time source and clearly handle unavailable or invalid time.
- [ ] Add a Settings app and a documented settings-storage format.
- [ ] Refine icons, spacing, typography, themes, and consistent application controls.
- [ ] Add keyboard navigation and accessibility checks.
- [ ] Add desktop regression tests and repeatable manual interaction tests.

Persistent file operations must not be presented as complete until the filesystem and VFS milestones pass their tests.

## Milestone 4 — Advanced kernel foundations

- [ ] Complete interrupt-controller initialization and safely route individual I/O APIC interrupts.
- [ ] Implement and test a reliable APIC timer path and end-of-interrupt handling.
- [ ] Define task and thread structures, saved CPU context, kernel stacks, lifecycle, and scheduler queues.
- [ ] Implement context switching and timer-driven scheduling; test task switching, priorities, starvation, and failure paths.
- [ ] Add synchronization primitives suitable for interrupt and multi-CPU contexts.
- [ ] Implement SMP startup and per-CPU state for the supported QEMU configuration.
- [ ] Add SMP-safe locking, memory allocator protection, and remote TLB shootdowns.
- [ ] Define isolated user address spaces and safe privilege transitions.
- [ ] Implement a documented system-call ABI with argument validation, error handling, and versioning.
- [ ] Test user/kernel boundaries, invalid pointers, privilege isolation, concurrent execution, and CPU startup failures.

A scheduler is not complete merely because multiple task structures exist. User mode is not complete until code executes at reduced privilege with enforced address-space isolation.

## Reliability, security, and hardware qualification

- [ ] Add negative-path, fuzz, and fault-injection tests for parsers and device drivers.
- [ ] Review DMA safety, memory ownership, privilege boundaries, and driver interfaces.
- [ ] Select an exact physical target device only after the QEMU foundations are stable.
- [ ] Record firmware, CPU, chipset, memory map, buses, and peripheral identifiers for each target.
- [ ] Test each supported physical device and firmware configuration separately.
- [ ] Add secure installation and update mechanisms before any production deployment.

## Verification rules

A feature should be marked implemented only when its code exists. Mark it verified only when the relevant automated tests pass and the tested configuration is recorded. QEMU testing does not prove physical-device compatibility. Do not use completion percentages without a defined, measured test basis.



## Storage implementation progress

- Added PCI configuration-mechanism-1 enumeration for x86-64 and classification of transitional/modern VirtIO block PCI IDs.
- Added host-side tests for PCI presence and VirtIO block device-ID classification; run with `make pci-test`.
- This is device discovery only. It does not yet configure PCI BARs, enable bus mastering, negotiate VirtIO features, allocate DMA-safe queues, or perform disk I/O.

The GitHub Actions workflow now compiles/runs the PCI classification and block-API host tests, attaches a disposable 16 MiB VirtIO block disk to each QEMU smoke-test run, and requires the kernel's VirtIO block discovery serial marker. This configuration has been committed but its workflow result has not yet been observed.
