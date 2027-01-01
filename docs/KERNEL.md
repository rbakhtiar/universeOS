# Kernel

The UniverseOS kernel is a freestanding C++20 x86-64 kernel loaded through Limine. A small no_std Rust helper component is also present.

Current facilities include CPUID-based CPU discovery, COM1 diagnostics, an IDT with fatal diagnostic stubs for the 32 architecturally defined exception vectors, a Limine memory-map-backed physical allocator, four-level virtual-memory page-table handling, a page-backed kernel heap, framebuffer initialization, and basic PS/2 keyboard and mouse polling.

A complete user-mode process model, protected per-process address spaces, mature multitasking scheduler, and stable system-call ABI are not currently provided. See the subsystem documents for details.
