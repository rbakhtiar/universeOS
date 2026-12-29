#include <assert.h>
#include <stdint.h>
#include <stdio.h>
#include "memory.h"
#include "vmm.h"
#define BACKING_PAGES 128ULL
#define PTE_PRESENT (1ULL << 0)
#define PTE_WRITABLE (1ULL << 1)
#define PTE_USER (1ULL << 2)
#define PTE_ADDRESS_MASK 0x000FFFFFFFFFF000ULL
#define PTE_NO_EXECUTE (1ULL << 63)
static uint8_t backing[BACKING_PAGES * UNIVERSE_MEMORY_PAGE_SIZE]
    __attribute__((aligned(UNIVERSE_MEMORY_PAGE_SIZE)));
static void setup_memory(uint64_t page_count) {
    assert(page_count <= BACKING_PAGES);
    universe_memory_init();
    universe_memory_add_region(0x1000, page_count * UNIVERSE_MEMORY_PAGE_SIZE);
    const uintptr_t offset = (uintptr_t)backing - 0x1000;
    universe_memory_set_hhdm_offset((uint64_t)offset);
    const uint64_t root = universe_page_alloc_zero();
    assert(root == 0x1000);
    universe_vmm_test_set_cr3(root);
    assert(universe_vmm_init() == 1);
    assert(universe_vmm_root_physical() == root);
}
static uint64_t read_leaf_entry_in_root(uint64_t root, uint64_t va) {
    uint64_t *pml4 = (uint64_t *)universe_phys_to_virt(root);
    const uint16_t i4 = (va >> 39) & 0x1FF, i3 = (va >> 30) & 0x1FF;
    const uint16_t i2 = (va >> 21) & 0x1FF, i1 = (va >> 12) & 0x1FF;
    uint64_t *pdpt = (uint64_t *)universe_phys_to_virt(pml4[i4] & PTE_ADDRESS_MASK);
    uint64_t *pd = (uint64_t *)universe_phys_to_virt(pdpt[i3] & PTE_ADDRESS_MASK);
    uint64_t *pt = (uint64_t *)universe_phys_to_virt(pd[i2] & PTE_ADDRESS_MASK);
    return pt[i1];
}

static uint64_t read_leaf_entry(uint64_t va) {
    return read_leaf_entry_in_root(universe_vmm_root_physical(), va);
}

static void assert_user_access_path_clear(uint64_t va) {
    uint64_t *pml4 = (uint64_t *)universe_phys_to_virt(universe_vmm_root_physical());
    const uint16_t i4 = (va >> 39) & 0x1FF, i3 = (va >> 30) & 0x1FF;
    const uint16_t i2 = (va >> 21) & 0x1FF;
    uint64_t e4 = pml4[i4];
    assert((e4 & PTE_USER) == 0);
    uint64_t *pdpt = (uint64_t *)universe_phys_to_virt(e4 & PTE_ADDRESS_MASK);
    uint64_t e3 = pdpt[i3];
    assert((e3 & PTE_USER) == 0);
    uint64_t *pd = (uint64_t *)universe_phys_to_virt(e3 & PTE_ADDRESS_MASK);
    assert((pd[i2] & PTE_USER) == 0);
}

static void assert_user_access_path(uint64_t va) {
    uint64_t *pml4 = (uint64_t *)universe_phys_to_virt(universe_vmm_root_physical());
    const uint16_t i4 = (va >> 39) & 0x1FF, i3 = (va >> 30) & 0x1FF;
    const uint16_t i2 = (va >> 21) & 0x1FF;
    uint64_t e4 = pml4[i4];
    assert((e4 & PTE_USER) != 0);
    uint64_t *pdpt = (uint64_t *)universe_phys_to_virt(e4 & PTE_ADDRESS_MASK);
    uint64_t e3 = pdpt[i3];
    assert((e3 & PTE_USER) != 0);
    uint64_t *pd = (uint64_t *)universe_phys_to_virt(e3 & PTE_ADDRESS_MASK);
    assert((pd[i2] & PTE_USER) != 0);
}
static void test_map_translate_protect_and_unmap(void) {
    setup_memory(32);
    const uint64_t va = 0x0000001234500000ULL;
    const uint64_t pa = universe_page_alloc_zero();
    assert(pa != 0);
    assert(!universe_vmm_map_page(va, pa, UNIVERSE_VMM_WRITE | UNIVERSE_VMM_USER));
    assert(universe_vmm_map_page(va, pa, UNIVERSE_VMM_WRITE |
        UNIVERSE_VMM_USER | UNIVERSE_VMM_NO_EXECUTE) == 1);
    uint64_t translated = 0;
    assert(universe_vmm_translate(va + 0x321, &translated) == 1);
    assert(translated == pa + 0x321);
    uint64_t entry = read_leaf_entry(va);
    assert((entry & (PTE_PRESENT | PTE_WRITABLE | PTE_USER)) ==
           (PTE_PRESENT | PTE_WRITABLE | PTE_USER));
    assert((entry & PTE_ADDRESS_MASK) == pa);
    const uint64_t free_before_duplicate = universe_memory_free_pages();
    assert(universe_vmm_map_page(va, pa, 0) == 0);
    assert(universe_memory_free_pages() == free_before_duplicate);
    assert(universe_vmm_protect_page(va, 0) == 1);
    entry = read_leaf_entry(va);
    assert((entry & PTE_PRESENT) != 0);
    assert((entry & (PTE_WRITABLE | PTE_USER)) == 0);
    assert((entry & PTE_ADDRESS_MASK) == pa);
    assert(universe_vmm_protect_page(
        va, UNIVERSE_VMM_WRITE | UNIVERSE_VMM_USER) == 0);
    assert(universe_vmm_protect_page(
        va, UNIVERSE_VMM_WRITE | UNIVERSE_VMM_USER |
            UNIVERSE_VMM_NO_EXECUTE) == 1);
    entry = read_leaf_entry(va);
    assert((entry & (PTE_WRITABLE | PTE_USER)) ==
           (PTE_WRITABLE | PTE_USER));
    assert((entry & PTE_NO_EXECUTE) != 0);
    assert(universe_vmm_unmap_page(va, &translated) == 1);
    assert(translated == pa);
    assert(universe_vmm_translate(va, &translated) == 0);
    assert(universe_vmm_unmap_page(va, 0) == 0);
    assert(universe_page_free(pa) == 1);
}
static void test_rejects_invalid_addresses_and_flags(void) {
    setup_memory(16);
    assert(universe_vmm_map_page(0x0000800000000000ULL, 0x2000, 0) == 0);
    assert(universe_vmm_map_page(0x1001, 0x2000, 0) == 0);
    assert(universe_vmm_map_page(0x1000, 0x2001, 0) == 0);
    assert(universe_vmm_map_page(0x1000, 0x2000, PTE_PRESENT) == 0);
    assert(universe_vmm_protect_page(0x1001, 0) == 0);
    assert(universe_vmm_protect_page(0x1000, PTE_PRESENT) == 0);
    uint64_t translated = 0;
    assert(universe_vmm_translate(0x0000800000000000ULL, &translated) == 0);
}
static void test_page_table_allocation_rolls_back_on_exhaustion(void) {
    setup_memory(3);
    assert(universe_memory_free_pages() == 2);
    assert(universe_vmm_map_page(0x00400000ULL, 0x8000, 0) == 0);
    assert(universe_memory_free_pages() == 2);
    uint64_t *root = (uint64_t *)universe_phys_to_virt(universe_vmm_root_physical());
    assert(root[0] == 0);
}

static void test_protect_promotes_user_access_at_every_level(void) {
    setup_memory(16);
    const uint64_t va = 0x0000002234500000ULL;
    const uint64_t pa = universe_page_alloc_zero();
    assert(pa != 0);
    assert(universe_vmm_map_page(va, pa, 0) == 1);
    assert((read_leaf_entry(va) & PTE_USER) == 0);
    assert(universe_vmm_protect_page(va + UNIVERSE_MEMORY_PAGE_SIZE,
                                     UNIVERSE_VMM_USER) == 0);
    assert_user_access_path_clear(va);
    assert(universe_vmm_protect_page(va, UNIVERSE_VMM_USER) == 1);
    assert((read_leaf_entry(va) & PTE_USER) != 0);
    assert_user_access_path(va);
    assert(universe_vmm_unmap_page(va, 0) == 1);
    assert(universe_page_free(pa) == 1);
}

static void test_unmap_reclaims_empty_page_table_levels(void) {
    setup_memory(16);
    const uint64_t free_before = universe_memory_free_pages();
    const uint64_t va = 0x0000003234500000ULL;
    const uint64_t pa = universe_page_alloc_zero();
    assert(pa != 0);
    assert(universe_memory_free_pages() == free_before - 1);
    assert(universe_vmm_map_page(va, pa, UNIVERSE_VMM_WRITE) == 1);
    assert(universe_memory_free_pages() == free_before - 4);
    uint64_t unmapped = 0;
    assert(universe_vmm_unmap_page(va, &unmapped) == 1);
    assert(unmapped == pa);
    assert(universe_memory_free_pages() == free_before - 1);
    assert(universe_page_free(pa) == 1);
    assert(universe_memory_free_pages() == free_before);
}
static void test_nx_feature_detection(void) {
    universe_vmm_test_set_nx_supported(0);
    setup_memory(16);
    assert(!universe_vmm_no_execute_enabled());
    const uint64_t space = universe_vmm_space_create();
    const uint64_t page = universe_page_alloc_zero();
    assert(space && page);
    assert(!universe_vmm_space_map_page(
        space, 0x0000000010000000ULL, page,
        UNIVERSE_VMM_USER | UNIVERSE_VMM_NO_EXECUTE));
    assert(universe_page_free(page));
    assert(universe_vmm_space_destroy(space));

    universe_vmm_test_set_nx_supported(1);
    setup_memory(16);
    assert(universe_vmm_no_execute_enabled());
}

static void test_isolated_user_address_spaces(void) {
    setup_memory(64);
    const uint64_t kernel_root = universe_vmm_root_physical();
    const uint64_t va = 0x0000000040000000ULL;
    const uint64_t pa_a = universe_page_alloc_zero();
    const uint64_t pa_b = universe_page_alloc_zero();
    assert(pa_a && pa_b && pa_a != pa_b);

    const uint64_t space_a = universe_vmm_space_create();
    const uint64_t space_b = universe_vmm_space_create();
    assert(space_a && space_b && space_a != space_b);

    assert(!universe_vmm_space_map_page(
        space_a, va, pa_a, UNIVERSE_VMM_USER | UNIVERSE_VMM_WRITE));
    assert(universe_vmm_space_map_page(
        space_a, va, pa_a, UNIVERSE_VMM_USER | UNIVERSE_VMM_WRITE |
        UNIVERSE_VMM_NO_EXECUTE) == 1);
    assert((read_leaf_entry_in_root(space_a, va) & PTE_NO_EXECUTE) != 0);
    assert(universe_vmm_space_map_page(
        space_b, va, pa_b, UNIVERSE_VMM_USER) == 1);

    uint64_t translated = 0;
    assert(universe_vmm_space_translate(space_a, va + 73, &translated) == 1);
    assert(translated == pa_a + 73);
    assert(universe_vmm_space_translate(space_b, va + 73, &translated) == 1);
    assert(translated == pa_b + 73);
    assert(universe_vmm_space_translate(kernel_root, va, &translated) == 0);

    assert(universe_vmm_space_map_page(
        space_a, 0xFFFF800000000000ULL, pa_a, UNIVERSE_VMM_USER) == 0);
    assert(universe_vmm_space_map_page(
        space_a, 0, pa_a, UNIVERSE_VMM_USER) == 0);
    assert(universe_vmm_space_map_page(
        space_a, va, pa_b, UNIVERSE_VMM_USER) == 0);
    assert(universe_vmm_space_map_page(
        space_a, va + UNIVERSE_MEMORY_PAGE_SIZE, pa_b,
        UNIVERSE_VMM_USER | UNIVERSE_VMM_GLOBAL) == 0);
    assert(universe_vmm_space_protect_page(
        space_a, va, UNIVERSE_VMM_USER | UNIVERSE_VMM_WRITE) == 0);
    assert(universe_vmm_space_protect_page(
        space_a, va, UNIVERSE_VMM_USER) == 1);
    assert((read_leaf_entry_in_root(space_a, va) & PTE_NO_EXECUTE) == 0);
    assert(universe_vmm_space_protect_page(
        space_a, va, UNIVERSE_VMM_USER | UNIVERSE_VMM_GLOBAL) == 0);

    assert(universe_vmm_space_activate(space_a) == 1);
    assert(universe_vmm_translate(va, &translated) == 1);
    assert(translated == pa_a);
    assert(universe_vmm_space_activate(space_b) == 1);
    assert(universe_vmm_translate(va, &translated) == 1);
    assert(translated == pa_b);

    assert(universe_vmm_space_destroy(space_b) == 0);
    assert(universe_vmm_space_activate(kernel_root) == 1);
    assert(universe_vmm_space_unmap_page(space_a, va, &translated) == 1);
    assert(translated == pa_a);
    assert(universe_vmm_space_destroy(space_a) == 1);
    assert(universe_vmm_space_destroy(space_b) == 1);
    assert(universe_vmm_space_activate(space_a) == 0);
    assert(universe_page_free(pa_a) == 1);
    assert(universe_page_free(pa_b) == 1);
    assert(universe_memory_free_pages() == 63);
}

int main(void) {
    test_map_translate_protect_and_unmap();
    test_rejects_invalid_addresses_and_flags();
    test_page_table_allocation_rolls_back_on_exhaustion();
    test_protect_promotes_user_access_at_every_level();
    test_unmap_reclaims_empty_page_table_levels();
    test_nx_feature_detection();
    test_isolated_user_address_spaces();
    puts("UniverseOS virtual memory tests: PASS");
    return 0;
}
