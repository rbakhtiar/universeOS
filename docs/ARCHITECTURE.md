# Architecture

## Scope
UniverseOS is an early-stage freestanding C++20 x86-64 operating-system prototype. It uses Limine for boot handoff and currently targets QEMU q35. It is not a production general-purpose OS.

## Boot and runtime path
1. Firmware starts Limine.
2. Limine loads the kernel and supplies boot information, including memory-map and framebuffer details.
3. The kernel performs early CPU discovery and initialization.
4. The kernel installs an IDT with fatal diagnostic exception stubs.
5. Physical allocation, virtual-memory mapping, and kernel-heap facilities are initialized and self-tested.
6. The graphical environment and basic input handling run in the current kernel environment.

## Implemented foundations
- Limine boot integration and freestanding C++20 kernel.
- CPUID-based CPU feature discovery and COM1 diagnostics.
- IDT exception diagnostic stubs.
- Bitmap-backed physical page-frame allocator and four-level virtual-memory manager.
- Page-backed kernel heap.
- Framebuffer desktop and basic PS/2 input polling.
- QEMU boot smoke tests.

## Boundaries
The current VMM edits active page tables and lacks SMP-safe synchronization and remote TLB shootdowns. User-mode processes, protected address spaces, persistent storage, USB, networking, and full ACPI power management are not yet implemented. APIC discovery and MMIO mapping exist, but I/O APIC inputs remain masked and legacy PIC/PIT remains the active IRQ/timer path.
