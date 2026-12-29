#include <stdint.h>
#include <stddef.h>

#include "memory.h"

/*
 * Early physical page-frame allocator.
 *
 * The allocator manages physical frames below 64 GiB. Two bitmaps are used:
 * - usable_bitmap: frames supplied as usable by the bootloader memory map.
 * - allocated_bitmap: frames currently allocated or not available.
 *
 * It deliberately returns physical addresses only. Do not dereference them
 * until a physical-memory direct map / HHDM is implemented.
 */
#define UNIVERSE_PAGE_SIZE 4096ULL
#define UNIVERSE_MAX_PHYSICAL_MEMORY (64ULL * 1024ULL * 1024ULL * 1024ULL)
#define UNIVERSE_MAX_PAGES (UNIVERSE_MAX_PHYSICAL_MEMORY / UNIVERSE_PAGE_SIZE)
#define UNIVERSE_BITMAP_SIZE ((UNIVERSE_MAX_PAGES + 7ULL) / 8ULL)

static uint8_t usable_bitmap[UNIVERSE_BITMAP_SIZE];
static uint8_t allocated_bitmap[UNIVERSE_BITMAP_SIZE];
/* Reservations survive later additions of overlapping usable memory ranges. */
static uint8_t reserved_bitmap[UNIVERSE_BITMAP_SIZE];

static uint64_t managed_pages = 0;
static uint64_t free_pages = 0;
static uint64_t next_search_page = 1;
static int memory_ready = 0;
static uint64_t hhdm_offset = 0;
static int hhdm_ready = 0;

static void bit_set(uint8_t *bitmap, uint64_t page) {
    bitmap[page / 8ULL] |= (uint8_t)(1U << (page % 8ULL));
}

static void bit_clear(uint8_t *bitmap, uint64_t page) {
    bitmap[page / 8ULL] &= (uint8_t)~(1U << (page % 8ULL));
}

static int bit_test(const uint8_t *bitmap, uint64_t page) {
    return (bitmap[page / 8ULL] >> (page % 8ULL)) & 1U;
}

static uint64_t clamp_page(uint64_t page) {
    return page > UNIVERSE_MAX_PAGES ? UNIVERSE_MAX_PAGES : page;
}

void universe_memory_init(void) {
    for (uint64_t i = 0; i < UNIVERSE_BITMAP_SIZE; ++i) {
        usable_bitmap[i] = 0;
        allocated_bitmap[i] = 0xFF;
        reserved_bitmap[i] = 0;
    }

    managed_pages = 0;
    free_pages = 0;
    next_search_page = 1; /* Physical page zero is never allocated. */
    hhdm_offset = 0;
    hhdm_ready = 0;
    memory_ready = 1;
}

/*
 * Add only ranges explicitly identified as usable by the bootloader.
 * Partial pages at the beginning or end are excluded.
 */
void universe_memory_add_region(uint64_t address, uint64_t length) {
    if (!memory_ready || length == 0)
        return;

    if (length > UINT64_MAX - address)
        return;

    uint64_t end_address = address + length;
    if (end_address <= address)
        return;

    uint64_t first_page = address / UNIVERSE_PAGE_SIZE;
    if ((address % UNIVERSE_PAGE_SIZE) != 0)
        ++first_page;

    uint64_t end_page = end_address / UNIVERSE_PAGE_SIZE;

    if (first_page < 1)
        first_page = 1;

    first_page = clamp_page(first_page);
    end_page = clamp_page(end_page);

    if (first_page >= end_page)
        return;

    for (uint64_t page = first_page; page < end_page; ++page) {
        if (!bit_test(usable_bitmap, page) &&
            !bit_test(reserved_bitmap, page)) {
            bit_set(usable_bitmap, page);
            bit_clear(allocated_bitmap, page);
            ++managed_pages;
            ++free_pages;
        }
    }

    if (first_page < next_search_page)
        next_search_page = first_page;
}

/*
 * Remove a range from allocator ownership. This is intended for reservations
 * made after usable regions have been added.
 */
void universe_memory_reserve(uint64_t address, uint64_t length) {
    if (!memory_ready || length == 0)
        return;

    if (length > UINT64_MAX - address)
        return;

    uint64_t end_address = address + length;
    if (end_address <= address)
        return;

    uint64_t first_page = address / UNIVERSE_PAGE_SIZE;
    uint64_t end_page;

    if (end_address >= UNIVERSE_MAX_PHYSICAL_MEMORY) {
        end_page = UNIVERSE_MAX_PAGES;
    } else {
        end_page = end_address / UNIVERSE_PAGE_SIZE;
        if ((end_address % UNIVERSE_PAGE_SIZE) != 0)
            ++end_page;
    }

    if (first_page < 1)
        first_page = 1;

    first_page = clamp_page(first_page);
    end_page = clamp_page(end_page);

    if (first_page >= end_page)
        return;

    for (uint64_t page = first_page; page < end_page; ++page) {
        bit_set(reserved_bitmap, page);
        if (bit_test(usable_bitmap, page)) {
            bit_clear(usable_bitmap, page);
            --managed_pages;

            if (!bit_test(allocated_bitmap, page))
                --free_pages;
        }

        bit_set(allocated_bitmap, page);
    }

    if (first_page < next_search_page)
        next_search_page = first_page;
}

/* Return a 4 KiB-aligned physical address, or zero when exhausted. */
uint64_t universe_page_alloc(void) {
    if (!memory_ready || free_pages == 0)
        return 0;

    for (uint64_t examined = 0; examined < UNIVERSE_MAX_PAGES - 1ULL; ++examined) {
        uint64_t page = next_search_page;

        ++next_search_page;
        if (next_search_page >= UNIVERSE_MAX_PAGES)
            next_search_page = 1;

        if (page == 0)
            continue;

        if (bit_test(usable_bitmap, page) &&
            !bit_test(allocated_bitmap, page)) {
            bit_set(allocated_bitmap, page);
            --free_pages;
            return page * UNIVERSE_PAGE_SIZE;
        }
    }

    return 0;
}

/*
 * Allocate an aligned run of physical frames. alignment_pages must be a
 * non-zero power of two; page zero is permanently excluded.
 */
uint64_t universe_page_alloc_contiguous(uint64_t page_count,
                                         uint64_t alignment_pages) {
    if (!memory_ready || page_count == 0 || free_pages < page_count ||
        alignment_pages == 0 ||
        (alignment_pages & (alignment_pages - 1ULL)) != 0)
        return 0;

    const uint64_t mask = alignment_pages - 1ULL;
    uint64_t first = next_search_page < 1 ? 1 : next_search_page;
    if (first > UINT64_MAX - mask)
        first = UNIVERSE_MAX_PAGES;
    else
        first = (first + mask) & ~mask;

    for (uint32_t pass = 0; pass < 2; ++pass) {
        uint64_t candidate = pass == 0 ? first : alignment_pages;
        const uint64_t limit = pass == 0 ? UNIVERSE_MAX_PAGES : first;

        while (candidate < limit &&
               candidate < UNIVERSE_MAX_PAGES &&
               page_count <= UNIVERSE_MAX_PAGES - candidate) {
            uint64_t offset = 0;
            for (; offset < page_count; ++offset) {
                const uint64_t page = candidate + offset;
                if (!bit_test(usable_bitmap, page) ||
                    bit_test(allocated_bitmap, page))
                    break;
            }

            if (offset == page_count) {
                for (uint64_t i = 0; i < page_count; ++i)
                    bit_set(allocated_bitmap, candidate + i);

                free_pages -= page_count;
                next_search_page = candidate + page_count;
                if (next_search_page >= UNIVERSE_MAX_PAGES)
                    next_search_page = 1;

                return candidate * UNIVERSE_PAGE_SIZE;
            }

            if (candidate > UINT64_MAX - alignment_pages)
                break;
            candidate += alignment_pages;
        }
    }

    return 0;
}

/*
 * Free a complete run only after validating every frame. A failed request
 * leaves allocator state and accounting unchanged.
 */
int universe_page_free_contiguous(uint64_t address, uint64_t page_count) {
    if (!memory_ready || address == 0 ||
        (address % UNIVERSE_PAGE_SIZE) != 0 || page_count == 0)
        return 0;

    const uint64_t first_page = address / UNIVERSE_PAGE_SIZE;
    if (first_page < 1 || first_page >= UNIVERSE_MAX_PAGES ||
        page_count > UNIVERSE_MAX_PAGES - first_page)
        return 0;

    for (uint64_t i = 0; i < page_count; ++i) {
        const uint64_t page = first_page + i;
        if (!bit_test(usable_bitmap, page) ||
            !bit_test(allocated_bitmap, page))
            return 0;
    }

    for (uint64_t i = 0; i < page_count; ++i) {
        bit_clear(allocated_bitmap, first_page + i);
        ++free_pages;
    }

    if (first_page < next_search_page)
        next_search_page = first_page;

    return 1;
}

/* Free only frames that this allocator currently owns and has allocated. */
int universe_page_free(uint64_t address) {
    if (!memory_ready || address == 0 ||
        (address % UNIVERSE_PAGE_SIZE) != 0)
        return 0;

    uint64_t page = address / UNIVERSE_PAGE_SIZE;

    if (page >= UNIVERSE_MAX_PAGES ||
        !bit_test(usable_bitmap, page) ||
        !bit_test(allocated_bitmap, page))
        return 0;

    bit_clear(allocated_bitmap, page);
    ++free_pages;

    if (page < next_search_page)
        next_search_page = page;

    return 1;
}

void universe_memory_set_hhdm_offset(uint64_t offset) {
    hhdm_offset = offset;
    hhdm_ready = 1;
}

/* Convert a managed physical address into its Limine HHDM virtual address. */
void *universe_phys_to_virt(uint64_t address) {
    if (!memory_ready || !hhdm_ready ||
        address >= UNIVERSE_MAX_PHYSICAL_MEMORY ||
        hhdm_offset > UINT64_MAX - address)
        return 0;

    return (void *)(uintptr_t)(hhdm_offset + address);
}

/*
 * Allocate a page and zero it through the HHDM. Returns the physical address.
 * If no direct-map translation is available, the frame is returned to pool.
 */
uint64_t universe_page_alloc_zero(void) {
    uint64_t address = universe_page_alloc();
    if (address == 0)
        return 0;

    volatile uint8_t *bytes =
        (volatile uint8_t *)universe_phys_to_virt(address);

    if (!bytes) {
        universe_page_free(address);
        return 0;
    }

    for (uint64_t i = 0; i < UNIVERSE_PAGE_SIZE; ++i)
        bytes[i] = 0;

    return address;
}

uint64_t universe_memory_free_pages(void) {
    return memory_ready ? free_pages : 0;
}

/* Number of pages currently managed, not the machine's installed RAM total. */
uint64_t universe_memory_total_pages(void) {
    return memory_ready ? managed_pages : 0;
}
