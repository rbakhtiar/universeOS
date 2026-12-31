#include "vmm.hpp"
#include <stddef.h>
#include <limine.h>
#include "pmm.hpp"
#include "cpu.hpp"

#define USED __attribute__((used))
#define SECTION(x) __attribute__((section(x)))

namespace {
USED SECTION(".limine_requests")
static volatile struct limine_hhdm_request hhdm_request = {
    .id = LIMINE_HHDM_REQUEST,
    .revision = 0
};

constexpr uint64_t ADDRESS_MASK = 0x000FFFFFFFFFF000ULL;
constexpr uint64_t ENTRY_PRESENT = 1ULL << 0;
constexpr uint64_t ENTRY_WRITABLE = 1ULL << 1;
constexpr uint64_t ENTRY_USER = 1ULL << 2;
constexpr uint64_t ENTRY_HUGE = 1ULL << 7;
constexpr uint64_t ENTRY_NO_EXECUTE = 1ULL << 63;
constexpr uint64_t TABLE_FLAGS = ENTRY_PRESENT | ENTRY_WRITABLE;
constexpr uint32_t EFER_MSR = 0xC0000080;
constexpr uint64_t EFER_NXE = 1ULL << 11;
uint64_t direct_map_offset = 0;
uint64_t* root_table = nullptr;
bool ready = false;
bool no_execute_available = false;

bool canonical(uint64_t address) {
    const uint64_t upper = address >> 48;
    return ((address & (1ULL << 47)) == 0) ? upper == 0 : upper == 0xFFFF;
}

void* physical_pointer(uint64_t physical) {
    if (physical > UINT64_MAX - direct_map_offset)
        return nullptr;
    const uint64_t virtual_address = physical + direct_map_offset;
    if (!canonical(virtual_address))
        return nullptr;
    return reinterpret_cast<void*>(virtual_address);
}

uint64_t* table_pointer(uint64_t entry) {
    return static_cast<uint64_t*>(physical_pointer(entry & ADDRESS_MASK));
}

uint64_t* ensure_child(uint64_t* parent, uint16_t index, bool user,
                        uint64_t* created_frame = nullptr) {
    if (created_frame)
        *created_frame = 0;

    uint64_t entry = parent[index];
    if (entry & ENTRY_PRESENT) {
        if (entry & ENTRY_HUGE)
            return nullptr;
        if (user) parent[index] = entry | ENTRY_USER;
        return table_pointer(entry);
    }

    const uint64_t frame = PhysicalMemory::allocate_page();
    if (frame == 0)
        return nullptr;
    auto* child = static_cast<uint64_t*>(physical_pointer(frame));
    if (!child) {
        PhysicalMemory::free_page(frame);
        return nullptr;
    }
    for (size_t i = 0; i < 512; ++i)
        child[i] = 0;

    parent[index] = (frame & ADDRESS_MASK) | TABLE_FLAGS |
                    (user ? ENTRY_USER : 0);
    asm volatile("mfence" : : : "memory");
    if (created_frame)
        *created_frame = frame;
    return child;
}

// Release a page-table page created by the current map_page transaction.
// Callers serialize page-table updates; existing tables are never rolled back.
void rollback_child(uint64_t* parent, uint16_t index, uint64_t frame) {
    if (frame == 0)
        return;
    const uint64_t entry = parent[index];
    if (!(entry & ENTRY_PRESENT) || (entry & ADDRESS_MASK) != frame)
        return;
    if (PhysicalMemory::free_page(frame)) {
        parent[index] = 0;
        asm volatile("mfence" : : : "memory");
    }
}

bool walk(uint64_t virtual_address, uint64_t*& pml4e,
          uint64_t*& pdpte, uint64_t*& pde, uint64_t*& pte) {
    if (!ready || !canonical(virtual_address))
        return false;
    const uint16_t i4 = (virtual_address >> 39) & 0x1FF;
    const uint16_t i3 = (virtual_address >> 30) & 0x1FF;
    const uint16_t i2 = (virtual_address >> 21) & 0x1FF;
    const uint16_t i1 = (virtual_address >> 12) & 0x1FF;

    pml4e = &root_table[i4];
    if (!(*pml4e & ENTRY_PRESENT) || (*pml4e & ENTRY_HUGE))
        return false;
    auto* pdpt = table_pointer(*pml4e);
    if (!pdpt) return false;
    pdpte = &pdpt[i3];
    if (!(*pdpte & ENTRY_PRESENT) || (*pdpte & ENTRY_HUGE))
        return false;
    auto* pd = table_pointer(*pdpte);
    if (!pd) return false;
    pde = &pd[i2];
    if (!(*pde & ENTRY_PRESENT) || (*pde & ENTRY_HUGE))
        return false;
    auto* pt = table_pointer(*pde);
    if (!pt) return false;
    pte = &pt[i1];
    return (*pte & ENTRY_PRESENT) != 0;
}
}

namespace VirtualMemory {
bool initialize() {
    ready = false;
    no_execute_available = false;
    if (!hhdm_request.response || !PhysicalMemory::is_initialized())
        return false;

    // This implementation indexes four-level paging structures. Refuse to
    // proceed if five-level paging is active rather than mis-walk CR3.
    uint64_t cr4 = 0;
    asm volatile("mov %%cr4, %0" : "=r"(cr4));
    if (cr4 & (1ULL << 12))
        return false;

    direct_map_offset = hhdm_request.response->offset;
    if (!canonical(direct_map_offset))
        return false;

    // Enable EFER.NXE only when CPUID confirms both NX and MSR support.
    // If the CPU lacks NX, the VMM remains usable but cannot create NX pages.
    const CPU::Information& cpu = CPU::information();
    if (cpu.has_nx && cpu.has_msr) {
        uint32_t low = 0;
        uint32_t high = 0;
        asm volatile("rdmsr" : "=a"(low), "=d"(high) : "c"(EFER_MSR));
        uint64_t efer = (static_cast<uint64_t>(high) << 32) | low;
        efer |= EFER_NXE;
        asm volatile("wrmsr" : : "a"(static_cast<uint32_t>(efer)),
                     "d"(static_cast<uint32_t>(efer >> 32)),
                     "c"(EFER_MSR) : "memory");

        asm volatile("rdmsr" : "=a"(low), "=d"(high) : "c"(EFER_MSR));
        const uint64_t verified_efer =
            (static_cast<uint64_t>(high) << 32) | low;
        no_execute_available = (verified_efer & EFER_NXE) != 0;
    }

    uint64_t cr3 = 0;
    asm volatile("mov %%cr3, %0" : "=r"(cr3));
    const uint64_t root_physical = cr3 & ADDRESS_MASK;
    if (root_physical == 0)
        return false;

    root_table = static_cast<uint64_t*>(physical_pointer(root_physical));
    if (!root_table)
        return false;

    ready = true;
    return true;
}

bool is_initialized() { return ready; }
bool supports_no_execute() { return ready && no_execute_available; }

bool map_page(uint64_t virtual_address, uint64_t physical_address, uint64_t flags) {
    constexpr uint64_t allowed_flags =
        PAGE_PRESENT | PAGE_WRITABLE | PAGE_USER | PAGE_WRITE_THROUGH |
        PAGE_CACHE_DISABLE | PAGE_GLOBAL | PAGE_NO_EXECUTE;
    if (!ready || !canonical(virtual_address) ||
        (virtual_address & (PAGE_SIZE - 1)) != 0 ||
        (physical_address & (PAGE_SIZE - 1)) != 0 ||
        (physical_address & ~ADDRESS_MASK) != 0 ||
        (flags & ~allowed_flags) != 0 ||
        ((flags & PAGE_NO_EXECUTE) != 0 && !no_execute_available))
        return false;

    const uint16_t i4 = (virtual_address >> 39) & 0x1FF;
    const uint16_t i3 = (virtual_address >> 30) & 0x1FF;
    const uint16_t i2 = (virtual_address >> 21) & 0x1FF;
    const uint16_t i1 = (virtual_address >> 12) & 0x1FF;

    const bool user = (flags & PAGE_USER) != 0;
    uint64_t created_pdp = 0;
    uint64_t created_pd = 0;
    uint64_t created_pt = 0;

    auto* pdpt = ensure_child(root_table, i4, user, &created_pdp);
    if (!pdpt)
        return false;

    auto* pd = ensure_child(pdpt, i3, user, &created_pd);
    if (!pd) {
        rollback_child(root_table, i4, created_pdp);
        return false;
    }

    auto* pt = ensure_child(pd, i2, user, &created_pt);
    if (!pt) {
        rollback_child(pdpt, i3, created_pd);
        rollback_child(root_table, i4, created_pdp);
        return false;
    }

    if (pt[i1] & ENTRY_PRESENT) {
        rollback_child(pd, i2, created_pt);
        rollback_child(pdpt, i3, created_pd);
        rollback_child(root_table, i4, created_pdp);
        return false;
    }

    uint64_t entry_flags = ENTRY_PRESENT;
    if (flags & PAGE_WRITABLE) entry_flags |= ENTRY_WRITABLE;
    if (flags & PAGE_USER) entry_flags |= ENTRY_USER;
    if (flags & PAGE_WRITE_THROUGH) entry_flags |= (1ULL << 3);
    if (flags & PAGE_CACHE_DISABLE) entry_flags |= (1ULL << 4);
    if (flags & PAGE_GLOBAL) entry_flags |= (1ULL << 8);
    if (flags & PAGE_NO_EXECUTE) entry_flags |= ENTRY_NO_EXECUTE;

    pt[i1] = (physical_address & ADDRESS_MASK) | entry_flags;
    asm volatile("invlpg (%0)" : : "r"(virtual_address) : "memory");
    return true;
}

bool unmap_page(uint64_t virtual_address, uint64_t* physical_address_out) {
    if ((virtual_address & (PAGE_SIZE - 1)) != 0)
        return false;
    uint64_t *pml4e, *pdpte, *pde, *pte;
    if (!walk(virtual_address, pml4e, pdpte, pde, pte))
        return false;
    (void)pml4e; (void)pdpte; (void)pde;
    if (physical_address_out)
        *physical_address_out = *pte & ADDRESS_MASK;
    *pte = 0;
    asm volatile("invlpg (%0)" : : "r"(virtual_address) : "memory");
    return true;
}

bool translate(uint64_t virtual_address, uint64_t& physical_address_out) {
    if (!ready || !canonical(virtual_address))
        return false;
    const uint16_t i4 = (virtual_address >> 39) & 0x1FF;
    const uint16_t i3 = (virtual_address >> 30) & 0x1FF;
    const uint16_t i2 = (virtual_address >> 21) & 0x1FF;
    const uint16_t i1 = (virtual_address >> 12) & 0x1FF;

    const uint64_t e4 = root_table[i4];
    if (!(e4 & ENTRY_PRESENT) || (e4 & ENTRY_HUGE))
        return false;
    auto* pdpt = table_pointer(e4);
    if (!pdpt) return false;
    const uint64_t e3 = pdpt[i3];
    if (!(e3 & ENTRY_PRESENT)) return false;
    if (e3 & ENTRY_HUGE) {
        physical_address_out = (e3 & 0x000FFFFFC0000000ULL) |
                               (virtual_address & 0x3FFFFFFFULL);
        return true;
    }
    auto* pd = table_pointer(e3);
    if (!pd) return false;
    const uint64_t e2 = pd[i2];
    if (!(e2 & ENTRY_PRESENT)) return false;
    if (e2 & ENTRY_HUGE) {
        physical_address_out = (e2 & 0x000FFFFFFFE00000ULL) |
                               (virtual_address & 0x1FFFFFULL);
        return true;
    }
    auto* pt = table_pointer(e2);
    if (!pt) return false;
    const uint64_t e1 = pt[i1];
    if (!(e1 & ENTRY_PRESENT)) return false;
    physical_address_out = (e1 & ADDRESS_MASK) |
                           (virtual_address & (PAGE_SIZE - 1));
    return true;
}
bool query_page(uint64_t virtual_address,
                uint64_t& physical_address_out,
                uint64_t& flags_out) {
    uint64_t *pml4e, *pdpte, *pde, *pte;
    if (!walk(virtual_address, pml4e, pdpte, pde, pte))
        return false;
    (void)pml4e; (void)pdpte; (void)pde;

    const uint64_t entry = *pte;
    physical_address_out = (entry & ADDRESS_MASK) |
                           (virtual_address & (PAGE_SIZE - 1));
    flags_out = PAGE_PRESENT;
    if (entry & ENTRY_WRITABLE) flags_out |= PAGE_WRITABLE;
    if (entry & ENTRY_USER) flags_out |= PAGE_USER;
    if (entry & (1ULL << 3)) flags_out |= PAGE_WRITE_THROUGH;
    if (entry & (1ULL << 4)) flags_out |= PAGE_CACHE_DISABLE;
    if (entry & (1ULL << 8)) flags_out |= PAGE_GLOBAL;
    if (entry & ENTRY_NO_EXECUTE) flags_out |= PAGE_NO_EXECUTE;
    return true;
}

bool self_test() {
    if (!ready)
        return false;
    constexpr uint64_t test_virtual = 0x0000400000000000ULL;
    uint64_t existing = 0;
    if (translate(test_virtual, existing))
        return false;

    const uint64_t frame = PhysicalMemory::allocate_page();
    if (frame == 0)
        return false;

    const uint64_t requested_flags =
        PAGE_WRITABLE | (no_execute_available ? PAGE_NO_EXECUTE : 0);
    bool ok = !map_page(test_virtual + 1, frame, requested_flags);
    ok = !map_page(test_virtual, frame + 1, requested_flags) && ok;
    ok = !map_page(0x0000800000000000ULL, frame, requested_flags) && ok;
    ok = !map_page(test_virtual, frame, requested_flags | (1ULL << 10)) && ok;
    ok = !map_page(test_virtual, 0x0010000000000000ULL,
                    requested_flags) && ok;
    ok = !unmap_page(test_virtual + 1) && ok;
    if (!no_execute_available)
        ok = !map_page(test_virtual, frame, requested_flags | PAGE_NO_EXECUTE) && ok;

    const bool mapped = map_page(test_virtual, frame, requested_flags);
    ok = mapped && ok;
    if (mapped) {
        // Duplicate mappings must be rejected without replacing the live PTE.
        ok = !map_page(test_virtual, frame, requested_flags) && ok;

        uint64_t translated = 0;
        ok = translate(test_virtual + 0x123, translated) && ok;
        ok = (translated == frame + 0x123) && ok;

        uint64_t queried = 0;
        uint64_t actual_flags = 0;
        ok = query_page(test_virtual + 0x123, queried, actual_flags) && ok;
        ok = (queried == frame + 0x123) && ok;
        ok = ((actual_flags & PAGE_WRITABLE) != 0) && ok;
        ok = (((actual_flags & PAGE_NO_EXECUTE) != 0) ==
              no_execute_available) && ok;

        // A user, read-only leaf must propagate USER through every table level
        // without making the leaf writable.
        const uint64_t user_flags =
            PAGE_USER | (no_execute_available ? PAGE_NO_EXECUTE : 0);
        const bool user_mapped =
            map_page(test_virtual + PAGE_SIZE, frame, user_flags);
        ok = user_mapped && ok;
        if (user_mapped) {
            uint64_t user_physical = 0;
            uint64_t user_page_flags = 0;
            ok = query_page(test_virtual + PAGE_SIZE, user_physical,
                            user_page_flags) && ok;
            ok = (user_physical == frame) && ok;
            ok = ((user_page_flags & PAGE_USER) != 0) && ok;
            ok = ((user_page_flags & PAGE_WRITABLE) == 0) && ok;
            uint64_t user_unmapped = 0;
            ok = unmap_page(test_virtual + PAGE_SIZE, &user_unmapped) && ok;
            ok = (user_unmapped == frame) && ok;
        }

        uint64_t unmapped = 0;
        ok = unmap_page(test_virtual, &unmapped) && ok;
        ok = (unmapped == frame) && ok;
        ok = !translate(test_virtual, translated) && ok;
    }

    ok = PhysicalMemory::free_page(frame) && ok;
    return ok;
}

}
