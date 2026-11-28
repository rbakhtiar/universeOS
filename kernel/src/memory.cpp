
#include "kernel/memory.hpp"

namespace universe::memory {

static uint8_t* heap_start = nullptr;
static size_t heap_capacity = 0;
static size_t heap_offset = 0;
static size_t allocation_count = 0;

bool initialize(void* arena, size_t size) {
    if (arena == nullptr || size == 0)
        return false;

    heap_start = static_cast<uint8_t*>(arena);
    heap_capacity = size;
    heap_offset = 0;
    allocation_count = 0;

    return true;
}

void* allocate(size_t size, size_t alignment) {
    if (!heap_start || size == 0)
        return nullptr;

    if (alignment == 0 ||
        (alignment & (alignment - 1)) != 0)
        return nullptr;

    uintptr_t base = reinterpret_cast<uintptr_t>(heap_start);

    if (base > UINTPTR_MAX - heap_offset)
        return nullptr;

    uintptr_t current = base + heap_offset;

    size_t padding =
        (alignment - (current & (alignment - 1)))
        & (alignment - 1);

    if (padding > heap_capacity - heap_offset)
        return nullptr;

    size_t start = heap_offset + padding;

    if (size > heap_capacity - start)
        return nullptr;

    heap_offset = start + size;
    allocation_count++;

    return heap_start + start;
}

bool reset() {
    if (!heap_start)
        return false;

    heap_offset = 0;
    allocation_count = 0;

    return true;
}

Statistics statistics() {
    return {
        heap_capacity,
        heap_offset,
        allocation_count
    };
}

}
