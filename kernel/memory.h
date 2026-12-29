#pragma once

#include <stdint.h>

#ifdef __cplusplus
extern "C" {
#endif

#define UNIVERSE_MEMORY_PAGE_SIZE 4096ULL

void universe_memory_init(void);
void universe_memory_add_region(uint64_t address, uint64_t length);
void universe_memory_reserve(uint64_t address, uint64_t length);

uint64_t universe_page_alloc(void);
int universe_page_free(uint64_t address);

uint64_t universe_memory_free_pages(void);
uint64_t universe_memory_total_pages(void);

#ifdef __cplusplus
}
#endif
