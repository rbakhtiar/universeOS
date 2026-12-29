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
#define UNIVERSE_VMM_NO_EXECUTE     (1ULL << 63)
/* Uses the active 4-level x86-64 page-table root and Limine's HHDM. */
int universe_vmm_init(void);
/* The caller retains ownership of the physical data frame. */
int universe_vmm_map_page(uint64_t virtual_address, uint64_t physical_address,
                          uint64_t flags);
/* Change permissions on an existing 4 KiB mapping without changing its frame. */
int universe_vmm_protect_page(uint64_t virtual_address, uint64_t flags);
int universe_vmm_unmap_page(uint64_t virtual_address,
                            uint64_t *physical_address_out);
int universe_vmm_translate(uint64_t virtual_address,
                           uint64_t *physical_address_out);
uint64_t universe_vmm_root_physical(void);
/* NX requires CPU support and EFER.NXE; query after VMM initialization. */
int universe_vmm_no_execute_enabled(void);

/* Private user half (PML4[0..255]) with the kernel half shared from boot. */
uint64_t universe_vmm_space_create(void);
int universe_vmm_space_activate(uint64_t space_root);
int universe_vmm_space_destroy(uint64_t space_root);
int universe_vmm_space_map_page(uint64_t space_root, uint64_t virtual_address,
                                uint64_t physical_address, uint64_t flags);
int universe_vmm_space_protect_page(uint64_t space_root,
                                    uint64_t virtual_address, uint64_t flags);
int universe_vmm_space_unmap_page(uint64_t space_root, uint64_t virtual_address,
                                  uint64_t *physical_address_out);
int universe_vmm_space_translate(uint64_t space_root, uint64_t virtual_address,
                                 uint64_t *physical_address_out);
#ifdef UNIVERSE_VMM_TEST
void universe_vmm_test_set_cr3(uint64_t physical);
void universe_vmm_test_set_nx_supported(int supported);
#endif
#ifdef __cplusplus
}
#endif
