# UniverseOS Roadmap

This roadmap describes intended engineering work. A roadmap item is a goal, not a claim that the feature is already implemented or complete. Priorities may change as the project and target hardware become clearer.

For the current verified implementation and compatibility boundaries, see the [README](README.md).

## Current foundation

The repository currently documents and tests a Limine-bootable x86-64 kernel in QEMU, including CPU discovery, an IDT, physical page-frame allocation, virtual-memory mapping, a page-backed kernel heap, framebuffer desktop, and basic PS/2 input. The CI boot smoke test is not a physical-hardware qualification.

## Near-term priorities

- [ ] Improve automated kernel tests and make failures easier to diagnose.
- [ ] Add regression tests for memory allocation, mapping, and invalid inputs.
- [ ] Improve desktop application behavior and input handling.
- [ ] Document kernel architecture, build configuration, and debugging workflow.
- [ ] Add repeatable release notes and artifact integrity checks.

## Kernel and hardware engineering

- [ ] Enable and test individual I/O APIC interrupt routes.
- [ ] Add and validate an APIC timer path.
- [ ] Introduce safe interrupt handling and synchronization primitives.
- [ ] Add SMP support, including appropriate locking and TLB shootdowns.
- [ ] Develop user-mode processes, system calls, and address-space isolation.
- [ ] Improve heap allocation beyond page-granular allocation.
- [ ] Define a block-device API and host-side bounds/error tests.
- [ ] Implement a VirtIO block driver and validate sector I/O in QEMU using disposable disk images.
- [ ] Add bounds-checked GPT partition discovery.
- [ ] Implement a documented filesystem format and a VFS interface.
- [ ] Integrate Files and Notepad only after storage tests pass, including reboot-persistence and corruption tests.
- [ ] Add USB support and device drivers.
- [ ] Add network interfaces and networking protocols.
- [ ] Expand ACPI support and power-management behavior.

## Reliability and security

- [ ] Define and test kernel security boundaries.
- [ ] Add systematic fault and negative-path testing.
- [ ] Review memory safety, privilege transitions, and driver interfaces.
- [ ] Design secure update and installation mechanisms.
- [ ] Document threat assumptions and known security limitations.

## Device compatibility

- [ ] Select a specific target device or development board.
- [ ] Document its firmware, CPU, chipset/SoC, memory map, buses, and peripherals.
- [ ] Identify vendor documentation and driver requirements.
- [ ] Port and test the boot path and drivers on the selected hardware.
- [ ] Record results for each exact device model and firmware configuration.

## Desktop and user experience

- [ ] Improve window management and application consistency.
- [ ] Add persistent user files when storage support is available.
- [ ] Improve accessibility, keyboard navigation, and settings.
- [ ] Add clear system diagnostics and crash reporting suitable for a prototype.

## Release readiness

A feature should be marked complete only after implementation, relevant automated tests, and documented manual verification. Physical-device compatibility should be claimed only after testing on the exact device. Production readiness will require substantially more testing, security review, and hardware validation.
