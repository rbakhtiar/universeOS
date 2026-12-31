#pragma once

#include <stdint.h>
#include <stddef.h>
#include <limine.h>

// Initial physical page-frame allocator for the x86-64 prototype.
// Returned values are physical addresses; this does not map pages virtually.
// The current kernel is single-core with interrupts disabled, so the first
// version does not yet include SMP locking.
namespace PhysicalMemory {
constexpr uint64_t PAGE_SIZE = 4096;
constexpr uint64_t MANAGED_BYTES = 32ULL * 1024ULL * 1024ULL * 1024ULL;
constexpr uint64_t MAX_FRAMES = MANAGED_BYTES / PAGE_SIZE;
constexpr size_t BITMAP_BYTES = static_cast<size_t>(MAX_FRAMES / 8);
constexpr uint64_t RESERVED_LOW_FRAMES = 256; // First 1 MiB.

inline uint8_t used_bitmap[BITMAP_BYTES];
inline uint8_t usable_bitmap[BITMAP_BYTES];
inline uint64_t free_pages = 0;
inline uint64_t usable_pages = 0;
inline uint64_t allocation_hint = RESERVED_LOW_FRAMES;
inline bool ready = false;

static inline bool bit_get(const uint8_t* bitmap, uint64_t frame) {
    return (bitmap[frame / 8] & (1u << (frame % 8))) != 0;
}
static inline void bit_set(uint8_t* bitmap, uint64_t frame) {
    bitmap[frame / 8] |= static_cast<uint8_t>(1u << (frame % 8));
}
static inline void bit_clear(uint8_t* bitmap, uint64_t frame) {
    bitmap[frame / 8] &= static_cast<uint8_t>(~(1u << (frame % 8)));
}

static inline bool initialize(const limine_memmap_response* map) {
    ready = false;
    free_pages = 0;
    usable_pages = 0;
    allocation_hint = RESERVED_LOW_FRAMES;

    for (size_t i = 0; i < BITMAP_BYTES; ++i) {
        used_bitmap[i] = 0xFF;
        usable_bitmap[i] = 0x00;
    }

    if (!map || !map->entries || map->entry_count == 0)
        return false;

    for (uint64_t i = 0; i < map->entry_count; ++i) {
        const limine_memmap_entry* entry = map->entries[i];
        if (!entry || entry->type != LIMINE_MEMMAP_USABLE || entry->length == 0)
            continue;
        if (entry->base > UINT64_MAX - entry->length)
            continue;

        const uint64_t end_address = entry->base + entry->length;
        uint64_t first_frame = entry->base / PAGE_SIZE;
        if ((entry->base % PAGE_SIZE) != 0)
            ++first_frame;
        uint64_t last_frame = end_address / PAGE_SIZE;
        if (first_frame < RESERVED_LOW_FRAMES)
            first_frame = RESERVED_LOW_FRAMES;
        if (last_frame > MAX_FRAMES)
            last_frame = MAX_FRAMES;

        for (uint64_t frame = first_frame; frame < last_frame; ++frame) {
            if (!bit_get(usable_bitmap, frame)) {
                bit_set(usable_bitmap, frame);
                bit_clear(used_bitmap, frame);
                ++usable_pages;
                ++free_pages;
            }
        }
    }

    ready = usable_pages != 0;
    return ready;
}

// Returns an aligned physical frame address, or 0 when no frame is available.
// The caller must map it before dereferencing it.
static inline uint64_t allocate_page() {
    if (!ready || free_pages == 0)
        return 0;

    const uint64_t managed_frame_count = MAX_FRAMES - RESERVED_LOW_FRAMES;
    for (uint64_t scanned = 0; scanned < managed_frame_count; ++scanned) {
        const uint64_t frame = allocation_hint;
        ++allocation_hint;
        if (allocation_hint >= MAX_FRAMES)
            allocation_hint = RESERVED_LOW_FRAMES;

        if (bit_get(usable_bitmap, frame) && !bit_get(used_bitmap, frame)) {
            bit_set(used_bitmap, frame);
            --free_pages;
            return frame * PAGE_SIZE;
        }
    }
    return 0;
}

// Check release eligibility without changing allocator state. This lets
// higher-level allocators preflight a complete range before unmapping it.
static inline bool can_free_page(uint64_t physical_address) {
    if (!ready || physical_address == 0 ||
        (physical_address % PAGE_SIZE) != 0)
        return false;

    const uint64_t frame = physical_address / PAGE_SIZE;
    if (frame < RESERVED_LOW_FRAMES || frame >= MAX_FRAMES)
        return false;
    return bit_get(usable_bitmap, frame) && bit_get(used_bitmap, frame);
}

// Releases only an aligned usable frame that is currently allocated.
// Invalid addresses and double frees are rejected.
static inline bool free_page(uint64_t physical_address) {
    if (!can_free_page(physical_address))
        return false;

    const uint64_t frame = physical_address / PAGE_SIZE;
    bit_clear(used_bitmap, frame);
    ++free_pages;
    if (frame < allocation_hint)
        allocation_hint = frame;
    return true;
}

static inline uint64_t free_page_count() { return free_pages; }
static inline uint64_t usable_page_count() { return usable_pages; }
static inline bool is_initialized() { return ready; }

// Boot-time test: allocate three frames, check uniqueness/alignment, and free.
static inline bool self_test() {
    const uint64_t initial_free_pages = free_pages;
    const uint64_t a = allocate_page();
    const uint64_t b = allocate_page();
    const uint64_t c = allocate_page();

    const bool allocations_ok =
        a != 0 && b != 0 && c != 0 &&
        (a % PAGE_SIZE) == 0 &&
        (b % PAGE_SIZE) == 0 &&
        (c % PAGE_SIZE) == 0 &&
        a != b && a != c && b != c;

    bool releases_ok = true;
    if (a != 0) releases_ok = free_page(a) && releases_ok;
    if (b != 0) releases_ok = free_page(b) && releases_ok;
    if (c != 0) releases_ok = free_page(c) && releases_ok;

    // Invalid, misaligned and duplicate frees must never inflate free counts.
    const bool invalid_free_rejected = !free_page(PAGE_SIZE);
    const bool double_free_rejected = (a == 0) || !free_page(a);
    return allocations_ok && releases_ok &&
           invalid_free_rejected && double_free_rejected &&
           free_pages == initial_free_pages;
}
} // namespace PhysicalMemory
