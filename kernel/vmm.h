#pragma once

#include <stdint.h>

#ifdef __cplusplus
extern "C" {
#endif

#define UNIVERSE_VMM_WRITE          (1ULL << 1)
#define UNIVERSE_VMM_USER           (1ULL << 2)
#define UNIVERSE_VMM_WRITE_THROUGH  (1ULL << 3)
#define UNIVERSE_VMM_CACHE_DISABLE  (1ULL << 4)
#define UNIVERSE_VMM_GLOBAL         (1ULL << 8)

/* Uses the active 4-level x86-64 page-table root and Limine's HHDM. */
int universe_vmm_init(void);

/* Maps or unmaps one 4 KiB page. Data frames are owned by the caller. */
int universe_vmm_map_page(uint64_t virtual_address,
                          uint64_t physical_address,
                          uint64_t flags);
int universe_vmm_unmap_page(uint64_t virtual_address,
                            uint64_t *physical_address_out);

/* Returns 1 when mapped and writes the translated physical address. */
int universe_vmm_translate(uint64_t virtual_address,
                           uint64_t *physical_address_out);

uint64_t universe_vmm_root_physical(void);

#ifdef __cplusplus
}
#endif
