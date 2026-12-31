#pragma once
#include <stdint.h>

namespace VirtualMemory {
constexpr uint64_t PAGE_SIZE = 4096;
constexpr uint64_t PAGE_PRESENT = 1ULL << 0;
constexpr uint64_t PAGE_WRITABLE = 1ULL << 1;
constexpr uint64_t PAGE_USER = 1ULL << 2;
constexpr uint64_t PAGE_WRITE_THROUGH = 1ULL << 3;
constexpr uint64_t PAGE_CACHE_DISABLE = 1ULL << 4;
constexpr uint64_t PAGE_GLOBAL = 1ULL << 8;

// The initial implementation edits the active four-level x86-64 page tables.
// It does not take ownership of mapped physical frames. Calls must be serialized.
bool initialize();
bool is_initialized();
bool map_page(uint64_t virtual_address, uint64_t physical_address, uint64_t flags);
bool unmap_page(uint64_t virtual_address, uint64_t* physical_address_out = nullptr);
bool translate(uint64_t virtual_address, uint64_t& physical_address_out);
bool self_test();
}
