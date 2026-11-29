#include <stdint.h>
#include <stddef.h>

#define UNIVERSE_PAGE_SIZE 4096ULL
#define UNIVERSE_MAX_PAGES 32768ULL
#define UNIVERSE_BITMAP_SIZE (UNIVERSE_MAX_PAGES / 8ULL)

static uint8_t page_bitmap[UNIVERSE_BITMAP_SIZE];
static uint64_t total_pages = UNIVERSE_MAX_PAGES;
static uint64_t free_pages = 0;
static int memory_ready = 0;

static void bitmap_set(uint64_t page) {
    page_bitmap[page / 8] |= (uint8_t)(1U << (page % 8));
}

static void bitmap_clear(uint64_t page) {
    page_bitmap[page / 8] &= (uint8_t)~(1U << (page % 8));
}

static int bitmap_test(uint64_t page) {
    return (page_bitmap[page / 8] >> (page % 8)) & 1U;
}

void universe_memory_init(void) {
    for (uint64_t i = 0; i < UNIVERSE_BITMAP_SIZE; ++i)
        page_bitmap[i] = 0xFF;

    free_pages = 0;
    memory_ready = 1;
}

/* Mark a physical memory range as usable. */
void universe_memory_add_region(uint64_t address, uint64_t length) {
    if (!memory_ready || length == 0)
        return;

    uint64_t first = (address + UNIVERSE_PAGE_SIZE - 1) /
                     UNIVERSE_PAGE_SIZE;
    uint64_t end = (address + length) / UNIVERSE_PAGE_SIZE;

    if (end > total_pages)
        end = total_pages;

    for (uint64_t page = first; page < end; ++page) {
        if (bitmap_test(page)) {
            bitmap_clear(page);
            ++free_pages;
        }
    }
}

/* Reserve pages used by the kernel, bootloader, or hardware. */
void universe_memory_reserve(uint64_t address, uint64_t length) {
    if (!memory_ready || length == 0)
        return;

    uint64_t first = address / UNIVERSE_PAGE_SIZE;
    uint64_t end = (address + length + UNIVERSE_PAGE_SIZE - 1) /
                   UNIVERSE_PAGE_SIZE;

    if (end > total_pages)
        end = total_pages;

    for (uint64_t page = first; page < end; ++page) {
        if (!bitmap_test(page)) {
            bitmap_set(page);
            if (free_pages > 0)
                --free_pages;
        }
    }
}

uint64_t universe_page_alloc(void) {
    if (!memory_ready || free_pages == 0)
        return 0;

    for (uint64_t page = 1; page < total_pages; ++page) {
        if (!bitmap_test(page)) {
            bitmap_set(page);
            --free_pages;
            return page * UNIVERSE_PAGE_SIZE;
        }
    }

    return 0;
}

int universe_page_free(uint64_t address) {
    if (!memory_ready || address == 0 ||
        address % UNIVERSE_PAGE_SIZE != 0)
        return 0;

    uint64_t page = address / UNIVERSE_PAGE_SIZE;

    if (page >= total_pages || !bitmap_test(page))
        return 0;

    bitmap_clear(page);
    ++free_pages;
    return 1;
}

uint64_t universe_memory_free_pages(void) {
    return free_pages;
}

uint64_t universe_memory_total_pages(void) {
    return total_pages;
}
