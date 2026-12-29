#pragma once

#include <stddef.h>

#ifdef __cplusplus
extern "C" {
#endif

/* Initializes the single-core, early-boot page-backed heap. Call once. */
void universe_heap_init(void);

/*
 * Allocates 16-byte-aligned memory. Requests up to 2048 bytes use slab classes;
 * larger requests use contiguous page-backed allocations and are bounded by
 * available contiguous physical memory.
 */
void *universe_kmalloc(size_t size);

/* Returns 1 when a live heap allocation was freed; 0 for invalid/double frees. */
int universe_kfree(void *pointer);

#ifdef __cplusplus
}
#endif
