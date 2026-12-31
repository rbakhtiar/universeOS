#pragma once
#include <stddef.h>
#include <stdint.h>

namespace KernelHeap {
// Page-backed, contiguous virtual allocations. Allocation granularity is 4 KiB.
// The first version is single-core and must be externally serialized.
bool initialize();
bool is_initialized();
void* allocate(size_t bytes);
bool deallocate(void* address, size_t bytes);
size_t capacity();
size_t free_bytes();
bool self_test();
}
