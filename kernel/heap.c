#include <stdint.h>
#include <stddef.h>

#include "memory.h"
#include "heap.h"

#define UNIVERSE_HEAP_MAGIC 0x554E495645525345ULL
#define UNIVERSE_HEAP_PAGE_SIZE 4096ULL
#define UNIVERSE_HEAP_CLASS_COUNT 8ULL
#define UNIVERSE_HEAP_MAX_BLOCKS 256ULL
#define UNIVERSE_HEAP_MAX_ALLOCATION 2048ULL

typedef struct UniverseSlabPage {
    uint64_t magic;
    uint64_t physical_address;
    uint32_t block_size;
    uint32_t total_slots;
    uint32_t free_slots;
    uint32_t class_index;
    void *free_list;
    struct UniverseSlabPage *next;
    uint64_t allocation_bitmap[4];
} UniverseSlabPage;

static const uint32_t block_sizes[UNIVERSE_HEAP_CLASS_COUNT] = {
    16, 32, 64, 128, 256, 512, 1024, 2048
};

#define ALIGN_UP(value, alignment) \
    (((value) + ((alignment) - 1ULL)) & ~((alignment) - 1ULL))

#define HEAP_DATA_OFFSET ALIGN_UP(sizeof(UniverseSlabPage), 16ULL)

static UniverseSlabPage *slab_lists[UNIVERSE_HEAP_CLASS_COUNT];
static int heap_ready = 0;

static int is_allocated(const UniverseSlabPage *page, uint32_t index) {
    return (page->allocation_bitmap[index / 64U] >> (index % 64U)) & 1ULL;
}

static void mark_allocated(UniverseSlabPage *page, uint32_t index) {
    page->allocation_bitmap[index / 64U] |= 1ULL << (index % 64U);
}

static void mark_free(UniverseSlabPage *page, uint32_t index) {
    page->allocation_bitmap[index / 64U] &= ~(1ULL << (index % 64U));
}

void universe_heap_init(void) {
    if (heap_ready)
        return;

    /* slab_lists is zero-initialized in the kernel's .bss segment. */
    heap_ready = universe_memory_total_pages() != 0;
}

static UniverseSlabPage *create_slab(uint32_t class_index) {
    const uint32_t block_size = block_sizes[class_index];
    const uint64_t physical = universe_page_alloc_zero();

    if (physical == 0)
        return 0;

    UniverseSlabPage *page =
        (UniverseSlabPage *)universe_phys_to_virt(physical);

    if (!page) {
        universe_page_free(physical);
        return 0;
    }

    page->magic = UNIVERSE_HEAP_MAGIC;
    page->physical_address = physical;
    page->block_size = block_size;
    page->class_index = class_index;
    page->free_list = 0;
    page->next = slab_lists[class_index];

    const uint64_t available =
        UNIVERSE_HEAP_PAGE_SIZE - HEAP_DATA_OFFSET;
    uint64_t slots = available / block_size;

    if (slots > UNIVERSE_HEAP_MAX_BLOCKS)
        slots = UNIVERSE_HEAP_MAX_BLOCKS;

    if (slots == 0) {
        universe_page_free(physical);
        return 0;
    }

    page->total_slots = (uint32_t)slots;
    page->free_slots = (uint32_t)slots;

    uint8_t *data = (uint8_t *)page + HEAP_DATA_OFFSET;

    for (uint32_t i = 0; i < page->total_slots; ++i) {
        void *block = data + ((uint64_t)i * block_size);
        *(void **)block = page->free_list;
        page->free_list = block;
    }

    slab_lists[class_index] = page;
    return page;
}

void *universe_kmalloc(size_t size) {
    if (!heap_ready)
        return 0;

    if (size == 0)
        size = 1;

    if (size > UNIVERSE_HEAP_MAX_ALLOCATION)
        return 0;

    uint32_t class_index = 0;
    while (class_index < UNIVERSE_HEAP_CLASS_COUNT &&
           block_sizes[class_index] < size)
        ++class_index;

    if (class_index >= UNIVERSE_HEAP_CLASS_COUNT)
        return 0;

    UniverseSlabPage *page = slab_lists[class_index];

    while (page && page->free_slots == 0)
        page = page->next;

    if (!page)
        page = create_slab(class_index);

    if (!page || !page->free_list)
        return 0;

    void *block = page->free_list;
    page->free_list = *(void **)block;

    const uintptr_t data_start =
        (uintptr_t)page + (uintptr_t)HEAP_DATA_OFFSET;
    const uintptr_t block_address = (uintptr_t)block;
    const uint64_t offset = block_address - data_start;

    if (block_address < data_start ||
        (offset % page->block_size) != 0) {
        return 0;
    }

    const uint32_t index = (uint32_t)(offset / page->block_size);

    if (index >= page->total_slots || is_allocated(page, index))
        return 0;

    mark_allocated(page, index);
    --page->free_slots;
    return block;
}

int universe_kfree(void *pointer) {
    if (!pointer)
        return 1;

    if (!heap_ready)
        return 0;

    /*
     * Search only heap-owned slab lists before reading any page metadata.
     * This makes invalid pointers safe to reject instead of blindly masking
     * an arbitrary virtual address and dereferencing it as a slab header.
     */
    const uintptr_t address = (uintptr_t)pointer;

    for (uint32_t class_index = 0;
         class_index < UNIVERSE_HEAP_CLASS_COUNT;
         ++class_index) {
        UniverseSlabPage *page = slab_lists[class_index];

        while (page) {
            const uintptr_t page_start = (uintptr_t)page;
            const uintptr_t data_start = page_start + HEAP_DATA_OFFSET;
            const uintptr_t page_end = page_start + UNIVERSE_HEAP_PAGE_SIZE;

            if (address >= data_start && address < page_end) {
                if (page->magic != UNIVERSE_HEAP_MAGIC ||
                    page->class_index != class_index ||
                    page->block_size != block_sizes[class_index] ||
                    page->total_slots == 0 ||
                    page->total_slots > UNIVERSE_HEAP_MAX_BLOCKS)
                    return 0;

                const uintptr_t offset = address - data_start;

                if ((offset % page->block_size) != 0)
                    return 0;

                const uint32_t index =
                    (uint32_t)(offset / page->block_size);

                if (index >= page->total_slots ||
                    !is_allocated(page, index))
                    return 0;

                mark_free(page, index);
                *(void **)pointer = page->free_list;
                page->free_list = pointer;
                ++page->free_slots;

                if (page->free_slots == page->total_slots) {
                    UniverseSlabPage **link = &slab_lists[class_index];

                    while (*link && *link != page)
                        link = &(*link)->next;

                    if (*link != page)
                        return 0;

                    *link = page->next;

                    const uint64_t physical = page->physical_address;
                    page->magic = 0;

                    if (!universe_page_free(physical)) {
                        page->magic = UNIVERSE_HEAP_MAGIC;
                        page->next = slab_lists[class_index];
                        slab_lists[class_index] = page;
                        return 0;
                    }
                }

                return 1;
            }

            page = page->next;
        }
    }

    return 0;
}
