
#pragma once

#include <stddef.h>
#include <stdint.h>

namespace universe::memory {

struct Statistics {
    size_t capacity;
    size_t used;
    size_t allocations;
};

bool initialize(void* arena, size_t size);
void* allocate(size_t size, size_t alignment = alignof(max_align_t));
bool reset();
Statistics statistics();

}
