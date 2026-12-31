#include "arch/x86_64/acpi.hpp"

#include <array>
#include <cstdint>
#include <cstdio>
#include <cstring>

namespace {
unsigned failures = 0;

void check(bool ok, const char* name) {
    std::printf("[%s] %s\n", ok ? "PASS" : "FAIL", name);
    if (!ok) ++failures;
}

void fix_checksum(std::uint8_t* data, std::size_t length, std::size_t offset) {
    data[offset] = 0;
    std::uint8_t sum = 0;
    for (std::size_t i = 0; i < length; ++i)
        sum = static_cast<std::uint8_t>(sum + data[i]);
    data[offset] = static_cast<std::uint8_t>(0u - sum);
}

std::array<std::uint8_t, 36> make_v1() {
    std::array<std::uint8_t, 36> b{};
    std::memcpy(b.data(), "RSD PTR ", 8);
    b[15] = 0;
    b[16] = 0x00; b[17] = 0x10; b[18] = 0x00; b[19] = 0x00;
    fix_checksum(b.data(), 20, 8);
    return b;
}

std::array<std::uint8_t, 36> make_v2() {
    auto b = make_v1();
    b[15] = 2;
    b[20] = 36;
    b[21] = b[22] = b[23] = 0;
    const std::uint64_t xsdt = 0x123456789ABCDEF0ULL;
    for (unsigned i = 0; i < 8; ++i)
        b[24 + i] = static_cast<std::uint8_t>(xsdt >> (i * 8));
    fix_checksum(b.data(), 20, 8);
    fix_checksum(b.data(), 36, 32);
    return b;
}
}

int main() {
    ACPI::RsdpInfo info{};

    auto v1 = make_v1();
    check(ACPI::inspect_rsdp(v1.data(), info), "accept valid ACPI 1.0 RSDP");
    check(info.revision == 0 && info.rsdt_address == 0x1000 && !info.has_xsdt,
          "decode ACPI 1.0 revision and RSDT address");

    auto bad_signature = v1;
    bad_signature[0] = 'X';
    check(!ACPI::inspect_rsdp(bad_signature.data(), info),
          "reject invalid RSDP signature");

    auto bad_legacy_sum = v1;
    bad_legacy_sum[9] ^= 0x01;
    check(!ACPI::inspect_rsdp(bad_legacy_sum.data(), info),
          "reject invalid legacy checksum");

    auto v2 = make_v2();
    check(ACPI::inspect_rsdp(v2.data(), info), "accept valid ACPI 2.0+ RSDP");
    check(info.revision == 2 && info.has_xsdt &&
              info.xsdt_address == 0x123456789ABCDEF0ULL,
          "decode 64-bit XSDT address");

    auto bad_extended_sum = v2;
    bad_extended_sum[35] ^= 0x80;
    check(!ACPI::inspect_rsdp(bad_extended_sum.data(), info),
          "reject invalid extended checksum");

    auto short_length = v2;
    short_length[20] = 35;
    fix_checksum(short_length.data(), 20, 8);
    check(!ACPI::inspect_rsdp(short_length.data(), info),
          "reject ACPI 2.0+ length shorter than fixed header");

    auto oversized_length = v2;
    oversized_length[20] = 1;
    oversized_length[21] = 0x10; // 4097 bytes
    fix_checksum(oversized_length.data(), 20, 8);
    check(!ACPI::inspect_rsdp(oversized_length.data(), info),
          "reject ACPI 2.0+ length above 4 KiB");

    check(!ACPI::inspect_rsdp(nullptr, info), "reject null RSDP pointer");

    std::printf("ACPI RSDP host tests: %u failure(s)\n", failures);
    return failures == 0 ? 0 : 1;
}
