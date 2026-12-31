#include "acpi.hpp"
#include <stddef.h>

namespace ACPI {
namespace {
constexpr size_t SDT_HEADER_SIZE = 36;
constexpr uint32_t MAX_SDT_LENGTH = 1024 * 1024;
constexpr uint32_t MAX_ROOT_ENTRIES = 4096;
constexpr size_t MADT_FIXED_SIZE = 44;

static uint8_t read8(const uint8_t* p, size_t offset) {
    return p[offset];
}
static uint16_t read16(const uint8_t* p, size_t offset) {
    return static_cast<uint16_t>(p[offset]) |
           (static_cast<uint16_t>(p[offset + 1]) << 8);
}
static uint32_t read32(const uint8_t* p, size_t offset) {
    return static_cast<uint32_t>(p[offset]) |
           (static_cast<uint32_t>(p[offset + 1]) << 8) |
           (static_cast<uint32_t>(p[offset + 2]) << 16) |
           (static_cast<uint32_t>(p[offset + 3]) << 24);
}
static uint64_t read64(const uint8_t* p, size_t offset) {
    return static_cast<uint64_t>(read32(p, offset)) |
           (static_cast<uint64_t>(read32(p, offset + 4)) << 32);
}
static bool checksum_ok(const uint8_t* bytes, size_t length) {
    uint8_t sum = 0;
    for (size_t i = 0; i < length; ++i)
        sum = static_cast<uint8_t>(sum + bytes[i]);
    return sum == 0;
}
static bool signature_is(const char* actual, const char* expected) {
    for (size_t i = 0; i < 4; ++i) {
        if (actual[i] != expected[i])
            return false;
    }
    return true;
}
}

bool inspect_rsdp(const void* address, RsdpInfo& out) {
    out = {};
    if (!address) return false;
    const auto* bytes = static_cast<const uint8_t*>(address);
    static constexpr char signature[8] = {'R','S','D',' ','P','T','R',' '};
    for (size_t i = 0; i < sizeof(signature); ++i)
        if (bytes[i] != static_cast<uint8_t>(signature[i])) return false;
    if (!checksum_ok(bytes, 20)) return false;
    out.revision = read8(bytes, 15);
    out.rsdt_address = read32(bytes, 16);
    if (out.revision >= 2) {
        const uint32_t length = read32(bytes, 20);
        if (length < 36 || length > 4096 || !checksum_ok(bytes, length)) {
            out = {}; return false;
        }
        out.xsdt_address = read64(bytes, 24);
        out.has_xsdt = out.xsdt_address != 0;
    }
    if (out.has_xsdt || out.rsdt_address != 0) return true;
    out = {}; return false;
}

bool inspect_sdt(const void* address, size_t available, SdtInfo& out) {
    out = {};
    if (!address || available < SDT_HEADER_SIZE) return false;
    const auto* bytes = static_cast<const uint8_t*>(address);
    const uint32_t length = read32(bytes, 4);
    if (length < SDT_HEADER_SIZE || length > MAX_SDT_LENGTH ||
        static_cast<size_t>(length) > available || !checksum_ok(bytes, length))
        return false;
    for (size_t i = 0; i < 4; ++i) out.signature[i] = static_cast<char>(bytes[i]);
    out.signature[4] = 0;
    out.length = length;
    out.revision = read8(bytes, 8);
    return true;
}

bool inspect_root_table(const void* address, size_t available, RootTableInfo& out) {
    out = {};
    SdtInfo sdt{};
    if (!inspect_sdt(address, available, sdt)) return false;
    uint32_t width = 0;
    if (signature_is(sdt.signature, "XSDT")) { out.is_xsdt = true; width = 8; }
    else if (signature_is(sdt.signature, "RSDT")) { width = 4; }
    else { out = {}; return false; }
    const uint32_t payload = sdt.length - static_cast<uint32_t>(SDT_HEADER_SIZE);
    if (payload % width != 0) { out = {}; return false; }
    const uint32_t count = payload / width;
    if (count > MAX_ROOT_ENTRIES) { out = {}; return false; }
    out.entry_count = count;
    out.length = sdt.length;
    return true;
}

bool read_root_table_entry(const void* address, size_t available,
                           uint32_t index, uint64_t& physical_address_out) {
    physical_address_out = 0;
    RootTableInfo root{};
    if (!inspect_root_table(address, available, root) || index >= root.entry_count)
        return false;
    const auto* bytes = static_cast<const uint8_t*>(address);
    const size_t offset = SDT_HEADER_SIZE +
        static_cast<size_t>(index) * (root.is_xsdt ? 8 : 4);
    const uint64_t value = root.is_xsdt ? read64(bytes, offset) : read32(bytes, offset);
    if (!value) return false;
    physical_address_out = value;
    return true;
}

bool inspect_madt(const void* address, size_t available, MadtInfo& out) {
    out = {};
    SdtInfo sdt{};
    if (!inspect_sdt(address, available, sdt) ||
        !signature_is(sdt.signature, "APIC") || sdt.length < MADT_FIXED_SIZE)
        return false;

    const auto* bytes = static_cast<const uint8_t*>(address);
    out.local_apic_address = read32(bytes, 36);
    out.flags = read32(bytes, 40);
    size_t offset = MADT_FIXED_SIZE;
    while (offset < sdt.length) {
        if (sdt.length - offset < 2) { out = {}; return false; }
        const uint8_t type = read8(bytes, offset);
        const uint8_t length = read8(bytes, offset + 1);
        if (length < 2 || static_cast<size_t>(length) > sdt.length - offset) {
            out = {}; return false;
        }
        switch (type) {
        case 0: // Processor Local APIC
            if (length < 8 || out.processor_count >= MADT_MAX_PROCESSORS) { out = {}; return false; }
            out.processors[out.processor_count++] = {
                read8(bytes, offset + 2), read8(bytes, offset + 3),
                read32(bytes, offset + 4), false
            };
            break;
        case 1: // I/O APIC
            if (length < 12 || out.io_apic_count >= MADT_MAX_IO_APICS) { out = {}; return false; }
            out.io_apics[out.io_apic_count++] = {
                read8(bytes, offset + 2), read32(bytes, offset + 4),
                read32(bytes, offset + 8)
            };
            break;
        case 2: // Interrupt Source Override
            if (length < 10 || out.interrupt_override_count >= MADT_MAX_ISO) { out = {}; return false; }
            out.interrupt_overrides[out.interrupt_override_count++] = {
                read8(bytes, offset + 2), read8(bytes, offset + 3),
                read32(bytes, offset + 4), read16(bytes, offset + 8)
            };
            break;
        case 4: // Local APIC NMI
            if (length < 6) { out = {}; return false; }
            ++out.nmi_record_count;
            break;
        case 5: // Local APIC Address Override
            if (length < 12 || out.has_local_apic_address_override) { out = {}; return false; }
            out.local_apic_address_override = read64(bytes, offset + 4);
            if (!out.local_apic_address_override) { out = {}; return false; }
            out.has_local_apic_address_override = true;
            break;
        case 9: // Processor Local x2APIC
            if (length < 16 || out.processor_count >= MADT_MAX_PROCESSORS) { out = {}; return false; }
            out.processors[out.processor_count++] = {
                read32(bytes, offset + 12), read32(bytes, offset + 4),
                read32(bytes, offset + 8), true
            };
            break;
        case 10: // Local x2APIC NMI
            if (length < 12) { out = {}; return false; }
            ++out.nmi_record_count;
            break;
        default:
            // Unknown ACPI entry types are safely skipped using their validated length.
            break;
        }
        offset += length;
    }
    return true;
}
}
