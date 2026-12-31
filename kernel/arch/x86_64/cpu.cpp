#include "cpu.hpp"

namespace CPU {
namespace {
struct Registers { uint32_t a, b, c, d; };

static Registers cpuid(uint32_t leaf, uint32_t subleaf = 0) {
    Registers r{};
    asm volatile("cpuid"
        : "=a"(r.a), "=b"(r.b), "=c"(r.c), "=d"(r.d)
        : "a"(leaf), "c"(subleaf));
    return r;
}

static Information info{};
static bool ready = false;

static uint64_t read_xcr0() {
    uint32_t low = 0;
    uint32_t high = 0;
    asm volatile("xgetbv" : "=a"(low), "=d"(high) : "c"(0));
    return (static_cast<uint64_t>(high) << 32) | low;
}

static void copy_vendor(char* out, const Registers& one) {
    const uint32_t words[3] = {one.b, one.d, one.c};
    for (unsigned w = 0; w < 3; ++w)
        for (unsigned n = 0; n < 4; ++n)
            out[w * 4 + n] = static_cast<char>(words[w] >> (n * 8));
    out[12] = '\0';
}
}

bool initialize() {
    ready = false;
    info = {};
    const Registers root = cpuid(0);
    info.max_basic_leaf = root.a;
    copy_vendor(info.vendor, root);

    const Registers ext_root = cpuid(0x80000000);
    info.max_extended_leaf = ext_root.a;

    if (info.max_basic_leaf >= 1) {
        const Registers one = cpuid(1);
        info.stepping = one.a & 0xF;
        info.model = (one.a >> 4) & 0xF;
        info.family = (one.a >> 8) & 0xF;
        info.type = (one.a >> 12) & 0x3;
        const uint32_t ext_model = (one.a >> 16) & 0xF;
        const uint32_t ext_family = (one.a >> 20) & 0xFF;
        if (info.family == 0xF) info.family += ext_family;
        if (info.family == 0x6 || info.family == 0xF)
            info.model += ext_model << 4;
        info.logical_processors = (one.b >> 16) & 0xFF;
        info.initial_apic_id = (one.b >> 24) & 0xFF;
        info.has_tsc = (one.d & (1u << 4)) != 0;
        info.has_msr = (one.d & (1u << 5)) != 0;
        info.has_apic = (one.d & (1u << 9)) != 0;
        info.has_sse = (one.d & (1u << 25)) != 0;
        info.has_sse2 = (one.d & (1u << 26)) != 0;
        info.has_sse3 = (one.c & (1u << 0)) != 0;
        info.has_ssse3 = (one.c & (1u << 9)) != 0;
        info.has_sse41 = (one.c & (1u << 19)) != 0;
        info.has_sse42 = (one.c & (1u << 20)) != 0;
        info.has_x2apic = (one.c & (1u << 21)) != 0;
        info.has_pcid = (one.c & (1u << 17)) != 0;
        info.has_tsc_deadline = (one.c & (1u << 24)) != 0;
        info.has_rdrand = (one.c & (1u << 30)) != 0;
        info.has_xsave = (one.c & (1u << 26)) != 0;
        info.has_osxsave = (one.c & (1u << 27)) != 0;
        info.has_avx_hardware = (one.c & (1u << 28)) != 0;

        // AVX requires CPU support, XSAVE, OSXSAVE and XCR0 XMM/YMM state.
        if (info.has_xsave && info.has_osxsave && info.has_avx_hardware) {
            const uint64_t xcr0 = read_xcr0();
            info.has_avx = (xcr0 & 0x6) == 0x6;
        }
    }

    if (info.max_basic_leaf >= 7) {
        const Registers seven = cpuid(7, 0);
        info.has_fsgsbase = (seven.b & (1u << 0)) != 0;
        info.has_erms = (seven.b & (1u << 9)) != 0;
        info.has_invpcid = (seven.b & (1u << 10)) != 0;
        info.has_smep = (seven.b & (1u << 7)) != 0;
        info.has_smap = (seven.b & (1u << 20)) != 0;
        info.has_rdseed = (seven.b & (1u << 18)) != 0;
    }

    if (info.max_extended_leaf >= 0x80000001) {
        const Registers ext = cpuid(0x80000001);
        info.has_nx = (ext.d & (1u << 20)) != 0;
        info.has_1g_pages = (ext.d & (1u << 26)) != 0;
        info.has_rdtscp = (ext.d & (1u << 27)) != 0;
    }

    if (info.max_extended_leaf >= 0x80000007) {
        const Registers power = cpuid(0x80000007);
        info.has_invariant_tsc = (power.d & (1u << 8)) != 0;
    }

    if (info.max_extended_leaf >= 0x80000004) {
        const uint32_t unused = 0;
        (void)unused;
        for (uint32_t leaf = 0; leaf < 3; ++leaf) {
            const Registers brand = cpuid(0x80000002 + leaf);
            const uint32_t words[4] = {brand.a, brand.b, brand.c, brand.d};
            for (uint32_t word = 0; word < 4; ++word)
                for (uint32_t byte = 0; byte < 4; ++byte)
                    info.brand[leaf * 16 + word * 4 + byte] =
                        static_cast<char>(words[word] >> (byte * 8));
        }
        info.brand[48] = '\0';
    } else {
        info.brand[0] = '\0';
    }

    ready = info.max_basic_leaf >= 1;
    return ready;
}

const Information& information() { return info; }

bool self_test() {
    if (!ready || info.vendor[12] != '\0' || info.brand[48] != '\0')
        return false;
    if (info.has_osxsave && !info.has_xsave)
        return false;
    if (info.has_avx && (!info.has_avx_hardware ||
                         !info.has_xsave || !info.has_osxsave))
        return false;
    if (info.has_nx && info.max_extended_leaf < 0x80000001)
        return false;
    if (info.has_1g_pages && info.max_extended_leaf < 0x80000001)
        return false;
    return true;
}
}
