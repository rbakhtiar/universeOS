#pragma once
#include <stdint.h>

namespace ACPI {
struct RsdpInfo {
    uint8_t revision;
    uint32_t rsdt_address;
    uint64_t xsdt_address;
    bool has_xsdt;
};

// Validate the firmware-provided RSDP signature and checksums before any
// ACPI table address is trusted. The bootloader owns the supplied memory.
bool inspect_rsdp(const void* address, RsdpInfo& out);
}
