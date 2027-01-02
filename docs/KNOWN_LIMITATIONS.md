# Known Limitations

This document records important limitations of the current UniverseOS prototype. It is intentionally conservative: a feature is not considered supported merely because related code exists or the kernel builds.

## Platform and boot

- The current target is x86-64 and the validated automated environment is QEMU q35.
- Physical laptops, industrial PCs and named OEM models are not qualified unless separately tested and documented.
- ARM/AArch64 platforms are not ported or validated.
- A successful QEMU boot is not evidence of physical hardware compatibility.

## Kernel and CPU

- The IDT provides fatal diagnostic exception stubs, not a complete recoverable exception-handling system.
- There is no general-purpose scheduler, user-mode process model, process isolation, or stable system-call ABI.
- The current kernel is a single-core prototype. SMP-safe locks and remote TLB shootdowns are absent.
- Virtual-memory mapping/unmapping edits active page tables and requires serialized access. Mapping operations support 4 KiB leaves; translation can resolve existing huge-page mappings.
- The kernel heap is page-backed with 4 KiB granularity; it is not a sub-page allocator.
- APIC discovery and MMIO mapping exist, but I/O APIC inputs remain masked. Legacy PIC/PIT is the active interrupt/timer path; APIC routing and APIC timer delivery are not enabled.
- Full ACPI power management is not implemented.

## Storage and files

- There is no working persistent block-device driver or disk-backed filesystem.
- PCI enumeration and VirtIO block device identification are discovery features only. They do not perform block reads or writes.
- GPT partition parsing and a persistent VFS/filesystem remain planned.
- The Files app includes demonstration/RAM-backed content. Notepad saves are lost on reboot.
- Wallpaper images can be packaged into the boot ISO as Limine modules and decoded as P3 PPM within documented size limits. This is not general disk or USB file browsing.
- JPEG and PNG decoding are not implemented.

## Devices and connectivity

- Current keyboard/mouse input is basic PS/2 polling.
- USB host-controller support, USB HID, and USB mass storage are not implemented.
- Complete SATA/NVMe, audio, Wi-Fi, Ethernet, GPU acceleration, battery and laptop-specific peripheral support is not claimed.
- No physical peripheral compatibility should be inferred from QEMU tests.

## Desktop and applications

- The desktop apps are kernel-resident, not independent user-mode processes.
- There is no third-party application SDK or compatibility layer for Linux/Windows applications.
- The built-in bitmap font does not provide scalable vector fonts, full Unicode shaping, or font-file loading.
- Settings preferences are runtime-only and reset on reboot.
- Automated CI does not fully validate interactive desktop appearance, mouse behaviour or every app workflow; manual testing is still required.

## Security and production readiness

- UniverseOS is an early-stage prototype, not a production-ready general-purpose operating system.
- The current architecture does not provide user/process isolation.
- A passing build or QEMU test is not a security audit.
- Secure installation, update, recovery and rollback workflows require further design and testing.
- Before a hardware deployment, the exact device, firmware, memory map, chipset, storage controller and peripherals must be evaluated.

## Reporting a newly found limitation

When reporting a limitation or bug, include the UniverseOS commit, build environment, QEMU machine and RAM settings (or exact physical device/firmware details), reproduction steps, expected and actual behaviour, and relevant serial output. Update this document when a limitation is resolved, and link the implementation and test evidence.
