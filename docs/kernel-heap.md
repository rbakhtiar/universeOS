# Kernel heap

The early kernel heap has two allocation paths:

- Requests of 1–2048 bytes use 16-byte-aligned slab size classes (16 through
  2048 bytes). Allocation state is tracked to reject invalid and double frees.
- Requests larger than 2048 bytes use a page-backed allocation. The heap
  obtains an aligned contiguous physical run, accesses it through the HHDM,
  zeroes the entire allocation, and returns a 16-byte-aligned payload after
  private metadata. Large allocations are bounded by the largest contiguous
  run of usable physical memory.

Both paths return their backing frames to the physical allocator when freed.
Large allocation frees require the exact pointer returned by kmalloc; interior
pointers and repeated frees are rejected. The allocator is still a single-core
early-boot heap without locks, per-CPU caches, interrupt-safe allocation, or
SMP synchronization. Do not use it from concurrent interrupt paths until that
contract is extended and tested.
