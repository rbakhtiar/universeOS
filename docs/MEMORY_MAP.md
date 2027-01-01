# Memory Map and Address-Space Foundations

## Boot-time memory map

UniverseOS receives the firmware-derived memory map through the Limine boot protocol. The physical page-frame allocator uses this information to identify memory it can manage. It must not assume that all physical addresses are usable RAM.

The allocator uses 4 KiB frames and a bitmap, and currently tracks an address range of up to 32 GiB. Allocation decisions must remain within the managed range and must respect the memory-map regions supplied at boot.

## Physical memory

The physical memory manager provides page-frame allocation and release. Its current boot-time self-tests exercise allocation/release and invalid or duplicate requests.

Important rules for future changes:

- Never allocate from firmware-reserved, device, or otherwise unavailable regions.
- Validate address and size arithmetic before calculating region ends.
- Keep page-frame alignment explicit.
- Reject requests outside the allocator's managed range.
- Avoid freeing a frame that is already free or was never allocated.
- Preserve the bootloader memory-map data until all required information has been copied or consumed.

## Virtual memory

The current virtual-memory manager handles four-level x86-64 page tables and edits the active page tables.

- Mapping and unmapping currently operate on 4 KiB leaf pages.
- Address translation can resolve 4 KiB, 2 MiB, and 1 GiB mappings.
- NX support is enabled only when the CPU and required MSR support are detected.
- Heap pages are marked non-executable when NX is available.

The current implementation does not provide SMP-safe page-table updates, remote TLB shootdowns, or isolated user address spaces. The VMM and heap require serialized access.

## Kernel heap

The kernel heap is a 16 MiB page-backed region. It zeroes memory on allocation and manages contiguous virtual page runs with exact-size deallocation at 4 KiB granularity. It does not yet provide a sub-page allocator or global C++ `new`/`delete` operators.

## Future work

Before using this foundation for multiple processes or multiple CPUs, the kernel needs explicit address-space ownership, safe page-table lifetime rules, synchronization, TLB invalidation and remote shootdown support, and tests for concurrent allocation and mapping. User-mode isolation must not be claimed until privilege transitions and per-process address spaces are implemented and tested.
