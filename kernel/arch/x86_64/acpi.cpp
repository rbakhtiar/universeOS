#include "acpi.hpp"
#include <stddef.h>

namespace ACPI {
namespace {
static uint8_t read8(const uint8_t* p, size_t offset) {
    return p[offset];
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
}

bool inspect_rsdp(const void* address, RsdpInfo& out) {
    out = {};
    if (!address)
        return false;

    const auto* bytes = static_cast<const uint8_t*>(address);
    static constexpr char signature[8] = {'R','S','D',' ','P','T','R',' '};
    for (size_t i = 0; i < sizeof(signature); ++i) {
        if (bytes[i] != static_cast<uint8_t>(signature[i]))
            return false;
    }

    // The original ACPI 1.0 structure is exactly 20 bytes.
    if (!checksum_ok(bytes, 20))
        return false;

    out.revision = read8(bytes, 15);
    out.rsdt_address = read32(bytes, 16);

    if (out.revision >= 2) {
        // ACPI 2.0+ adds a length and extended checksum. Reject implausible
        // lengths before scanning memory; the fixed header is 36 bytes.
        const uint32_t length = read32(bytes, 20);
        if (length < 36 || length > 4096 || !checksum_ok(bytes, length)) {
            out = {};
            return false;
        }
        out.xsdt_address = read64(bytes, 24);
        out.has_xsdt = out.xsdt_address != 0;
    }

    // A root table pointer is required for useful ACPI discovery.
    if (out.has_xsdt || out.rsdt_address != 0)
        return true;

    out = {};
    return false;
}
}
