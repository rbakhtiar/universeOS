#include "pmm.hpp"

#include <cstdio>
#include <cstdint>
#include <limits>

namespace {
unsigned failures = 0;

void check(bool condition, const char* message) {
    if (!condition) {
        std::printf("[FAIL] %s\n", message);
        ++failures;
    } else {
        std::printf("[PASS] %s\n", message);
    }
}

bool initialize_map(limine_memmap_entry** entries, uint64_t count) {
    limine_memmap_response response{};
    response.entry_count = count;
    response.entries = entries;
    return PhysicalMemory::initialize(&response);
}

void test_overlap_and_low_memory_reservation() {
    limine_memmap_entry first{};
    first.base = 0;
    first.length = 8ULL * 1024 * 1024;
    first.type = LIMINE_MEMMAP_USABLE;

    limine_memmap_entry overlap{};
    overlap.base = 2ULL * 1024 * 1024;
    overlap.length = 2ULL * 1024 * 1024;
    overlap.type = LIMINE_MEMMAP_USABLE;

    limine_memmap_entry* entries[] = {&first, &overlap};
    check(initialize_map(entries, 2), "PMM accepts a valid usable map");
    check(PhysicalMemory::usable_page_count() == 1792,
          "overlapping entries are counted once and the first MiB stays reserved");

    const uint64_t a = PhysicalMemory::allocate_page();
    const uint64_t b = PhysicalMemory::allocate_page();
    const uint64_t c = PhysicalMemory::allocate_page();
    check(a == 0x100000 && b == 0x101000 && c == 0x102000,
          "allocator returns aligned usable frames in ascending order");
    check(a != b && b != c && a != c,
          "sequential allocations are unique");
}

void test_unaligned_region_rounds_inward() {
    limine_memmap_entry entry{};
    entry.base = 0x100001;
    entry.length = 0x3FFF;
    entry.type = LIMINE_MEMMAP_USABLE;
    limine_memmap_entry* entries[] = {&entry};

    check(initialize_map(entries, 1), "PMM accepts a non-page-aligned region");
    check(PhysicalMemory::usable_page_count() == 3,
          "only complete pages inside an unaligned region are managed");
    check(PhysicalMemory::allocate_page() == 0x101000,
          "first allocation does not extend below the usable region");
}

void test_exhaustion_and_free_safety() {
    limine_memmap_entry entry{};
    entry.base = 0x100000;
    entry.length = 4 * PhysicalMemory::PAGE_SIZE;
    entry.type = LIMINE_MEMMAP_USABLE;
    limine_memmap_entry* entries[] = {&entry};

    check(initialize_map(entries, 1), "small PMM fixture initializes");
    const uint64_t a = PhysicalMemory::allocate_page();
    const uint64_t b = PhysicalMemory::allocate_page();
    const uint64_t c = PhysicalMemory::allocate_page();
    const uint64_t d = PhysicalMemory::allocate_page();
    check(a && b && c && d, "allocator consumes every available frame");
    check(PhysicalMemory::allocate_page() == 0,
          "allocator reports exhaustion without returning a fake frame");

    check(PhysicalMemory::free_page(b), "allocated frame can be released");
    check(PhysicalMemory::allocate_page() == b,
          "released lower frame is reused from the allocation hint");
    check(PhysicalMemory::free_page(a), "first frame can be released");
    check(PhysicalMemory::free_page(b), "reused frame can be released");
    check(PhysicalMemory::free_page(c), "third frame can be released");
    check(PhysicalMemory::free_page(d), "fourth frame can be released");
    check(PhysicalMemory::free_page(b) == false,
          "double free is rejected");
    check(PhysicalMemory::free_page(0x100001) == false,
          "misaligned free is rejected");
    check(PhysicalMemory::free_page(0xFF000) == false,
          "reserved low-memory free is rejected");
    check(PhysicalMemory::free_page(0) == false,
          "zero-address free is rejected");
    check(PhysicalMemory::free_page_count() == 4,
          "free-page accounting is restored exactly");
}

void test_overlap_accounting_and_32gib_limit() {
    limine_memmap_entry first{};
    first.base = 0x100000;
    first.length = 4 * PhysicalMemory::PAGE_SIZE;
    first.type = LIMINE_MEMMAP_USABLE;

    limine_memmap_entry second{};
    second.base = 0x102000;
    second.length = 4 * PhysicalMemory::PAGE_SIZE;
    second.type = LIMINE_MEMMAP_USABLE;

    limine_memmap_entry* overlap_entries[] = {&first, &second};
    check(initialize_map(overlap_entries, 2),
          "overlapping usable regions initialize");
    check(PhysicalMemory::usable_page_count() == 6,
          "overlapping usable regions do not inflate page totals");

    limine_memmap_entry high{};
    high.base = PhysicalMemory::MANAGED_BYTES - PhysicalMemory::PAGE_SIZE;
    high.length = 2 * PhysicalMemory::PAGE_SIZE;
    high.type = LIMINE_MEMMAP_USABLE;
    limine_memmap_entry* high_entries[] = {&high};
    check(initialize_map(high_entries, 1),
          "region crossing allocator ceiling is safely clipped");
    check(PhysicalMemory::usable_page_count() == 1,
          "frames above the documented 32 GiB ceiling are excluded");
    check(PhysicalMemory::allocate_page() ==
              PhysicalMemory::MANAGED_BYTES - PhysicalMemory::PAGE_SIZE,
          "highest managed frame remains allocatable");
}

void test_invalid_maps() {
    check(!PhysicalMemory::initialize(nullptr),
          "null memory map is rejected");

    limine_memmap_entry overflow{};
    overflow.base = std::numeric_limits<uint64_t>::max() - 4;
    overflow.length = 16;
    overflow.type = LIMINE_MEMMAP_USABLE;

    limine_memmap_entry empty{};
    empty.base = 0x100000;
    empty.length = 0;
    empty.type = LIMINE_MEMMAP_USABLE;

    limine_memmap_entry reserved{};
    reserved.base = 0x100000;
    reserved.length = PhysicalMemory::PAGE_SIZE;
    reserved.type = LIMINE_MEMMAP_RESERVED;

    limine_memmap_entry* entries[] = {&overflow, &empty, &reserved};
    check(!initialize_map(entries, 3),
          "overflowing, empty and non-usable entries are ignored");
    check(!PhysicalMemory::is_initialized(),
          "PMM stays unavailable when no usable frames exist");
}
}

int main() {
    std::puts("UniverseOS physical memory manager host tests");
    test_overlap_and_low_memory_reservation();
    test_unaligned_region_rounds_inward();
    test_exhaustion_and_free_safety();
    test_overlap_accounting_and_32gib_limit();
    test_invalid_maps();

    std::printf("PMM host tests: %u failure(s)\n", failures);
    return failures == 0 ? 0 : 1;
}
