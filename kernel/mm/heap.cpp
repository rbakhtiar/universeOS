#include "heap.hpp"
#include "arch/x86_64/vmm.hpp"
#include "pmm.hpp"

namespace {
constexpr uint64_t HEAP_BASE = 0xFFFFA00000000000ULL;
constexpr size_t HEAP_PAGES = 4096; // 16 MiB virtual heap.
constexpr size_t PAGE_SIZE = 4096;
constexpr size_t BITMAP_BYTES = HEAP_PAGES / 8;
uint8_t allocation_bitmap[BITMAP_BYTES];
uint16_t allocation_lengths[HEAP_PAGES];
size_t allocation_sizes[HEAP_PAGES];
bool initialized = false;
size_t allocated_pages = 0;

bool bit_get(size_t index) {
    return (allocation_bitmap[index / 8] & (1u << (index % 8))) != 0;
}
void bit_set(size_t index) {
    allocation_bitmap[index / 8] |= static_cast<uint8_t>(1u << (index % 8));
}
void bit_clear(size_t index) {
    allocation_bitmap[index / 8] &= static_cast<uint8_t>(~(1u << (index % 8)));
}
void zero_page(uint64_t address) {
    volatile uint8_t* bytes = reinterpret_cast<volatile uint8_t*>(address);
    for (size_t i = 0; i < PAGE_SIZE; ++i)
        bytes[i] = 0;
}
}

namespace KernelHeap {
bool initialize() {
    initialized = false;
    if (!VirtualMemory::is_initialized() || !PhysicalMemory::is_initialized())
        return false;

    for (size_t i = 0; i < BITMAP_BYTES; ++i)
        allocation_bitmap[i] = 0;
    for (size_t i = 0; i < HEAP_PAGES; ++i) {
        allocation_lengths[i] = 0;
        allocation_sizes[i] = 0;
    }

    // Never claim a virtual address that the bootloader or kernel already uses.
    for (size_t i = 0; i < HEAP_PAGES; ++i) {
        uint64_t physical = 0;
        if (VirtualMemory::translate(HEAP_BASE + i * PAGE_SIZE, physical))
            return false;
    }

    allocated_pages = 0;
    initialized = true;
    return true;
}

bool is_initialized() { return initialized; }
size_t capacity() { return HEAP_PAGES * PAGE_SIZE; }
size_t free_bytes() { return (HEAP_PAGES - allocated_pages) * PAGE_SIZE; }

void* allocate(size_t bytes) {
    if (!initialized || bytes == 0 || bytes > capacity())
        return nullptr;
    if (bytes > SIZE_MAX - (PAGE_SIZE - 1))
        return nullptr;

    const size_t pages = (bytes + PAGE_SIZE - 1) / PAGE_SIZE;
    size_t run_start = 0;
    size_t run_length = 0;

    for (size_t i = 0; i < HEAP_PAGES; ++i) {
        if (!bit_get(i)) {
            if (run_length == 0)
                run_start = i;
            ++run_length;
            if (run_length == pages)
                break;
        } else {
            run_length = 0;
        }
    }
    if (run_length < pages)
        return nullptr;

    size_t mapped = 0;
    for (; mapped < pages; ++mapped) {
        const uint64_t frame = PhysicalMemory::allocate_page();
        if (frame == 0)
            break;
        const uint64_t address = HEAP_BASE + (run_start + mapped) * PAGE_SIZE;
        const uint64_t heap_flags =
            VirtualMemory::PAGE_WRITABLE |
            (VirtualMemory::supports_no_execute()
                ? VirtualMemory::PAGE_NO_EXECUTE : 0);
        if (!VirtualMemory::map_page(address, frame, heap_flags)) {
            PhysicalMemory::free_page(frame);
            break;
        }
        zero_page(address);
    }

    if (mapped != pages) {
        while (mapped > 0) {
            --mapped;
            const uint64_t address = HEAP_BASE + (run_start + mapped) * PAGE_SIZE;
            uint64_t frame = 0;
            if (VirtualMemory::unmap_page(address, &frame))
                PhysicalMemory::free_page(frame);
        }
        return nullptr;
    }

    for (size_t i = 0; i < pages; ++i)
        bit_set(run_start + i);
    allocation_lengths[run_start] = static_cast<uint16_t>(pages);
    allocation_sizes[run_start] = bytes;
    allocated_pages += pages;
    return reinterpret_cast<void*>(HEAP_BASE + run_start * PAGE_SIZE);
}

bool deallocate(void* address, size_t bytes) {
    if (!initialized || !address || bytes == 0)
        return false;
    const uint64_t value = reinterpret_cast<uint64_t>(address);
    if (value < HEAP_BASE || value >= HEAP_BASE + HEAP_PAGES * PAGE_SIZE)
        return false;
    if ((value - HEAP_BASE) % PAGE_SIZE != 0 ||
        bytes > SIZE_MAX - (PAGE_SIZE - 1))
        return false;

    const size_t start = static_cast<size_t>((value - HEAP_BASE) / PAGE_SIZE);
    const size_t pages = (bytes + PAGE_SIZE - 1) / PAGE_SIZE;
    if (pages == 0 || pages > HEAP_PAGES - start ||
        allocation_lengths[start] != pages ||
        allocation_sizes[start] != bytes)
        return false;

    for (size_t i = 0; i < pages; ++i)
        if (!bit_get(start + i))
            return false;

    // Preflight the entire allocation before changing page tables or PMM state.
    for (size_t i = 0; i < pages; ++i) {
        uint64_t physical = 0;
        if (!VirtualMemory::translate(value + i * PAGE_SIZE, physical) ||
            !PhysicalMemory::can_free_page(physical))
            return false;
    }

    // With all frames prevalidated and callers serialized, each unmap/free
    // pair is expected to succeed. Metadata is committed only after all pages.
    for (size_t i = 0; i < pages; ++i) {
        uint64_t physical = 0;
        if (!VirtualMemory::unmap_page(value + i * PAGE_SIZE, &physical))
            return false;
        if (!PhysicalMemory::free_page(physical))
            return false;
    }

    allocation_lengths[start] = 0;
    allocation_sizes[start] = 0;
    for (size_t i = 0; i < pages; ++i)
        bit_clear(start + i);
    allocated_pages -= pages;
    return true;
}

bool self_test() {
    if (!initialized)
        return false;
    const size_t before = free_bytes();
    auto* a = static_cast<uint8_t*>(allocate(1));
    if (!a)
        return false;
    auto* b = static_cast<uint8_t*>(allocate(PAGE_SIZE + 1));
    if (!b) {
        deallocate(a, 1);
        return false;
    }
    bool ok = a != b && a[0] == 0 && b[0] == 0;
    ok = !deallocate(a, 2) && ok; // Same page count, wrong original byte size.
    a[0] = 0x5A;
    ok = ok && a[0] == 0x5A;
    const bool freed_a = deallocate(a, 1);
    ok = freed_a && ok;
    ok = !deallocate(a, 1) && ok; // A second free must be rejected.
    ok = deallocate(b, PAGE_SIZE + 1) && ok;
    ok = free_bytes() == before && ok;

    // Exercise the allocator's full virtual capacity and exhaustion boundary.
    auto* full = static_cast<uint8_t*>(allocate(capacity()));
    if (!full)
        return false;
    ok = free_bytes() == 0 && ok;
    ok = allocate(1) == nullptr && ok;
    ok = full[0] == 0 && full[capacity() - 1] == 0 && ok;
    full[0] = 0xA5;
    full[capacity() - 1] = 0x5A;
    ok = full[0] == 0xA5 &&
         full[capacity() - 1] == 0x5A && ok;
    ok = deallocate(full, capacity()) && ok;
    ok = free_bytes() == before && ok;
    return ok;
}
}
