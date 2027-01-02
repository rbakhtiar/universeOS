# API Reference

## Scope and stability

UniverseOS is an early-stage freestanding x86-64 kernel prototype. This document describes selected internal C++ interfaces currently present in the source tree. They are **kernel-internal interfaces**, not a stable public application ABI. Signatures and behaviour may change between commits.

There is currently no user-mode process model, stable system-call ABI, dynamic application loader, or supported third-party application SDK. The desktop applications are kernel-resident.

## CPU discovery — `kernel/arch/x86_64/cpu.hpp`

Namespace: `CPU`

- `bool initialize()` — reads supported CPUID leaves and records processor information.
- `const Information& information()` — returns the recorded vendor, brand, family/model, logical processor count, APIC ID and selected feature flags.
- `bool self_test()` — runs the CPU information invariants.

The `Information` structure includes flags for TSC, MSR, APIC/x2APIC, SSE variants, XSAVE/OSXSAVE, AVX usability, PCID, SMEP, SMAP, NX and other selected features. Hardware AVX capability is distinguished from AVX being enabled by OSXSAVE/XCR0 state. Discovery does not itself enable every reported processor feature.

## Physical memory — `kernel/pmm.hpp`

Namespace: `PhysicalMemory`

- `initialize(const limine_memmap_response*)` — initializes the bitmap allocator from the Limine memory map.
- `allocate_page()` — returns an aligned physical 4 KiB frame address, or zero on failure.
- `can_free_page(uint64_t)` — checks whether an address is an allocated, releasable frame.
- `free_page(uint64_t)` — releases an eligible frame.
- `free_page_count()`, `usable_page_count()` — return allocator counts.
- `is_initialized()`, `self_test()` — report initialization and run the boot-time test.

Returned addresses are physical addresses; they must not be dereferenced as ordinary pointers without an appropriate mapping. The allocator is an initial single-core implementation without SMP locking.

## Virtual memory — `kernel/arch/x86_64/vmm.hpp`

Namespace: `VirtualMemory`

- `initialize()`, `is_initialized()`
- `supports_no_execute()`
- `map_page(virtual_address, physical_address, flags)`
- `unmap_page(virtual_address, physical_address_out)`
- `translate(virtual_address, physical_address_out)`
- `query_page(virtual_address, physical_address_out, flags_out)`
- `self_test()`

The page size is 4096 bytes. Flags include present, writable, user, write-through, cache-disable, global and no-execute. Mapping/unmapping operate on 4 KiB leaves; translation can resolve existing 4 KiB, 2 MiB and 1 GiB mappings. The initial manager edits active page tables, requires serialized access, and does not implement SMP-safe TLB shootdowns or process address spaces. Mapped physical frames remain caller-owned.

## Kernel heap — `kernel/mm/heap.hpp`

Namespace: `KernelHeap`

- `initialize()`, `is_initialized()`
- `allocate(size_t bytes)` — returns a pointer or null on failure.
- `deallocate(void* address, size_t bytes)` — releases an allocation when the supplied address and size are valid.
- `capacity()`, `free_bytes()`, `self_test()`

The heap is page-backed and has 4 KiB allocation granularity. It is a single-core implementation and requires external serialization. It is not a general-purpose sub-page allocator.

## Interrupt and timer interfaces

### IDT — `kernel/arch/x86_64/idt.hpp`

Namespace: `IDT`

- `initialize()` — installs gates for 32 architectural exceptions and 16 remapped legacy PIC IRQs. External interrupts remain masked until the interrupt controller is initialized.

Exception stubs provide fatal diagnostics; this is not a complete recoverable exception system.

### Timer — `kernel/arch/x86_64/timer.hpp`

Namespace: `Timer`

- `initialize()` — configures legacy 8259 PIC and PIT channel 0 at approximately 100 Hz and enables IRQ0.
- `is_initialized()`
- `ticks()`
- `irq_count(uint8_t irq)`
- `spurious_irq_count()`
- `self_test()`

The legacy PIC/PIT remains the active IRQ/timer path. APIC routing and APIC timer delivery are not enabled.

## ACPI and APIC

### ACPI — `kernel/arch/x86_64/acpi.hpp`

Namespace: `ACPI`

Inspection helpers validate and read RSDP, SDT, root-table entries and MADT information from caller-provided memory ranges:

- `inspect_rsdp(address, out)`
- `inspect_sdt(address, available, out)`
- `inspect_root_table(address, available, out)`
- `read_root_table_entry(address, available, index, physical_address_out)`
- `inspect_madt(address, available, out)`

The output structures describe table metadata, local APIC address, processor/APIC records, I/O APICs and interrupt overrides. These helpers inspect supplied memory; they are not a complete ACPI subsystem.

### APIC — `kernel/arch/x86_64/apic.hpp`

Namespace: `APIC`

- `initialize(const ACPI::MadtInfo&)`
- `is_initialized()`
- `io_apic_count()`

Current initialization discovers/maps APIC resources and masks I/O APIC inputs. It does not enable general I/O APIC routing or APIC timer delivery.

## PCI discovery — `kernel/pci.hpp`

Namespace: `PCI`

- `config_read(bus, slot, function, offset)` — reads PCI configuration mechanism #1 on x86-64.
- `present(id_register)` — checks whether a vendor ID is present.
- `is_virtio_block(const Device&)` — recognizes the documented transitional and modern VirtIO block IDs.
- `enumerate(callback)` — enumerates present PCI functions and optionally calls a callback for each device.

Enumeration is discovery only. It does not configure BARs, enable bus mastering, set up DMA, negotiate VirtIO features, create queues, or perform block I/O.

## PS/2 mouse packet helper — `kernel/mouse.hpp`

Namespace: `UniverseMouse`

- `reset(Packet&)` — resets packet assembly.
- `process(Packet&, State&, uint8_t)` — consumes a byte and returns true when a complete valid three-byte packet updates the state.

This helper parses basic three-byte PS/2 mouse packets; it is not a USB HID interface.

## Error handling and usage cautions

Check boolean return values and null pointers. Do not assume an allocator, mapping, or device operation succeeded. Respect the documented initialization order and serialization requirements. These interfaces are internal implementation details and should not be treated as safe for untrusted callers.
