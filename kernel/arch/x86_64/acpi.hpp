#pragma once
#include <stddef.h>
#include <stdint.h>

namespace ACPI {
struct RsdpInfo {
    uint8_t revision;
    uint32_t rsdt_address;
    uint64_t xsdt_address;
    bool has_xsdt;
};

struct SdtInfo {
    char signature[5];
    uint32_t length;
    uint8_t revision;
};

struct RootTableInfo {
    bool is_xsdt;
    uint32_t entry_count;
    uint32_t length;
};

bool inspect_rsdp(const void* address, RsdpInfo& out);
bool inspect_sdt(const void* address, size_t available, SdtInfo& out);
bool inspect_root_table(const void* address, size_t available,
                        RootTableInfo& out);
bool read_root_table_entry(const void* address, size_t available,
                           uint32_t index, uint64_t& physical_address_out);
}

