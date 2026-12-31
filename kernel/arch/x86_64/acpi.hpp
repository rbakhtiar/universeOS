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

constexpr uint32_t MADT_MAX_PROCESSORS = 64;
constexpr uint32_t MADT_MAX_IO_APICS = 16;
constexpr uint32_t MADT_MAX_ISO = 32;

struct MadtProcessor {
    uint32_t processor_uid;
    uint32_t apic_id;
    uint32_t flags;
    bool x2apic;
};

struct MadtIoApic {
    uint8_t id;
    uint32_t address;
    uint32_t gsi_base;
};

struct MadtInterruptOverride {
    uint8_t bus;
    uint8_t source;
    uint32_t gsi;
    uint16_t flags;
};

struct MadtInfo {
    uint32_t local_apic_address;
    uint32_t flags;
    uint32_t processor_count;
    uint32_t io_apic_count;
    uint32_t interrupt_override_count;
    uint32_t nmi_record_count;
    bool has_local_apic_address_override;
    uint64_t local_apic_address_override;
    MadtProcessor processors[MADT_MAX_PROCESSORS];
    MadtIoApic io_apics[MADT_MAX_IO_APICS];
    MadtInterruptOverride interrupt_overrides[MADT_MAX_ISO];
};

bool inspect_rsdp(const void* address, RsdpInfo& out);
bool inspect_sdt(const void* address, size_t available, SdtInfo& out);
bool inspect_root_table(const void* address, size_t available,
                        RootTableInfo& out);
bool read_root_table_entry(const void* address, size_t available,
                           uint32_t index, uint64_t& physical_address_out);
bool inspect_madt(const void* address, size_t available, MadtInfo& out);
}
