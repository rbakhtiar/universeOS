# Memory Management

## Physical memory
The kernel initializes a bitmap-managed physical page-frame allocator from the memory map supplied by Limine. Frames are 4 KiB; the current allocator tracks an address range of up to 32 GiB. Boot-time self-tests exercise allocation and release, including invalid and duplicate requests.

## Virtual memory
The current manager handles four-level x86-64 page tables and edits the active page tables. It maps and unmaps 4 KiB leaves and translates addresses covered by 4 KiB, 2 MiB, and 1 GiB mappings. NX is enabled only when CPU and MSR support are detected; heap pages are non-executable when NX is available.

## Kernel heap
The heap is a 16 MiB page-backed region with zero-on-allocation, contiguous virtual page runs, and exact-size deallocation at 4 KiB granularity. It does not yet provide a sub-page allocator or global C++ new/delete operators.

## Limitations
The VMM and heap require serialized access. SMP locks, remote TLB shootdowns, and user-mode address-space isolation are not implemented. This is not production-grade process isolation.
