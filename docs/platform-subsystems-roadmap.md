# UniverseOS platform and operating-system implementation plan

This document is an engineering plan and acceptance checklist. A listed subsystem is
not implemented merely because its design or directory exists. Mark a gate complete
only when the code is integrated into the boot path and the corresponding tests pass.

## Current verified baseline

- x86-64 Limine boot path and ELF64 ISO packaging.
- QEMU boot smoke tests at 128 MiB, 512 MiB, and 2 GiB.
- Physical and virtual memory management with host-side PMM tests.
- Kernel heap self-test.
- IDT exception and legacy PIC IRQ entry path.
- PIT IRQ0 timer self-test.

The current timer work is under review in PR #9. This baseline does not establish
physical-laptop compatibility.

## 1. APIC and IOAPIC

- [ ] Discover the RSDP from the boot protocol or firmware configuration.
- [ ] Validate ACPI checksums and parse the RSDT/XSDT and MADT with strict bounds.
- [ ] Discover the local APIC address, processor APIC IDs, IOAPIC address ranges,
      GSI bases, and interrupt-source overrides.
- [ ] Map APIC/IOAPIC MMIO as uncached device memory; do not use ordinary cacheable
      RAM mappings.
- [ ] Enable the local APIC only when CPUID and MSR capability checks pass.
- [ ] Mask legacy PIC delivery after verified APIC routing is active.
- [ ] Route the timer and a test device interrupt through IOAPIC redirection entries.
- [ ] Test spurious vectors, EOI ordering, masked lines, and invalid MADT data.

Acceptance: QEMU tests with a supported APIC configuration pass; unsupported or
malformed firmware tables fail safely and leave interrupts disabled.

## 2. Scheduler and task switching

- [ ] Define an architecture-owned interrupt/context frame with compile-time offsets.
- [ ] Add guarded kernel stacks and explicit task lifecycle states.
- [ ] Implement a cooperative context switch and a two-task register/stack test.
- [ ] Add a preemption-safe run queue only after interrupt entry/exit is validated.
- [ ] Keep scheduler locks and interrupt-state handling correct on a single CPU.
- [ ] Add idle task, yield, exit, and timer-preemption tests.
- [ ] Defer SMP scheduling until per-CPU state and inter-processor interrupts exist.

Acceptance: repeated context switches preserve all required registers, stack
alignment, interrupt state, and task isolation in QEMU stress tests.

## 3. User mode and system calls

- [ ] Add per-task address spaces and user/supervisor page-table permissions.
- [ ] Ensure user mappings cannot reach kernel text, kernel data, or device MMIO.
- [ ] Configure a TSS and a dedicated ring-0 stack for privilege transitions.
- [ ] Implement a syscall entry path with a documented ABI and validated arguments.
- [ ] Add copy-from-user/copy-to-user routines that reject unmapped or privileged pages.
- [ ] Load a minimal ring-3 test program and verify controlled syscall return.
- [ ] Test invalid pointers, privilege violations, and process termination.

Acceptance: a ring-3 test cannot read or write protected kernel memory; malformed
syscalls fail without crashing the kernel.

## 4. Filesystem and storage drivers

- [ ] Define block-device operations with bounded reads, writes, and error returns.
- [ ] Add PCI enumeration and identify storage controllers before driver binding.
- [ ] Implement a QEMU-supported virtio-blk or AHCI path with DMA constraints checked.
- [ ] Add a read-only FAT32 implementation first, including partition bounds checks.
- [ ] Add write support only after crash-consistency and corruption tests exist.
- [ ] Add VFS mount points, file handles, directory traversal, and path validation.
- [ ] Test truncated images, malformed BPB/GPT metadata, out-of-range I/O, and
      simulated device errors.

Acceptance: QEMU can mount a test disk, read known files, reject malformed images,
and survive repeated I/O tests. Write support requires separate integrity tests.

## 5. USB and networking

- [ ] Add PCI configuration-space enumeration and safe BAR sizing.
- [ ] Implement xHCI controller discovery, reset, capability parsing, and bounded
      command/event rings before attempting USB device classes.
- [ ] Add USB keyboard support with transfer-ring and disconnect/error handling.
- [ ] Define network-device and packet-buffer interfaces.
- [ ] Implement one emulated NIC path in QEMU, then bounded Ethernet and ARP handling.
- [ ] Add IPv4 and ICMP echo as the first network milestone; TCP comes later.
- [ ] Validate all packet lengths, descriptors, DMA addresses, and ring indices.

Acceptance: QEMU USB input and a QEMU user-networking ping test pass repeatedly;
malformed descriptors and packets are rejected safely.

## 6. Power management and ACPI

- [ ] Reuse the validated ACPI table parser from APIC bring-up.
- [ ] Parse FADT and DSDT/SSDT only with strict table-length and checksum checks.
- [ ] Add a safe ACPI power-off path for QEMU before attempting sleep states.
- [ ] Add timer calibration and CPU idle support with a tested fallback.
- [ ] Add thermal and battery interfaces only when the relevant firmware devices
      and methods are understood.
- [ ] Treat suspend/resume as a separate milestone requiring device-state restoration.

Acceptance: QEMU power-off works on supported firmware; unsupported ACPI methods
fail safely without writing guessed values to hardware registers.

## 7. Security isolation

- [ ] Enforce W^X for kernel and user mappings where supported.
- [ ] Enable SMEP/SMAP only after CPU support and supervisor access paths are tested.
- [ ] Separate user and kernel address spaces and prevent user access to MMIO.
- [ ] Validate syscall pointers, file paths, packet lengths, and driver descriptors.
- [ ] Add stack guards, allocator invariants, and kernel panic diagnostics.
- [ ] Add negative tests for page permissions, privilege boundaries, and malformed input.

Acceptance: automated negative tests demonstrate that user-mode code cannot access
kernel-only pages and invalid inputs do not silently corrupt kernel state.

## 8. Physical hardware validation

Physical hardware validation cannot be completed in a QEMU-only CI environment.
It requires actual target laptops, their firmware settings, and repeatable test logs.

- [ ] Maintain a supported-hardware matrix (model, CPU, firmware version, boot mode).
- [ ] Test UEFI boot from removable media without modifying internal storage.
- [ ] Capture serial/console logs and record detected ACPI, PCI, storage, USB, and NIC
      devices for each machine.
- [ ] Test keyboard, touchpad, display, storage, network, battery, thermal, reboot,
      and power-off behavior.
- [ ] Verify recovery procedures and never claim a device supported from emulator
      results alone.

Acceptance: each supported model has a reproducible signed-off test report. A model
not physically tested remains marked unverified.

## Integration rules

1. Keep each subsystem in a focused pull request with a small reviewable diff.
2. Require a clean build, host tests, ISO verification, and QEMU boot tests.
3. Add negative tests for malformed firmware, descriptors, metadata, and user input.
4. Never unmask a hardware interrupt before its handler, EOI path, and device state
   are ready.
5. Never enable user mode before address-space isolation and privilege-transition
   tests pass.
6. Never enable DMA-capable devices before buffer ownership and DMA address limits
   are enforced.
7. Never label a subsystem complete based on documentation, stubs, or file counts.

## Status policy

Use only these labels in progress reports:

- **Implemented and tested**: code is integrated and the acceptance tests pass.
- **Implemented, not hardware-verified**: emulator tests pass, physical device tests do not.
- **In progress**: some code exists but acceptance gates remain.
- **Not implemented**: no working integrated implementation exists.

Percentages are optional estimates and must never replace these evidence-based labels.
