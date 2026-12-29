#include <stdint.h>
#include <stddef.h>
#include "memory.h"
#include "vmm.h"
#define PAGE_SIZE 4096ULL
#define PTE_PRESENT (1ULL << 0)
#define PTE_WRITABLE (1ULL << 1)
#define PTE_USER (1ULL << 2)
#define PTE_WRITE_THROUGH (1ULL << 3)
#define PTE_CACHE_DISABLE (1ULL << 4)
#define PTE_LARGE (1ULL << 7)
#define PTE_GLOBAL (1ULL << 8)
#define PTE_NO_EXECUTE (1ULL << 63)
#define PTE_ADDRESS_MASK 0x000FFFFFFFFFF000ULL
#define PTE_1G_ADDRESS_MASK 0x000FFFFFC0000000ULL
#define PTE_2M_ADDRESS_MASK 0x000FFFFFFFE00000ULL
#define VMM_ALLOWED_FLAGS (PTE_WRITABLE | PTE_USER | PTE_WRITE_THROUGH | \
                           PTE_CACHE_DISABLE | PTE_GLOBAL | PTE_NO_EXECUTE)
static uint64_t root_physical = 0;
static int vmm_ready = 0;
static int nx_enabled = 0;
#ifdef UNIVERSE_VMM_TEST
static uint64_t test_cr3 = 0;
static int test_nx_supported = 1;
void universe_vmm_test_set_cr3(uint64_t physical) { test_cr3 = physical; }
void universe_vmm_test_set_nx_supported(int supported) {
    test_nx_supported = supported != 0;
}
static int enable_no_execute(void) { return test_nx_supported; }
static uint64_t read_cr3(void) { return test_cr3; }
static void write_cr3(uint64_t physical) { test_cr3 = physical; }
static void invalidate_page(uint64_t virtual_address) { (void)virtual_address; }
#else
static uint64_t read_cr3(void) {
    uint64_t value;
    __asm__ volatile("mov %%cr3, %0" : "=r"(value));
    return value;
}
static void invalidate_page(uint64_t virtual_address) {
    __asm__ volatile("invlpg (%0)" : : "r"((uintptr_t)virtual_address) : "memory");
}
static void write_cr3(uint64_t physical) {
    __asm__ volatile("mov %0, %%cr3" : : "r"(physical) : "memory");
}

static int enable_no_execute(void) {
    uint32_t eax = 0x80000000U, ebx = 0, ecx = 0, edx = 0;
    __asm__ volatile("cpuid"
                     : "+a"(eax), "=b"(ebx), "+c"(ecx), "=d"(edx));
    if (eax < 0x80000001U)
        return 0;

    eax = 0x80000001U;
    ecx = 0;
    __asm__ volatile("cpuid"
                     : "+a"(eax), "=b"(ebx), "+c"(ecx), "=d"(edx));
    if (!(edx & (1U << 20)))
        return 0;

    uint32_t low = 0, high = 0;
    __asm__ volatile("rdmsr"
                     : "=a"(low), "=d"(high)
                     : "c"(0xC0000080U));
    uint64_t efer = ((uint64_t)high << 32) | low;
    efer |= (1ULL << 11);
    __asm__ volatile("wrmsr"
                     :
                     : "c"(0xC0000080U), "a"((uint32_t)efer),
                       "d"((uint32_t)(efer >> 32))
                     : "memory");
    __asm__ volatile("rdmsr"
                     : "=a"(low), "=d"(high)
                     : "c"(0xC0000080U));
    return (low & (1U << 11)) != 0;
}
#endif

static int canonical_address(uint64_t address) {
    const uint64_t upper = address >> 48;
    const uint64_t sign = (address >> 47) & 1ULL;
    return sign ? upper == 0xFFFFULL : upper == 0;
}
static uint64_t *table_from_entry(uint64_t entry) {
    return (uint64_t *)universe_phys_to_virt(entry & PTE_ADDRESS_MASK);
}
static uint64_t *table_from_physical(uint64_t physical) {
    if ((physical & (PAGE_SIZE - 1ULL)) != 0) return 0;
    return (uint64_t *)universe_phys_to_virt(physical);
}
#define VMM_MAX_ADDRESS_SPACES 64U
static uint64_t address_spaces[VMM_MAX_ADDRESS_SPACES];
static uint32_t address_space_count = 0;

static int address_space_registered(uint64_t physical) {
    for (uint32_t i = 0; i < address_space_count; ++i)
        if (address_spaces[i] == physical)
            return 1;
    return 0;
}

static int address_space_valid(uint64_t physical) {
    if (!vmm_ready || physical == 0 ||
        (physical & (PAGE_SIZE - 1ULL)) != 0 ||
        (physical & ~PTE_ADDRESS_MASK) != 0)
        return 0;
    return physical == root_physical || address_space_registered(physical);
}

static int user_virtual_address(uint64_t address) {
    return canonical_address(address) && address >= PAGE_SIZE &&
           address < (1ULL << 47);
}

static int shares_kernel_half(uint64_t physical) {
    uint64_t *kernel = table_from_physical(root_physical);
    uint64_t *candidate = table_from_physical(physical);
    if (!kernel || !candidate)
        return 0;
    for (uint32_t i = 256; i < 512; ++i)
        if (candidate[i] != kernel[i])
            return 0;
    return 1;
}
static uint64_t *get_or_create_table(uint64_t *parent, uint16_t index,
                                     uint64_t parent_flags,
                                     uint64_t *created_physical) {
    uint64_t entry = parent[index];
    if (created_physical) *created_physical = 0;
    if (!(entry & PTE_PRESENT)) {
        const uint64_t physical = universe_page_alloc_zero();
        if (physical == 0) return 0;
        entry = (physical & PTE_ADDRESS_MASK) | PTE_PRESENT | PTE_WRITABLE |
                (parent_flags & PTE_USER);
        parent[index] = entry;
        if (created_physical) *created_physical = physical;
    } else {
        if (entry & PTE_LARGE) return 0;
        entry |= PTE_WRITABLE;
        if (parent_flags & PTE_USER) entry |= PTE_USER;
        parent[index] = entry;
    }
    return table_from_entry(entry);
}
typedef struct VmmCreatedTable {
    uint64_t *parent_entry;
    uint64_t physical_address;
} VmmCreatedTable;
static void rollback_created_tables(VmmCreatedTable *created, uint32_t count) {
    while (count != 0) {
        VmmCreatedTable *table = &created[--count];
        *table->parent_entry = 0;
        (void)universe_page_free(table->physical_address);
    }
}

/* A table is reclaimable only when every entry is completely zero. */
static int table_is_empty(const uint64_t *table) {
    if (!table) return 0;
    for (uint32_t i = 0; i < 512; ++i) {
        if (table[i] != 0) return 0;
    }
    return 1;
}
int universe_vmm_init(void) {
    root_physical = read_cr3() & PTE_ADDRESS_MASK;
    if (root_physical == 0 || !table_from_physical(root_physical)) {
        root_physical = 0;
        vmm_ready = 0;
        return 0;
    }
    nx_enabled = enable_no_execute();
    address_space_count = 0;
    for (uint32_t i = 0; i < VMM_MAX_ADDRESS_SPACES; ++i)
        address_spaces[i] = 0;
    vmm_ready = 1;
    return 1;
}
uint64_t universe_vmm_root_physical(void) {
    return vmm_ready ? root_physical : 0;
}

int universe_vmm_no_execute_enabled(void) {
    return vmm_ready && nx_enabled;
}
static int map_page_in_root(uint64_t root, uint64_t virtual_address,
                            uint64_t physical_address, uint64_t flags) {
    if (!vmm_ready || !canonical_address(virtual_address) ||
        (virtual_address & (PAGE_SIZE - 1ULL)) != 0 ||
        (physical_address & (PAGE_SIZE - 1ULL)) != 0 ||
        (physical_address & ~PTE_ADDRESS_MASK) != 0 ||
        (flags & ~VMM_ALLOWED_FLAGS) != 0 ||
        ((flags & PTE_NO_EXECUTE) && !nx_enabled) ||
        ((flags & (PTE_USER | PTE_WRITABLE)) ==
            (PTE_USER | PTE_WRITABLE) && !(flags & PTE_NO_EXECUTE)))
        return 0;
    uint64_t *pml4 = table_from_physical(root);
    if (!pml4) return 0;
    const uint16_t pml4_index = (virtual_address >> 39) & 0x1FF;
    const uint16_t pdpt_index = (virtual_address >> 30) & 0x1FF;
    const uint16_t pd_index = (virtual_address >> 21) & 0x1FF;
    const uint16_t pt_index = (virtual_address >> 12) & 0x1FF;
    VmmCreatedTable created[3];
    uint32_t created_count = 0;
    uint64_t new_physical = 0;
    uint64_t *pdpt = get_or_create_table(pml4, pml4_index, flags, &new_physical);
    if (new_physical) {
        created[created_count].parent_entry = &pml4[pml4_index];
        created[created_count++].physical_address = new_physical;
    }
    if (!pdpt) goto allocation_failed;
    uint64_t *pd = get_or_create_table(pdpt, pdpt_index, flags, &new_physical);
    if (new_physical) {
        created[created_count].parent_entry = &pdpt[pdpt_index];
        created[created_count++].physical_address = new_physical;
    }
    if (!pd) goto allocation_failed;
    uint64_t *pt = get_or_create_table(pd, pd_index, flags, &new_physical);
    if (new_physical) {
        created[created_count].parent_entry = &pd[pd_index];
        created[created_count++].physical_address = new_physical;
    }
    if (!pt) goto allocation_failed;
    if (pt[pt_index] & PTE_PRESENT) return 0;
    pt[pt_index] = (physical_address & PTE_ADDRESS_MASK) | PTE_PRESENT | flags;
    if ((read_cr3() & PTE_ADDRESS_MASK) == root)
        invalidate_page(virtual_address);
    return 1;
allocation_failed:
    rollback_created_tables(created, created_count);
    return 0;
}

int universe_vmm_map_page(uint64_t virtual_address, uint64_t physical_address,
                          uint64_t flags) {
    if (!vmm_ready) return 0;
    return map_page_in_root(read_cr3() & PTE_ADDRESS_MASK,
                            virtual_address, physical_address, flags);
}

int universe_vmm_space_map_page(uint64_t space_root, uint64_t virtual_address,
                                uint64_t physical_address, uint64_t flags) {
    if (!address_space_registered(space_root) ||
        !user_virtual_address(virtual_address) ||
        !(flags & PTE_USER) || (flags & PTE_GLOBAL) ||
        ((flags & PTE_WRITABLE) && !(flags & PTE_NO_EXECUTE)))
        return 0;
    return map_page_in_root(space_root, virtual_address, physical_address, flags);
}

static int protect_page_in_root(uint64_t root, uint64_t virtual_address,
                                uint64_t flags) {
    if (!vmm_ready || !canonical_address(virtual_address) ||
        (virtual_address & (PAGE_SIZE - 1ULL)) != 0 ||
        (flags & ~VMM_ALLOWED_FLAGS) != 0 ||
        ((flags & PTE_NO_EXECUTE) && !nx_enabled) ||
        ((flags & (PTE_USER | PTE_WRITABLE)) ==
            (PTE_USER | PTE_WRITABLE) && !(flags & PTE_NO_EXECUTE)))
        return 0;
    uint64_t *pml4 = table_from_physical(root);
    if (!pml4) return 0;
    const uint16_t i4 = (virtual_address >> 39) & 0x1FF;
    const uint16_t i3 = (virtual_address >> 30) & 0x1FF;
    const uint16_t i2 = (virtual_address >> 21) & 0x1FF;
    const uint16_t i1 = (virtual_address >> 12) & 0x1FF;
    uint64_t e4 = pml4[i4];
    if (!(e4 & PTE_PRESENT) || (e4 & PTE_LARGE)) return 0;
    uint64_t *pdpt = table_from_entry(e4);
    if (!pdpt) return 0;
    uint64_t e3 = pdpt[i3];
    if (!(e3 & PTE_PRESENT) || (e3 & PTE_LARGE)) return 0;
    uint64_t *pd = table_from_entry(e3);
    if (!pd) return 0;
    uint64_t e2 = pd[i2];
    if (!(e2 & PTE_PRESENT) || (e2 & PTE_LARGE)) return 0;
    uint64_t *pt = table_from_entry(e2);
    if (!pt) return 0;

    const uint64_t old_entry = pt[i1];
    if (!(old_entry & PTE_PRESENT)) return 0;

    /*
     * User access requires the U/S bit at every page-table level. Promote
     * ancestors only after confirming the target leaf exists; a failed
     * protection request must not change surrounding page-table permissions.
     * Leaf permissions still isolate supervisor-only mappings in the tree.
     */
    if (flags & PTE_USER) {
        pml4[i4] = e4 | PTE_USER;
        pdpt[i3] = e3 | PTE_USER;
        pd[i2] = e2 | PTE_USER;
    }
    pt[i1] = (old_entry & PTE_ADDRESS_MASK) | PTE_PRESENT | flags;
    if ((read_cr3() & PTE_ADDRESS_MASK) == root)
        invalidate_page(virtual_address);
    return 1;
}
int universe_vmm_protect_page(uint64_t virtual_address, uint64_t flags) {
    if (!vmm_ready) return 0;
    return protect_page_in_root(read_cr3() & PTE_ADDRESS_MASK,
                                virtual_address, flags);
}

int universe_vmm_space_protect_page(uint64_t space_root,
                                    uint64_t virtual_address, uint64_t flags) {
    if (!address_space_registered(space_root) ||
        !user_virtual_address(virtual_address) || (flags & PTE_GLOBAL) ||
        ((flags & PTE_WRITABLE) && !(flags & PTE_NO_EXECUTE)))
        return 0;
    return protect_page_in_root(space_root, virtual_address, flags);
}

static int unmap_page_in_root(uint64_t root, uint64_t virtual_address,
                              uint64_t *physical_address_out) {
    if (!vmm_ready || !canonical_address(virtual_address) ||
        (virtual_address & (PAGE_SIZE - 1ULL)) != 0) return 0;
    uint64_t *pml4 = table_from_physical(root);
    if (!pml4) return 0;
    const uint16_t i4 = (virtual_address >> 39) & 0x1FF;
    const uint16_t i3 = (virtual_address >> 30) & 0x1FF;
    const uint16_t i2 = (virtual_address >> 21) & 0x1FF;
    const uint16_t i1 = (virtual_address >> 12) & 0x1FF;
    uint64_t e4 = pml4[i4];
    if (!(e4 & PTE_PRESENT) || (e4 & PTE_LARGE)) return 0;
    uint64_t *pdpt = table_from_entry(e4);
    if (!pdpt) return 0;
    uint64_t e3 = pdpt[i3];
    if (!(e3 & PTE_PRESENT) || (e3 & PTE_LARGE)) return 0;
    uint64_t *pd = table_from_entry(e3);
    if (!pd) return 0;
    uint64_t e2 = pd[i2];
    if (!(e2 & PTE_PRESENT) || (e2 & PTE_LARGE)) return 0;
    uint64_t *pt = table_from_entry(e2);
    if (!pt) return 0;
    uint64_t e1 = pt[i1];
    if (!(e1 & PTE_PRESENT)) return 0;
    if (physical_address_out) *physical_address_out = e1 & PTE_ADDRESS_MASK;
    pt[i1] = 0;
    if ((read_cr3() & PTE_ADDRESS_MASK) == root)
        invalidate_page(virtual_address);

    /*
     * Reclaim page-table pages bottom-up when the subtree is entirely empty.
     * The data frame is deliberately not freed: ownership remains with caller.
     * Frames not owned by the physical allocator are simply detached; the
     * allocator rejects attempts to free them.
     */
    if (table_is_empty(pt)) {
        const uint64_t pt_physical = e2 & PTE_ADDRESS_MASK;
        pd[i2] = 0;
        (void)universe_page_free(pt_physical);

        if (table_is_empty(pd)) {
            const uint64_t pd_physical = e3 & PTE_ADDRESS_MASK;
            pdpt[i3] = 0;
            (void)universe_page_free(pd_physical);

            if (table_is_empty(pdpt)) {
                const uint64_t pdpt_physical = e4 & PTE_ADDRESS_MASK;
                pml4[i4] = 0;
                (void)universe_page_free(pdpt_physical);
            }
        }
    }
    return 1;
}

int universe_vmm_unmap_page(uint64_t virtual_address,
                            uint64_t *physical_address_out) {
    if (!vmm_ready) return 0;
    return unmap_page_in_root(read_cr3() & PTE_ADDRESS_MASK,
                              virtual_address, physical_address_out);
}

int universe_vmm_space_unmap_page(uint64_t space_root, uint64_t virtual_address,
                                  uint64_t *physical_address_out) {
    if (!address_space_registered(space_root) ||
        !user_virtual_address(virtual_address))
        return 0;
    return unmap_page_in_root(space_root, virtual_address, physical_address_out);
}

static int translate_in_root(uint64_t root, uint64_t virtual_address,
                             uint64_t *physical_address_out) {
    if (!vmm_ready || !physical_address_out ||
        !canonical_address(virtual_address)) return 0;
    uint64_t *pml4 = table_from_physical(root);
    if (!pml4) return 0;
    const uint16_t i4 = (virtual_address >> 39) & 0x1FF;
    const uint16_t i3 = (virtual_address >> 30) & 0x1FF;
    const uint16_t i2 = (virtual_address >> 21) & 0x1FF;
    const uint16_t i1 = (virtual_address >> 12) & 0x1FF;
    uint64_t e4 = pml4[i4];
    if (!(e4 & PTE_PRESENT) || (e4 & PTE_LARGE)) return 0;
    uint64_t *pdpt = table_from_entry(e4);
    if (!pdpt) return 0;
    uint64_t e3 = pdpt[i3];
    if (!(e3 & PTE_PRESENT)) return 0;
    if (e3 & PTE_LARGE) {
        *physical_address_out = (e3 & PTE_1G_ADDRESS_MASK) |
                                (virtual_address & ((1ULL << 30) - 1ULL));
        return 1;
    }
    uint64_t *pd = table_from_entry(e3);
    if (!pd) return 0;
    uint64_t e2 = pd[i2];
    if (!(e2 & PTE_PRESENT)) return 0;
    if (e2 & PTE_LARGE) {
        *physical_address_out = (e2 & PTE_2M_ADDRESS_MASK) |
                                (virtual_address & ((1ULL << 21) - 1ULL));
        return 1;
    }
    uint64_t *pt = table_from_entry(e2);
    if (!pt) return 0;
    uint64_t e1 = pt[i1];
    if (!(e1 & PTE_PRESENT)) return 0;
    *physical_address_out = (e1 & PTE_ADDRESS_MASK) |
                            (virtual_address & (PAGE_SIZE - 1ULL));
    return 1;
}


int universe_vmm_translate(uint64_t virtual_address,
                           uint64_t *physical_address_out) {
    if (!vmm_ready) return 0;
    return translate_in_root(read_cr3() & PTE_ADDRESS_MASK,
                             virtual_address, physical_address_out);
}

int universe_vmm_space_translate(uint64_t space_root, uint64_t virtual_address,
                                 uint64_t *physical_address_out) {
    if (!address_space_valid(space_root) ||
        !user_virtual_address(virtual_address))
        return 0;
    return translate_in_root(space_root, virtual_address, physical_address_out);
}

uint64_t universe_vmm_space_create(void) {
    if (!vmm_ready || address_space_count >= VMM_MAX_ADDRESS_SPACES)
        return 0;
    uint64_t *kernel = table_from_physical(root_physical);
    if (!kernel)
        return 0;
    const uint64_t physical = universe_page_alloc_zero();
    if (!physical)
        return 0;
    uint64_t *space = table_from_physical(physical);
    if (!space) {
        (void)universe_page_free(physical);
        return 0;
    }
    for (uint32_t i = 256; i < 512; ++i)
        space[i] = kernel[i];
    address_spaces[address_space_count++] = physical;
    return physical;
}

int universe_vmm_space_activate(uint64_t space_root) {
    if (!address_space_valid(space_root) || !shares_kernel_half(space_root))
        return 0;
    if ((read_cr3() & PTE_ADDRESS_MASK) != space_root)
        write_cr3(space_root);
    return 1;
}

static int validate_user_tables(uint64_t *root) {
    if (!root) return 0;
    for (uint32_t i = 0; i < 256; ++i) {
        const uint64_t e4 = root[i];
        if (!(e4 & PTE_PRESENT)) continue;
        if (e4 & PTE_LARGE) return 0;
        uint64_t *pdpt = table_from_entry(e4);
        if (!pdpt) return 0;
        for (uint32_t j = 0; j < 512; ++j) {
            const uint64_t e3 = pdpt[j];
            if (!(e3 & PTE_PRESENT)) continue;
            if (e3 & PTE_LARGE) return 0;
            uint64_t *pd = table_from_entry(e3);
            if (!pd) return 0;
            for (uint32_t k = 0; k < 512; ++k) {
                const uint64_t e2 = pd[k];
                if (!(e2 & PTE_PRESENT)) continue;
                if (e2 & PTE_LARGE) return 0;
                if (!table_from_entry(e2)) return 0;
            }
        }
    }
    return 1;
}

/* Leaf data frames remain caller-owned; only page-table frames are reclaimed. */
int universe_vmm_space_destroy(uint64_t space_root) {
    if (!address_space_registered(space_root) ||
        (read_cr3() & PTE_ADDRESS_MASK) == space_root ||
        !shares_kernel_half(space_root))
        return 0;
    uint64_t *root = table_from_physical(space_root);
    if (!validate_user_tables(root))
        return 0;

    for (uint32_t i = 0; i < 256; ++i) {
        const uint64_t e4 = root[i];
        if (!(e4 & PTE_PRESENT)) continue;
        uint64_t *pdpt = table_from_entry(e4);
        for (uint32_t j = 0; j < 512; ++j) {
            const uint64_t e3 = pdpt[j];
            if (!(e3 & PTE_PRESENT)) continue;
            uint64_t *pd = table_from_entry(e3);
            for (uint32_t k = 0; k < 512; ++k) {
                const uint64_t e2 = pd[k];
                if (!(e2 & PTE_PRESENT)) continue;
                (void)universe_page_free(e2 & PTE_ADDRESS_MASK);
                pd[k] = 0;
            }
            (void)universe_page_free(e3 & PTE_ADDRESS_MASK);
            pdpt[j] = 0;
        }
        (void)universe_page_free(e4 & PTE_ADDRESS_MASK);
        root[i] = 0;
    }

    if (!universe_page_free(space_root))
        return 0;
    for (uint32_t i = 0; i < address_space_count; ++i) {
        if (address_spaces[i] != space_root) continue;
        address_spaces[i] = address_spaces[address_space_count - 1U];
        address_spaces[address_space_count - 1U] = 0;
        --address_space_count;
        return 1;
    }
    return 0;
}
