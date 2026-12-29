#include <stdint.h>
#include <stddef.h>

#include "memory.h"
#include "vmm.h"

#define PAGE_SIZE 4096ULL
#define PAGE_MASK (~(PAGE_SIZE - 1ULL))
#define PTE_PRESENT       (1ULL << 0)
#define PTE_WRITABLE      (1ULL << 1)
#define PTE_USER          (1ULL << 2)
#define PTE_WRITE_THROUGH (1ULL << 3)
#define PTE_CACHE_DISABLE (1ULL << 4)
#define PTE_LARGE         (1ULL << 7)
#define PTE_GLOBAL        (1ULL << 8)
#define PTE_ADDRESS_MASK  0x000FFFFFFFFFF000ULL
#define PTE_1G_ADDRESS_MASK 0x000FFFFFC0000000ULL
#define PTE_2M_ADDRESS_MASK 0x000FFFFFFFE00000ULL
#define VMM_ALLOWED_FLAGS (PTE_WRITABLE | PTE_USER | PTE_WRITE_THROUGH | \
                           PTE_CACHE_DISABLE | PTE_GLOBAL)

static uint64_t root_physical = 0;
static int vmm_ready = 0;

static uint64_t read_cr3(void) {
    uint64_t value;
    __asm__ volatile("mov %%cr3, %0" : "=r"(value));
    return value;
}

static void invalidate_page(uint64_t virtual_address) {
    __asm__ volatile("invlpg (%0)" : : "r"((uintptr_t)virtual_address) : "memory");
}

static int canonical_address(uint64_t address) {
    const uint64_t upper = address >> 48;
    const uint64_t sign = (address >> 47) & 1ULL;

    return sign ? upper == 0xFFFFULL : upper == 0;
}

static uint64_t *table_from_entry(uint64_t entry) {
    const uint64_t physical = entry & PTE_ADDRESS_MASK;
    return (uint64_t *)universe_phys_to_virt(physical);
}

static uint64_t *table_from_physical(uint64_t physical) {
    if ((physical & (PAGE_SIZE - 1ULL)) != 0)
        return 0;

    return (uint64_t *)universe_phys_to_virt(physical);
}

static uint64_t *get_or_create_table(uint64_t *parent,
                                     uint16_t index,
                                     uint64_t parent_flags) {
    uint64_t entry = parent[index];

    if (!(entry & PTE_PRESENT)) {
        const uint64_t physical = universe_page_alloc_zero();
        if (physical == 0)
            return 0;

        entry = (physical & PTE_ADDRESS_MASK) |
                PTE_PRESENT | PTE_WRITABLE |
                (parent_flags & PTE_USER);
        parent[index] = entry;
    } else {
        /* This subsystem only creates/uses 4 KiB leaves, not huge-page tables. */
        if (entry & PTE_LARGE)
            return 0;

        /* Parent permissions must permit the leaf's requested permissions. */
        entry |= PTE_WRITABLE;
        if (parent_flags & PTE_USER)
            entry |= PTE_USER;

        parent[index] = entry;
    }

    return table_from_entry(entry);
}

int universe_vmm_init(void) {
    root_physical = read_cr3() & PTE_ADDRESS_MASK;

    if (root_physical == 0 || !table_from_physical(root_physical)) {
        root_physical = 0;
        vmm_ready = 0;
        return 0;
    }

    vmm_ready = 1;
    return 1;
}

uint64_t universe_vmm_root_physical(void) {
    return vmm_ready ? root_physical : 0;
}

int universe_vmm_map_page(uint64_t virtual_address,
                          uint64_t physical_address,
                          uint64_t flags) {
    if (!vmm_ready ||
        !canonical_address(virtual_address) ||
        (virtual_address & (PAGE_SIZE - 1ULL)) != 0 ||
        (physical_address & (PAGE_SIZE - 1ULL)) != 0 ||
        (physical_address & ~PTE_ADDRESS_MASK) != 0 ||
        (flags & ~VMM_ALLOWED_FLAGS) != 0)
        return 0;

    uint64_t *pml4 = table_from_physical(root_physical);
    if (!pml4)
        return 0;

    const uint16_t pml4_index = (virtual_address >> 39) & 0x1FF;
    const uint16_t pdpt_index = (virtual_address >> 30) & 0x1FF;
    const uint16_t pd_index = (virtual_address >> 21) & 0x1FF;
    const uint16_t pt_index = (virtual_address >> 12) & 0x1FF;

    uint64_t *pdpt = get_or_create_table(pml4, pml4_index, flags);
    if (!pdpt)
        return 0;

    uint64_t *pd = get_or_create_table(pdpt, pdpt_index, flags);
    if (!pd)
        return 0;

    uint64_t *pt = get_or_create_table(pd, pd_index, flags);
    if (!pt)
        return 0;

    if (pt[pt_index] & PTE_PRESENT)
        return 0;

    pt[pt_index] = (physical_address & PTE_ADDRESS_MASK) |
                   PTE_PRESENT | flags;

    invalidate_page(virtual_address);
    return 1;
}

int universe_vmm_unmap_page(uint64_t virtual_address,
                            uint64_t *physical_address_out) {
    if (!vmm_ready ||
        !canonical_address(virtual_address) ||
        (virtual_address & (PAGE_SIZE - 1ULL)) != 0)
        return 0;

    uint64_t *pml4 = table_from_physical(root_physical);
    if (!pml4)
        return 0;

    const uint16_t pml4_index = (virtual_address >> 39) & 0x1FF;
    const uint16_t pdpt_index = (virtual_address >> 30) & 0x1FF;
    const uint16_t pd_index = (virtual_address >> 21) & 0x1FF;
    const uint16_t pt_index = (virtual_address >> 12) & 0x1FF;

    uint64_t e4 = pml4[pml4_index];
    if (!(e4 & PTE_PRESENT) || (e4 & PTE_LARGE))
        return 0;

    uint64_t *pdpt = table_from_entry(e4);
    if (!pdpt)
        return 0;

    uint64_t e3 = pdpt[pdpt_index];
    if (!(e3 & PTE_PRESENT) || (e3 & PTE_LARGE))
        return 0;

    uint64_t *pd = table_from_entry(e3);
    if (!pd)
        return 0;

    uint64_t e2 = pd[pd_index];
    if (!(e2 & PTE_PRESENT) || (e2 & PTE_LARGE))
        return 0;

    uint64_t *pt = table_from_entry(e2);
    if (!pt)
        return 0;

    uint64_t e1 = pt[pt_index];
    if (!(e1 & PTE_PRESENT))
        return 0;

    if (physical_address_out)
        *physical_address_out = e1 & PTE_ADDRESS_MASK;

    pt[pt_index] = 0;
    invalidate_page(virtual_address);
    return 1;
}

int universe_vmm_translate(uint64_t virtual_address,
                           uint64_t *physical_address_out) {
    if (!vmm_ready || !physical_address_out ||
        !canonical_address(virtual_address))
        return 0;

    uint64_t *pml4 = table_from_physical(root_physical);
    if (!pml4)
        return 0;

    const uint16_t pml4_index = (virtual_address >> 39) & 0x1FF;
    const uint16_t pdpt_index = (virtual_address >> 30) & 0x1FF;
    const uint16_t pd_index = (virtual_address >> 21) & 0x1FF;
    const uint16_t pt_index = (virtual_address >> 12) & 0x1FF;

    uint64_t e4 = pml4[pml4_index];
    if (!(e4 & PTE_PRESENT) || (e4 & PTE_LARGE))
        return 0;

    uint64_t *pdpt = table_from_entry(e4);
    if (!pdpt)
        return 0;

    uint64_t e3 = pdpt[pdpt_index];
    if (!(e3 & PTE_PRESENT))
        return 0;

    if (e3 & PTE_LARGE) {
        *physical_address_out =
            (e3 & PTE_1G_ADDRESS_MASK) |
            (virtual_address & ((1ULL << 30) - 1ULL));
        return 1;
    }

    uint64_t *pd = table_from_entry(e3);
    if (!pd)
        return 0;

    uint64_t e2 = pd[pd_index];
    if (!(e2 & PTE_PRESENT))
        return 0;

    if (e2 & PTE_LARGE) {
        *physical_address_out =
            (e2 & PTE_2M_ADDRESS_MASK) |
            (virtual_address & ((1ULL << 21) - 1ULL));
        return 1;
    }

    uint64_t *pt = table_from_entry(e2);
    if (!pt)
        return 0;

    uint64_t e1 = pt[pt_index];
    if (!(e1 & PTE_PRESENT))
        return 0;

    *physical_address_out =
        (e1 & PTE_ADDRESS_MASK) |
        (virtual_address & (PAGE_SIZE - 1ULL));
    return 1;
}
