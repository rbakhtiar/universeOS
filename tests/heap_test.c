#include <assert.h>
#include <stdint.h>
#include <stddef.h>
#include <stdio.h>

#include "memory.h"
#include "heap.h"

#define TEST_PAGE_COUNT 16ULL

static uint8_t backing[TEST_PAGE_COUNT * UNIVERSE_MEMORY_PAGE_SIZE]
    __attribute__((aligned(UNIVERSE_MEMORY_PAGE_SIZE)));

static void setup_heap(void) {
    universe_memory_init();
    universe_memory_add_region(0x1000,
        TEST_PAGE_COUNT * UNIVERSE_MEMORY_PAGE_SIZE);

    const uintptr_t offset = (uintptr_t)backing - 0x1000;
    universe_memory_set_hhdm_offset((uint64_t)offset);
    universe_heap_init();

    assert(universe_memory_free_pages() == TEST_PAGE_COUNT);
}

static void test_size_classes_and_alignment(void) {
    const size_t sizes[] = {1, 16, 17, 32, 33, 64, 65, 128, 256, 512, 1024, 2048};

    for (size_t i = 0; i < sizeof(sizes) / sizeof(sizes[0]); ++i) {
        void *pointer = universe_kmalloc(sizes[i]);
        assert(pointer != 0);
        assert(((uintptr_t)pointer & 15U) == 0);

        uint8_t *bytes = (uint8_t *)pointer;
        bytes[0] = (uint8_t)(i + 1);
        bytes[sizes[i] - 1] = (uint8_t)(i + 9);

        assert(universe_kfree(pointer) == 1);
        assert(universe_kfree(pointer) == 0);
    }

    assert(universe_kmalloc((size_t)-1) == 0);
    assert(universe_memory_free_pages() == TEST_PAGE_COUNT);
}

static void test_invalid_and_null_frees(void) {
    void *pointer = universe_kmalloc(48);
    assert(pointer != 0);

    assert(universe_kfree((uint8_t *)pointer + 1) == 0);
    assert(universe_kfree(0) == 1);
    assert(universe_kfree(pointer) == 1);
    assert(universe_memory_free_pages() == TEST_PAGE_COUNT);
}

static void test_slab_growth_and_reclamation(void) {
    void *blocks[300];

    for (size_t i = 0; i < 300; ++i) {
        blocks[i] = universe_kmalloc(8);
        assert(blocks[i] != 0);
    }

    /* 300 16-byte blocks require two backing pages. */
    assert(universe_memory_free_pages() == TEST_PAGE_COUNT - 2);

    for (size_t i = 0; i < 300; ++i)
        assert(universe_kfree(blocks[i]) == 1);

    assert(universe_memory_free_pages() == TEST_PAGE_COUNT);
}

static void test_large_allocations_and_reclamation(void) {
    void *two_kib_plus = universe_kmalloc(2049);
    assert(two_kib_plus != 0);
    assert(((uintptr_t)two_kib_plus & 15U) == 0);
    ((uint8_t *)two_kib_plus)[0] = 0xA5;
    ((uint8_t *)two_kib_plus)[2048] = 0x5A;
    assert(((uint8_t *)two_kib_plus)[0] == 0xA5);
    assert(((uint8_t *)two_kib_plus)[2048] == 0x5A);
    assert(universe_memory_free_pages() == TEST_PAGE_COUNT - 1);
    assert(universe_kfree((uint8_t *)two_kib_plus + 1) == 0);
    assert(universe_kfree(two_kib_plus) == 1);
    assert(universe_kfree(two_kib_plus) == 0);

    void *multi_page = universe_kmalloc(9000);
    assert(multi_page != 0);
    assert(((uintptr_t)multi_page & 15U) == 0);
    ((uint8_t *)multi_page)[0] = 0x11;
    ((uint8_t *)multi_page)[4095] = 0x22;
    ((uint8_t *)multi_page)[8999] = 0x33;
    assert(((uint8_t *)multi_page)[0] == 0x11);
    assert(((uint8_t *)multi_page)[4095] == 0x22);
    assert(((uint8_t *)multi_page)[8999] == 0x33);
    assert(universe_memory_free_pages() == TEST_PAGE_COUNT - 3);
    assert(universe_kfree(multi_page) == 1);
    assert(universe_memory_free_pages() == TEST_PAGE_COUNT);

    /* An impossible contiguous request must leave accounting unchanged. */
    assert(universe_kmalloc(TEST_PAGE_COUNT * UNIVERSE_MEMORY_PAGE_SIZE) == 0);
    assert(universe_memory_free_pages() == TEST_PAGE_COUNT);
}

int main(void) {
    setup_heap();
    test_size_classes_and_alignment();
    test_invalid_and_null_frees();
    test_slab_growth_and_reclamation();
    test_large_allocations_and_reclamation();

    puts("UniverseOS kernel heap tests: PASS");
    return 0;
}
