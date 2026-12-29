#pragma once

#include <stddef.h>

#ifdef __cplusplus
extern "C" {
#endif

/* Initializes the single-core, early-boot page-backed heap. Call once. */
void universe_heap_init(void);

/* Allocations are 16-byte aligned and limited to 2048 bytes for now. */
void *universe_kmalloc(size_t size);

/* Returns 1 when a live heap block was freed; 0 for invalid/double frees. */
int universe_kfree(void *pointer);

#ifdef __cplusplus
}
#endif
