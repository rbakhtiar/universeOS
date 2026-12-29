# Physical memory allocator

UniverseOS now has an early physical page-frame allocator driven by Limine's memory map.

## Current contract

- Manages complete 4 KiB frames whose physical addresses are below 64 GiB.
- Only frames marked LIMINE_MEMMAP_USABLE by Limine are added.
- Frame zero is never returned.
- Explicitly reserved frames remain unavailable even if an overlapping usable range is added later; repeated/overlapping reservations do not corrupt allocator counters.
- Allocations return physical addresses, not kernel virtual pointers.
- universe_page_free accepts only aligned addresses currently allocated by this allocator.
- The allocator rejects overflowing input ranges.

## Important limitations

This is an early boot allocator, not a complete virtual-memory subsystem. Do not dereference the physical address returned by universe_page_alloc until UniverseOS implements and initializes a physical-memory direct map (HHDM) or an equivalent mapping.

The allocator currently uses a fixed 64 GiB physical-address ceiling and static bitmaps. The kernel must reserve any additional regions it takes ownership of before using frames for page tables, DMA, or long-lived objects. A future memory-management stage should add HHDM-aware mapping, virtual page tables, allocation zones, and explicit bootloader/kernel reservations.

## Build and test

Run the host-side allocator tests with `make test-memory`. The tests cover reservation-before-region ordering, repeated/overlapping reservations, overflow rejection, partial pages, allocation/free accounting, and HHDM zeroing. The kernel build also compiles kernel/memory.c and initializes the allocator from Limine's usable memory-map entries during boot.

## Early kernel heap

UniverseOS now includes a single-core slab heap for small kernel allocations. It obtains zeroed 4 KiB pages from the physical frame allocator and maps them through the Limine HHDM. Size classes are 16, 32, 64, 128, 256, 512, 1024, and 2048 bytes. Larger requests use contiguous page-backed allocations, zeroed through the HHDM, with private metadata and exact-pointer free validation. Both allocation paths return their backing frames to the page allocator. Blocks and large payloads are 16-byte aligned. The heap remains single-core and unsynchronized; do not use it from concurrent interrupt paths or SMP code yet. The current implementation is not synchronized for SMP or concurrent interrupt use; introduce locks/IRQ-safe allocation rules before enabling those execution paths.

## Early virtual-memory manager

The x86-64 VMM now walks the active four-level page-table root from CR3 using Limine's HHDM. It can create intermediate tables for 4 KiB mappings, map and unmap pages, and translate virtual addresses, including existing 2 MiB and 1 GiB huge-page mappings. Mapping flags currently cover writable, user, write-through, cache-disable and global. New page-table pages are allocated zeroed. The current API is single-core and does not reclaim empty intermediate page tables; it is not yet a complete process address-space or demand-paging system. A QEMU boot self-test maps a page at a free canonical virtual address, writes/reads it, checks translation, unmaps it, and frees its data page.

## Legacy PIC and PIT timer interrupts

The IDT includes the 16 remapped legacy PIC vectors (32-47). The 8259 PIC is remapped to avoid CPU exception vectors and all IRQs remain masked until enabled. The kernel can program PIT channel 0 at 100 Hz and enable only IRQ0. A small interrupt dispatcher counts timer ticks and sends PIC end-of-interrupt acknowledgements. The boot test waits for three real timer interrupts before declaring the timer online. Keyboard/mouse remain polled; this stage does not yet enable their IRQ lines, APIC routing, SMP, or interrupt-safe heap locking.

## Cooperative kernel tasks

A small round-robin cooperative scheduler now supports up to eight kernel tasks, each with a private 16 KiB kernel stack. Tasks are created with an entry function and argument, yield explicitly, and return to the kernel when all runnable tasks finish. The context switch saves/restores the x86-64 SysV callee-saved registers. This is not preemptive scheduling, does not provide privilege separation or per-process page tables, and assumes a single CPU. The QEMU startup test runs two yielding tasks and checks their completion counters.

## In-memory filesystem

UniverseOS now includes a bounded RAM filesystem with a root directory, nested directories, regular files, absolute-path lookup, and offset-based read/write operations. File data is stored in zeroed 4 KiB physical pages and accessed through the HHDM; each file is limited to 64 KiB and the metadata table supports up to 128 nodes. The implementation rejects dot/dot-dot path components and does not yet provide persistence, block-device I/O, permissions, mounts, symlinks, or a general VFS driver interface. Host tests exercise nested paths, rejection cases, multi-page reads/writes, offsets, and size limits; the QEMU boot test creates and verifies a small file.

## PS/2 input driver module

The legacy PS/2 controller code is separated from the desktop into `kernel/drivers/ps2.c`. The driver owns controller I/O, bounded wait loops, mouse initialization/acknowledgement, and keyboard-versus-auxiliary byte routing. The desktop retains keyboard scan-code translation and mouse packet interpretation, but polls through the driver API rather than directly issuing port I/O. This remains a polling driver; keyboard and mouse IRQ handlers, USB HID, hot-plug, and a general device/bus manager remain future work.

## Generic device registry

The kernel includes a bounded 32-entry device registry with named devices, type/state metadata, and optional read/write/control callbacks. Registration rejects duplicate or overlong names, and operations are dispatched only for online or degraded devices. The boot path registers `serial0`, `framebuffer0`, `pit0`, and `ps2-controller`; desktop input is obtained through the registry rather than calling the PS/2 driver directly. This is an initial single-core registry, not PCI enumeration, bus discovery, hot-plug, DMA management, or a complete device model.

## Built-in development shell

The graphical terminal executes `help`, `uname`, `meminfo`, `uptime`, `devices`, `ls [path]`, `cat path`, `mkdir path`, `touch path`, `write path text`, `echo text`, and `clear`. File and directory commands use the bounded RAM filesystem. The QEMU boot test exercises help, directory listing, file write and file read before checking the shell-ready marker. This shell is built into the kernel; it is not a user-space process and must move behind a syscall boundary before user applications are introduced.

## Early-kernel SIMD policy

Kernel C and C++ objects are currently compiled with MMX/SSE/SSE2/AVX code generation disabled. This is intentional: the early kernel does not yet configure FPU/SIMD control state or save/restore extended register state across exceptions, timer interrupts, and cooperative task switches. Enabling compiler-generated SIMD before those mechanisms exist can cause #UD faults or corrupt interrupted/task state. Re-enable SIMD only alongside CPU feature checks, CR0/CR4/XCR0 setup, FPU ownership policy, and XSAVE/FXSAVE state management in the interrupt and task context paths.


The RAM filesystem now also supports truncation and sparse files. Unallocated holes read as zeroes; shrinking a file releases pages beyond the new end and zeroes the retained page tail so old data cannot reappear after a later extension. Writes report a successfully written prefix if a later page allocation fails. The built-in shell's `write` command truncates an existing file before replacing its contents.


The built-in shell's `modules` command reads the compile-time module catalogue and reports its total plus active, experimental, and planned descriptor counts. It does not dynamically load modules; descriptors are architecture documentation and status metadata.


## Contiguous frame allocation

The allocator also supports aligned contiguous runs through
universe_page_alloc_contiguous(page_count, alignment_pages). Alignment must be a
non-zero power of two measured in 4 KiB pages. Page zero is never returned.
universe_page_free_contiguous validates the entire run before changing any
bitmap entries, so a partial or invalid free cannot corrupt free-page counts.
The allocator tests cover alignment, invalid arguments, successful run reuse,
and all-or-nothing free validation.
