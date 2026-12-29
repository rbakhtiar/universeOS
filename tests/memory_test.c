#include <assert.h>
#include <stdint.h>
#include <stdio.h>

#include "memory.h"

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
    test_add_allocate_and_free();
    test_reserved_ranges();
    test_partial_pages_are_excluded();
    test_overflow_and_out_of_range_inputs();

    puts("UniverseOS physical memory allocator tests: PASS");
    return 0;
}
