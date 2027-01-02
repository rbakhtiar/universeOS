# UniverseOS

UniverseOS is an early-stage x86-64 operating-system prototype developed by Raven Software. The project is being used to build and validate a reusable foundation that can be evaluated and adapted for a specific hardware partner after the target device and project scope are agreed.

**Current status:** the repository builds a Limine-bootable x86-64 ISO, and the current CI pipeline successfully boots that ISO in a QEMU virtual machine and observes the kernel's serial boot marker. This is a virtual-machine test, not a claim of compatibility with any physical laptop, SBC, POS terminal, or ARM platform.

## Current implementation

The current kernel includes:

- Limine-based x86-64 boot entry and a freestanding C++20 kernel.
- Framebuffer initialization and a graphical desktop with a launcher, movable windows, and Files, Terminal, Clock, Notepad and Settings apps.
- A virtual in-memory file browser, command shell (`help`, `ls`, `clear`, `date`, `time`, `uptime`, `about`, `cat`, `echo`), CMOS real-time clock, and editable RAM-backed notes.
- Basic PS/2 keyboard and mouse polling. Left and right Shift modifiers are tracked independently.
- A conventional arrow pointer with a dark outline and restrained gold detail.
- A 16 × 20 arrow pointer with save-under rendering; ordinary mouse movement updates only the pointer rectangle.
- Window save-under rendering with coalesced motion updates, so a batch of mouse packets does not repeatedly repaint the window.
- PS/2 mouse initialization that checks device acknowledgements and retries explicit resend requests.
- Bounded input polling, preventing a continuously busy controller from monopolizing the kernel loop.
- Framebuffer channel conversion based on the masks reported by Limine, rather than assuming one fixed RGB/BGR byte order.
- Framebuffer rectangle fills clip using widened coordinates, reject overlapping channel masks, and convert each fill color once per scanline operation.
- Release manifests are checked for safe artifact names and well-formed SHA-256 digests before integrity verification.
- A dark navy and muted-gold desktop palette with a small raven mark in the top bar.
- A small `no_std` Rust helper component.
- CPUID-based x86-64 processor and feature discovery, including a distinction between hardware AVX capability and AVX actually enabled by OSXSAVE/XCR0 state; AVX is never advertised as usable based on the hardware bit alone.
- Boot-time CPU discovery invariant checks and diagnostics for selected features including PCID, SMEP, SMAP, INVPCID, FSGSBASE, ERMS and RDSEED.
- An IDT with fatal diagnostic stubs for the 32 architecturally defined exception vectors; external IRQ routing is not yet enabled.
- A four-level x86-64 virtual memory manager that edits the active page tables, maps and unmaps 4 KiB pages, and translates 4 KiB, 2 MiB and 1 GiB mappings.
- CPU-verified NX page protection: EFER.NXE is enabled only when CPUID reports NX and MSR support; heap pages are non-executable when NX is available.
- A 16 MiB page-backed kernel heap with zero-on-allocation, contiguous virtual page runs and exact-size deallocation at 4 KiB granularity.
- A Limine memory-map-backed physical page-frame allocator (4 KiB frames, bitmap-managed, up to 32 GiB address range).
- Boot-time physical allocator, virtual mapper and heap self-tests covering allocation/release, mapping/translation, invalid requests, duplicate mappings and zeroed heap memory.
- COM1 serial diagnostics, including allocator statistics and the `UNIVERSEOS_BOOT_OK` marker used by CI.
- A build target that verifies the kernel is ELF64 x86-64 and checks the ISO boot catalog.

## Compatibility status

| Target | Status |
| --- | --- |
| QEMU q35, x86-64, BIOS boot | **Validated by CI boot smoke test** |
| Physical x86-64 laptops / industrial PCs | Not yet qualified; requires device-specific evaluation |
| ARM / AArch64 boards, including Rockchip | Not yet ported or validated |
| Any named OEM model | No compatibility claim until tested on that exact model |

The QEMU smoke test boots the ISO with 128 MiB, 512 MiB and 2 GiB of guest RAM. Each configuration must emit serial markers for CPU discovery, IDT installation, the physical allocator self-test, the virtual-memory self-test, the kernel-heap self-test and the final boot marker. The VMM currently edits the active four-level page tables; mapping and unmapping are limited to 4 KiB leaves, while translation can resolve existing 2 MiB and 1 GiB huge-page mappings. NX protection is conditional on CPU support. The heap is page-granular and does not yet provide a sub-page allocator or global C++ new/delete operators. The VMM and heap require serialized access: there are no SMP locks or remote TLB shootdowns, and there is no user-mode address-space transition yet. These are prototype foundations, not production memory isolation.

## Build requirements

On a Debian/Ubuntu-based x86-64 build host, install:

```sh
sudo apt-get update
sudo apt-get install -y build-essential gcc g++ nasm xorriso mtools curl git make qemu-system-x86
```

Install Rust using rustup and add the freestanding target:

```sh
rustup toolchain install stable
rustup target add x86_64-unknown-none
```

Fetch the matching Limine binary branch and build its utility:

```sh
git clone https://github.com/limine-bootloader/limine.git --branch=v8.x-binary --depth=1 limine-binary
make -C limine-binary
```

Build and verify UniverseOS directly:

```sh
make clean
make
```

The generated ISO is `build/universeOS.iso`. The default `make` target runs the `verify` target after building the image.

To run the complete release wrapper, including dependency checks, ISO packaging, SHA-256 manifest generation and integrity verification:

```sh
bash scripts/build.sh
```

The release wrapper uses the same GCC/G++/NASM/Rust toolchain as the Makefile and writes the verified ISO and manifest to `dist/`.

Run the release-manifest regression tests independently:

```sh
ruby tools/release/test_release.rb
```

These tests verify that a valid release passes, while a modified ISO, path-traversal artifact name, or malformed SHA-256 value is rejected.

## Run in QEMU

To boot the ISO in a graphical QEMU window while viewing COM1 diagnostics in the terminal:

```sh
qemu-system-x86_64 \\
  -machine q35 \\
  -m 512M \\
  -cdrom build/universeOS.iso \\
  -boot d \\
  -serial stdio \\
  -monitor none
```

A successful kernel initialization prints:

```text
UNIVERSEOS_BOOT_OK
```

## Continuous integration

The GitHub Actions workflow builds the kernel and ISO, verifies the ELF and ISO boot catalog, boots the image in QEMU and explicitly requires the IDT, physical-memory, virtual-memory and heap self-test markers before accepting the final boot marker. QEMU CI does not validate interactive mouse behavior, physical hardware compatibility, power management, or real OEM peripherals.

## Engineering boundaries and next work

UniverseOS is not a production-ready general-purpose operating system. The current verified target is QEMU x86-64. Before a device-specific release, the project needs a selected target board and engineering review of its boot firmware, memory map, SoC/chipset, buses, peripherals, vendor BSP and driver availability.

The current APIC stage discovers MADT topology, maps the local APIC and I/O APIC MMIO windows with cache controls, enables the local APIC spurious vector, and masks every I/O APIC input. The legacy PIC/PIT remains the active IRQ/timer path; APIC interrupt routing and APIC timer delivery are not yet enabled. The Files app uses demo RAM files, and Notepad saves only to RAM, so neither provides persistent disk storage yet.

The next engineering stages include enabling and testing individual I/O APIC routes, an APIC timer, SMP-safe synchronization and TLB shootdowns, user-mode processes and address-space isolation, a sub-page heap allocator, real storage and USB drivers, network interfaces, full ACPI power management, secure update/installation flows, and systematic testing on the selected physical device. Priorities depend on the target hardware and product requirements.

For the device information needed to scope a port, see [HARDWARE_PORTING.md](HARDWARE_PORTING.md).

## Project reference

- Raven Software developer profile: https://github.com/rbakhtiar
- UniverseOS repository: https://github.com/rbakhtiar/universeOS

**Copyright (C) 2027 Rahim Bakhtiar.** UniverseOS is licensed under the GNU General Public License v3.0 only (GPL-3.0-only).

## Documentation

Project policies and contributor information:

- [Contributing guide](CONTRIBUTING.md)
- [Code of Conduct](CODE_OF_CONDUCT.md)
- [Security policy](SECURITY.md)
- [Governance](GOVERNANCE.md)
- [Development roadmap](ROADMAP.md)
- [Changelog](CHANGELOG.md)

Technical documentation:

- [Architecture overview](docs/ARCHITECTURE.md)
- [Boot process](docs/BOOT_PROCESS.md)
- [Kernel overview](docs/KERNEL.md)
- [Memory management](docs/MEMORY_MANAGEMENT.md)
- [Drivers](docs/DRIVERS.md)
- [Filesystem status and plans](docs/FILESYSTEM.md)
- [Persistent storage design and test plan](docs/STORAGE_DESIGN.md)
- [USB support design and test plan](docs/USB_DESIGN.md)
- [Scheduler status and design](docs/SCHEDULER.md)
- [Interrupts and exceptions](docs/INTERRUPTS.md)
- [System calls](docs/SYSCALLS.md)
- [Building from source](docs/BUILDING.md)
- [Installation and booting](docs/INSTALLATION.md)
- [Testing](docs/TESTING.md)
- [Debugging](docs/DEBUGGING.md)
- [Hardware support](docs/HARDWARE_SUPPORT.md)
- [Frequently asked questions](docs/FAQ.md)
- [Development status and verification levels](docs/DEVELOPMENT_STATUS.md)
- [Internal kernel API reference](docs/API_REFERENCE.md)
- [Desktop application development guide](docs/APP_DEVELOPMENT.md)
- [Known limitations](docs/KNOWN_LIMITATIONS.md)
- [Boot troubleshooting](docs/BOOT_FAILURES.md)
- [Memory map and address-space foundations](docs/MEMORY_MAP.md)
- [Interrupt routing](docs/INTERRUPT_ROUTING.md)
- [Release process](docs/RELEASE_PROCESS.md)
- [Security model and limitations](docs/SECURITY_MODEL.md)

