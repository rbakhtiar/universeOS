# UniverseOS

UniverseOS is an early-stage, freestanding x86-64 operating-system project built around the Limine boot protocol. The project is under active development and is not yet a production-ready desktop or a general-purpose hardware OS.

## Current kernel foundations

- Limine-based x86-64 kernel boot and framebuffer desktop.
- Physical 4 KiB page-frame allocator populated from Limine's usable memory map.
- HHDM-based physical-to-virtual translation and zeroed page allocation.
- Four-level x86-64 page-table mapping, unmapping, and address translation.
- Small page-backed kernel heap with bounded slab size classes.
- CPU exception gates and serial diagnostics.
- Remapped legacy PIC and 100 Hz PIT timer interrupt.
- Cooperative single-core kernel tasks with private stacks.
- Bounded RAM filesystem with directories and multi-page file reads/writes.
- PS/2 polling driver and a small generic device registry.
- Static module runtime with dependency ordering, lifecycle hooks, self-tests, failure tracking, and safe shutdown checks.
- Host-side tests and a QEMU boot smoke test in GitHub Actions.

## Important limitations

This is still a kernel development prototype. The current task scheduler is cooperative, single-core, and runs kernel-mode tasks only. There is no ring-3 user mode, process isolation, syscall ABI, preemptive scheduler, SMP support, or production security model. The RAM filesystem is volatile and has no block device persistence or permission system. The device registry is an early single-core abstraction, not PCI enumeration or a complete driver framework. Input support currently uses the legacy PS/2 controller; USB HID, modern laptops, ARM boards, and specific customer hardware are not claimed as supported.

The physical allocator is bounded to physical addresses below 64 GiB. The virtual memory API currently maps 4 KiB pages and does not reclaim empty intermediate page tables. Heap and device-registry operations are not designed for concurrent SMP or interrupt-context use.

## Build and test

The supported build path is documented in docs/building.md.

From the repository root:

    ./scripts/check-env.sh
    ./scripts/build.sh
    ./scripts/boot-smoke-test.sh

Individual host tests:

    make test-memory
    make test-heap
    make test-vfs
    make test-device

The build produces build/universeOS.iso. The release script copies it to dist/UniverseOS.iso and generates a SHA-256 manifest.

## Development status

Use open pull requests and GitHub Actions runs to review staged work. New kernel foundations should remain behind a development branch until build, host tests, and emulator testing pass and the changes have been reviewed.

## Built-in shell

The development desktop includes a small command line for system information and the RAM filesystem. Try `help`, `uname`, `meminfo`, `uptime`, `devices`, `modules`, `module-status`, `ls`, `cat /etc/boot.txt`, `mkdir /tmp`, `touch /tmp/note`, and `write /tmp/note hello`. This shell currently runs inside the kernel and is intended for development only.

## 100-module architecture

The development branch includes exactly 100 module directories across 10 subsystem groups under `kernel/modules/`. Each directory contains a compiled C descriptor and a module README with its role, source reference, implementation status, and next milestone. The build verifies descriptor count, unique IDs, each folder's README/source pair, descriptor paths, status consistency, and active source references; the kernel reports the catalogue at boot. **This is an architecture catalogue, not 100 completed OS features.** Active entries point to current kernel code, experimental entries point to prototypes, and planned entries are explicit future work.

## Module runtime

The 100-folder catalogue is now backed by a static module runtime. Ten linked
kernel services currently provide runtime operation hooks and boot-time
self-tests: boot, module registry, interrupts, clock, cooperative scheduler,
physical memory, virtual memory, heap, RAM filesystem, and PS/2 input. The
runtime resolves dependencies, detects cycles, records failures, and refuses
to stop a dependency while a dependent module is still running.

The remaining catalogue entries are not claimed as implemented. Planned
modules have no executable registration, and experimental entries remain
separate from the ten modules currently exercised by the runtime.

The `modules` command reports the catalogue states. `module-status` reports linked runtime modules that have bound, reached READY, or failed their startup/self-test hooks.
