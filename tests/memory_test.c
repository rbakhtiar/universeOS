#include <assert.h>
#include <stdint.h>
#include <stdio.h>

#include "memory.h"

static uint8_t zero_page[UNIVERSE_MEMORY_PAGE_SIZE];

static void test_hhdm_translation_and_zeroed_allocation(void) {
    universe_memory_init();

    assert(universe_phys_to_virt(0x1000) == 0);
    universe_memory_add_region(0x1000, UNIVERSE_MEMORY_PAGE_SIZE);

    uintptr_t offset = (uintptr_t)zero_page - 0x1000;
    universe_memory_set_hhdm_offset((uint64_t)offset);

    assert((uintptr_t)universe_phys_to_virt(0x1000) ==
           (uintptr_t)zero_page);
    assert(universe_phys_to_virt(64ULL * 1024ULL * 1024ULL * 1024ULL) == 0);

    for (size_t i = 0; i < sizeof(zero_page); ++i)
        zero_page[i] = 0xA5;

    uint64_t page = universe_page_alloc_zero();
    assert(page == 0x1000);

    for (size_t i = 0; i < sizeof(zero_page); ++i)
        assert(zero_page[i] == 0);

    assert(universe_page_free(page) == 1);
}

static void test_initial_state(void) {
    universe_memory_init();
    assert(universe_memory_total_pages() == 0);
    assert(universe_memory_free_pages() == 0);
    assert(universe_page_alloc() == 0);
}

static void test_add_allocate_and_free(void) {
    universe_memory_init();
    universe_memory_add_region(0x1000, 4 * UNIVERSE_MEMORY_PAGE_SIZE);

    assert(universe_memory_total_pages() == 4);
    assert(universe_memory_free_pages() == 4);

    uint64_t page = universe_page_alloc();
    assert(page == 0x1000);
    assert(universe_memory_free_pages() == 3);

    assert(universe_page_free(page + 1) == 0);
    assert(universe_page_free(page) == 1);
    assert(universe_page_free(page) == 0);
    assert(universe_memory_free_pages() == 4);
}

static void test_reserved_ranges(void) {
    universe_memory_init();
    universe_memory_add_region(0x1000, 4 * UNIVERSE_MEMORY_PAGE_SIZE);

    universe_memory_reserve(0x2000, UNIVERSE_MEMORY_PAGE_SIZE);
    assert(universe_memory_total_pages() == 3);
    assert(universe_memory_free_pages() == 3);

    for (unsigned int i = 0; i < 3; ++i) {
        uint64_t page = universe_page_alloc();
        assert(page != 0);
        assert(page != 0x2000);
    }

    assert(universe_page_alloc() == 0);
}


static void test_reservations_survive_later_region_additions(void) {
    universe_memory_init();

    /* Reservations may be discovered before or after usable ranges. */
    universe_memory_reserve(0x2000, UNIVERSE_MEMORY_PAGE_SIZE);
    universe_memory_add_region(0x1000, 4 * UNIVERSE_MEMORY_PAGE_SIZE);
    universe_memory_add_region(0x2000, UNIVERSE_MEMORY_PAGE_SIZE);

    assert(universe_memory_total_pages() == 3);
    assert(universe_memory_free_pages() == 3);

    for (unsigned int i = 0; i < 3; ++i) {
        uint64_t page = universe_page_alloc();
        assert(page != 0);
        assert(page != 0x2000);
    }
    assert(universe_page_alloc() == 0);

    /* Repeated and overlapping reservations must not corrupt the counters. */
    universe_memory_init();
    universe_memory_add_region(0x1000, 4 * UNIVERSE_MEMORY_PAGE_SIZE);
    universe_memory_reserve(0x2000, 2 * UNIVERSE_MEMORY_PAGE_SIZE);
    universe_memory_reserve(0x2000, 2 * UNIVERSE_MEMORY_PAGE_SIZE);
    assert(universe_memory_total_pages() == 2);
    assert(universe_memory_free_pages() == 2);
    assert(universe_page_alloc() == 0x1000);
    assert(universe_page_alloc() == 0x4000);
    assert(universe_page_alloc() == 0);
}

static void test_partial_pages_are_excluded(void) {
    universe_memory_init();

    /* Only complete pages 0x2000 and 0x3000 fit in this range. */
    universe_memory_add_region(0x1001, 0x2FFF);

    assert(universe_memory_total_pages() == 2);
    assert(universe_memory_free_pages() == 2);
    assert(universe_page_alloc() == 0x2000);
    assert(universe_page_alloc() == 0x3000);
    assert(universe_page_alloc() == 0);
}

static void test_overflow_and_out_of_range_inputs(void) {
    universe_memory_init();

    universe_memory_add_region(UINT64_MAX - 1023, 8192);
    universe_memory_add_region(0x1000, UINT64_MAX);
    universe_memory_reserve(0x1000, UINT64_MAX);
    universe_memory_add_region(64ULL * 1024ULL * 1024ULL * 1024ULL, 4096);

    assert(universe_memory_total_pages() == 0);
    assert(universe_memory_free_pages() == 0);
}

int main(void) {
    test_initial_state();
    test_hhdm_translation_and_zeroed_allocation();
    test_add_allocate_and_free();
    test_reserved_ranges();
    test_reservations_survive_later_region_additions();
    test_partial_pages_are_excluded();
    test_overflow_and_out_of_range_inputs();

    puts("UniverseOS physical memory allocator tests: PASS");
    return 0;
}
