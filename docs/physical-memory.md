# Physical memory allocator

UniverseOS now has an early physical page-frame allocator driven by Limine's memory map.

## Current contract

- Manages complete 4 KiB frames whose physical addresses are below 64 GiB.
- Only frames marked LIMINE_MEMMAP_USABLE by Limine are added.
- Frame zero is never returned.
- Allocations return physical addresses, not kernel virtual pointers.
- universe_page_free accepts only aligned addresses currently allocated by this allocator.
- The allocator rejects overflowing input ranges.

## Important limitations

This is an early boot allocator, not a complete virtual-memory subsystem. Do not dereference the physical address returned by universe_page_alloc until UniverseOS implements and initializes a physical-memory direct map (HHDM) or an equivalent mapping.

The allocator currently uses a fixed 64 GiB physical-address ceiling and static bitmaps. The kernel must reserve any additional regions it takes ownership of before using frames for page tables, DMA, or long-lived objects. A future memory-management stage should add HHDM-aware mapping, virtual page tables, allocation zones, and explicit bootloader/kernel reservations.

## Build and test

Run the host-side allocator tests with `make test-memory`. The kernel build also compiles kernel/memory.c and initializes the allocator from Limine's usable memory-map entries during boot.
