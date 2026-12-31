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
void fix_checksum(std::uint8_t* d, std::size_t n, std::size_t at) {
    d[at] = 0; std::uint8_t sum = 0;
    for (std::size_t i=0;i<n;++i) sum=static_cast<std::uint8_t>(sum+d[i]);
    d[at]=static_cast<std::uint8_t>(0u-sum);
}
std::array<std::uint8_t,36> make_v1() {
    std::array<std::uint8_t,36>b{}; std::memcpy(b.data(),"RSD PTR ",8);
    b[16]=0; b[17]=0x10; fix_checksum(b.data(),20,8); return b;
}
std::array<std::uint8_t,36> make_v2() {
    auto b=make_v1(); b[15]=2; b[20]=36;
    const std::uint64_t x=0x123456789ABCDEF0ULL;
    for(unsigned i=0;i<8;++i)b[24+i]=static_cast<std::uint8_t>(x>>(i*8));
    fix_checksum(b.data(),20,8); fix_checksum(b.data(),36,32); return b;
}
std::array<std::uint8_t,64> make_xsdt() {
    std::array<std::uint8_t,64>b{}; std::memcpy(b.data(),"XSDT",4); b[4]=52; b[8]=1;
    const std::uint64_t e[]={0x1122334455667788ULL,0x8877665544332211ULL};
    for(unsigned n=0;n<2;++n)for(unsigned i=0;i<8;++i)b[36+n*8+i]=static_cast<std::uint8_t>(e[n]>>(i*8));
    fix_checksum(b.data(),52,9); return b;
}
std::array<std::uint8_t,44> make_rsdt() {
    std::array<std::uint8_t,44>b{}; std::memcpy(b.data(),"RSDT",4); b[4]=44; b[8]=1;
    const std::uint32_t e[]={0x00102000,0x00ABC000};
    for(unsigned n=0;n<2;++n)for(unsigned i=0;i<4;++i)b[36+n*4+i]=static_cast<std::uint8_t>(e[n]>>(i*8));
    fix_checksum(b.data(),44,9); return b;
}
std::array<std::uint8_t,82> make_madt() {
    std::array<std::uint8_t,82>b{}; std::memcpy(b.data(),"APIC",4); b[4]=82; b[8]=5;
    b[36]=0;b[37]=0;b[38]=0xE0;b[39]=0xFE; // 0xFEE00000 local APIC address
    b[40]=1;
    // Type 0 processor LAPIC, UID 2, APIC ID 7, enabled.
    const std::uint8_t cpu[]={0,8,2,7,1,0,0,0};
    std::memcpy(b.data()+44,cpu,sizeof(cpu));
    // Type 1 I/O APIC, ID 3, MMIO 0xFEC00000, GSI base 0.
    const std::uint8_t io[]={1,12,3,0,0,0,0xC0,0xFE,0,0,0,0};
    std::memcpy(b.data()+52,io,sizeof(io));
    // Type 2 ISA IRQ0 override to GSI2.
    const std::uint8_t iso[]={2,10,0,0,2,0,0,0,0,0};
    std::memcpy(b.data()+64,iso,sizeof(iso));
    // Unknown record must be skipped.
    const std::uint8_t unknown[]={0x7F,8,1,2,3,4,5,6};
    std::memcpy(b.data()+74,unknown,sizeof(unknown));
    fix_checksum(b.data(),b.size(),9); return b;
}
void test_roots() {
    ACPI::SdtInfo s{}; ACPI::RootTableInfo r{}; std::uint64_t a=0;
    auto x=make_xsdt();
    check(ACPI::inspect_sdt(x.data(),x.size(),s),"accept valid SDT header/checksum");
    check(s.signature[0]=='X'&&s.length==52&&s.revision==1,"decode SDT metadata");
    check(ACPI::inspect_root_table(x.data(),x.size(),r)&&r.is_xsdt&&r.entry_count==2,"accept XSDT entries");
    check(ACPI::read_root_table_entry(x.data(),x.size(),0,a)&&a==0x1122334455667788ULL,"read 64-bit XSDT entry");
    check(!ACPI::read_root_table_entry(x.data(),x.size(),2,a),"reject XSDT index out of range");
    auto rs=make_rsdt();
    check(ACPI::inspect_root_table(rs.data(),rs.size(),r)&&!r.is_xsdt&&r.entry_count==2,"accept RSDT entries");
    check(ACPI::read_root_table_entry(rs.data(),rs.size(),1,a)&&a==0x00ABC000,"read 32-bit RSDT entry");
    auto bad=x; bad[40]^=1;
    check(!ACPI::inspect_sdt(bad.data(),bad.size(),s),"reject bad SDT checksum");
    check(!ACPI::inspect_sdt(x.data(),35,s),"reject short SDT header");
    check(!ACPI::inspect_sdt(x.data(),51,s),"reject truncated SDT mapping");
    auto wrong=x; std::memcpy(wrong.data(),"FACP",4); fix_checksum(wrong.data(),52,9);
    check(!ACPI::inspect_root_table(wrong.data(),wrong.size(),r),"reject non-root table signature");
    auto nullx=make_xsdt(); std::memset(nullx.data()+36,0,8); fix_checksum(nullx.data(),52,9);
    check(!ACPI::read_root_table_entry(nullx.data(),nullx.size(),0,a),"reject null root entry");
}
void test_madt() {
    ACPI::MadtInfo m{};
    auto b=make_madt();
    check(ACPI::inspect_madt(b.data(),b.size(),m),"accept MADT with known and unknown records");
    check(m.local_apic_address==0xFEE00000&&m.flags==1,"decode MADT fixed fields");
    check(m.processor_count==1&&m.processors[0].processor_uid==2&&m.processors[0].apic_id==7,"decode processor LAPIC record");
    check(m.io_apic_count==1&&m.io_apics[0].address==0xFEC00000,"decode I/O APIC record");
    check(m.interrupt_override_count==1&&m.interrupt_overrides[0].gsi==2,"decode interrupt source override");
    auto bad=b; bad[45]=1; fix_checksum(bad.data(),bad.size(),9);
    check(!ACPI::inspect_madt(bad.data(),bad.size(),m),"reject zero-length MADT record");
    bad=b; bad[45]=40; fix_checksum(bad.data(),bad.size(),9);
    check(!ACPI::inspect_madt(bad.data(),bad.size(),m),"reject MADT record beyond table end");
    bad=b; bad[45]=7; fix_checksum(bad.data(),bad.size(),9);
    check(!ACPI::inspect_madt(bad.data(),bad.size(),m),"reject undersized known processor record");
    bad=b; bad[0]='X'; fix_checksum(bad.data(),bad.size(),9);
    check(!ACPI::inspect_madt(bad.data(),bad.size(),m),"reject wrong MADT signature");
    check(!ACPI::inspect_madt(b.data(),43,m),"reject truncated MADT fixed header");
    bad=b; bad[50]^=0x80;
    check(!ACPI::inspect_madt(bad.data(),bad.size(),m),"reject MADT checksum failure");
}
}
int main() {
    ACPI::RsdpInfo info{}; auto v1=make_v1();
    check(ACPI::inspect_rsdp(v1.data(),info),"accept ACPI 1.0 RSDP");
    check(info.revision==0&&info.rsdt_address==0x1000&&!info.has_xsdt,"decode ACPI 1.0 RSDP");
    auto bad=v1; bad[0]='X'; check(!ACPI::inspect_rsdp(bad.data(),info),"reject bad RSDP signature");
    bad=v1; bad[9]^=1; check(!ACPI::inspect_rsdp(bad.data(),info),"reject bad legacy checksum");
    auto v2=make_v2(); check(ACPI::inspect_rsdp(v2.data(),info),"accept ACPI 2+ RSDP");
    check(info.has_xsdt&&info.xsdt_address==0x123456789ABCDEF0ULL,"decode XSDT physical address");
    bad=v2; bad[35]^=0x80; check(!ACPI::inspect_rsdp(bad.data(),info),"reject extended checksum");
    check(!ACPI::inspect_rsdp(nullptr,info),"reject null RSDP");
    test_roots(); test_madt();
    std::printf("ACPI host tests: %u failure(s)\n",failures);
    return failures==0?0:1;
}
