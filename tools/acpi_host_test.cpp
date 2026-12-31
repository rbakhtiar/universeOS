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
std::array<std::uint8_t, 64> make_xsdt() {
    std::array<std::uint8_t, 64> b{};
    std::memcpy(b.data(), "XSDT", 4);
    b[4] = 52;
    b[8] = 1;
    const std::uint64_t entries[] = {
        0x1122334455667788ULL, 0x8877665544332211ULL
    };
    for (unsigned n = 0; n < 2; ++n) {
        for (unsigned i = 0; i < 8; ++i)
            b[36 + n * 8 + i] =
                static_cast<std::uint8_t>(entries[n] >> (i * 8));
    }
    fix_checksum(b.data(), 52, 9);
    return b;
}

std::array<std::uint8_t, 44> make_rsdt() {
    std::array<std::uint8_t, 44> b{};
    std::memcpy(b.data(), "RSDT", 4);
    b[4] = 44;
    b[8] = 1;
    const std::uint32_t entries[] = {0x00102000, 0x00ABC000};
    for (unsigned n = 0; n < 2; ++n) {
        for (unsigned i = 0; i < 4; ++i)
            b[36 + n * 4 + i] =
                static_cast<std::uint8_t>(entries[n] >> (i * 8));
    }
    fix_checksum(b.data(), 44, 9);
    return b;
}

void test_sdt_and_root_tables() {
    ACPI::SdtInfo sdt{};
    ACPI::RootTableInfo root{};
    std::uint64_t address = 0;

    auto xsdt = make_xsdt();
    check(ACPI::inspect_sdt(xsdt.data(), xsdt.size(), sdt),
          "accept valid ACPI SDT header and checksum");
    check(sdt.signature[0] == 'X' && sdt.length == 52 && sdt.revision == 1,
          "decode SDT signature, length and revision");
    check(ACPI::inspect_root_table(xsdt.data(), xsdt.size(), root) &&
              root.is_xsdt && root.entry_count == 2,
          "accept XSDT with correctly sized 64-bit entries");
    check(ACPI::read_root_table_entry(xsdt.data(), xsdt.size(), 0, address) &&
              address == 0x1122334455667788ULL,
          "read first 64-bit XSDT physical address");
    check(ACPI::read_root_table_entry(xsdt.data(), xsdt.size(), 1, address) &&
              address == 0x8877665544332211ULL,
          "read second 64-bit XSDT physical address");
    check(!ACPI::read_root_table_entry(xsdt.data(), xsdt.size(), 2, address),
          "reject XSDT entry index outside the table");

    auto rsdt = make_rsdt();
    check(ACPI::inspect_root_table(rsdt.data(), rsdt.size(), root) &&
              !root.is_xsdt && root.entry_count == 2,
          "accept RSDT with correctly sized 32-bit entries");
    check(ACPI::read_root_table_entry(rsdt.data(), rsdt.size(), 1, address) &&
              address == 0x00ABC000,
          "read and widen 32-bit RSDT physical address");

    auto bad_checksum = xsdt;
    bad_checksum[40] ^= 0x01;
    check(!ACPI::inspect_sdt(bad_checksum.data(), bad_checksum.size(), sdt),
          "reject SDT with invalid checksum");

    check(!ACPI::inspect_sdt(xsdt.data(), 35, sdt),
          "reject SDT buffer shorter than fixed header");
    check(!ACPI::inspect_sdt(xsdt.data(), 51, sdt),
          "reject SDT whose declared length exceeds mapped bytes");

    auto wrong_signature = xsdt;
    std::memcpy(wrong_signature.data(), "FACP", 4);
    fix_checksum(wrong_signature.data(), 52, 9);
    check(!ACPI::inspect_root_table(wrong_signature.data(),
                                    wrong_signature.size(), root),
          "reject non-root SDT as XSDT/RSDT");

    auto malformed = rsdt;
    malformed[4] = 41;
    fix_checksum(malformed.data(), 41, 9);
    check(!ACPI::inspect_root_table(malformed.data(), malformed.size(), root),
          "reject root table with partial entry bytes");

    auto null_entry = make_xsdt();
    for (unsigned i = 0; i < 8; ++i)
        null_entry[36 + i] = 0;
    fix_checksum(null_entry.data(), 52, 9);
    check(!ACPI::read_root_table_entry(null_entry.data(),
                                       null_entry.size(), 0, address),
          "reject null physical address in root table");
}


void test_madt() {
    std::array<std::uint8_t, 64> b{};
    std::memcpy(b.data(), "APIC", 4);
    b[4] = 64; b[36] = 0x00; b[37] = 0x00; b[38] = 0xE0; b[39] = 0xFE; b[40] = 1;
    b[44] = 0; b[45] = 8;             // processor LAPIC
    b[52] = 1; b[53] = 12; b[54] = 2; // IOAPIC
    b[56] = 0x00; b[57] = 0x10; b[58] = 0x00; b[59] = 0xF0;
    b[60] = 0;                         // GSI base
    b[9] = 0;
    std::uint8_t sum = 0; for (auto v : b) sum = static_cast<std::uint8_t>(sum + v);
    b[9] = static_cast<std::uint8_t>(0u - sum);
    ACPI::MadtInfo info{};
    check(ACPI::inspect_madt(b.data(), b.size(), info), "accept valid MADT with LAPIC and IOAPIC records");
    check(info.local_apic_address == 0xFEE00000 && info.flags == 1 &&
          info.processor_local_apic_count == 1 && info.io_apic_count == 1,
          "decode MADT fixed header and topology counts");
    check(info.io_apics[0].id == 2 && info.io_apics[0].physical_address == 0xF0001000,
          "decode I/O APIC ID and MMIO physical address");
    auto bad = b; bad[45] = 0;
    bad[9] = 0; sum = 0; for (auto v : bad) sum = static_cast<std::uint8_t>(sum + v);
    bad[9] = static_cast<std::uint8_t>(0u - sum);
    check(!ACPI::inspect_madt(bad.data(), bad.size(), info), "reject zero-length MADT record");
    bad = b; bad[45] = 0xFF;
    bad[9] = 0; sum = 0; for (auto v : bad) sum = static_cast<std::uint8_t>(sum + v);
    bad[9] = static_cast<std::uint8_t>(0u - sum);
    check(!ACPI::inspect_madt(bad.data(), bad.size(), info), "reject MADT record extending beyond table");
    bad = b; bad[9] ^= 1;
    check(!ACPI::inspect_madt(bad.data(), bad.size(), info), "reject MADT with invalid checksum");
    check(!ACPI::inspect_madt(b.data(), 43, info), "reject truncated MADT fixed header");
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

    test_sdt_and_root_tables();
    test_madt();

    std::printf("ACPI host tests: %u failure(s)\n", failures);
    return failures == 0 ? 0 : 1;
}
