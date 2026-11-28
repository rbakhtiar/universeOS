
#include "kernel/cpu.hpp"

namespace universe::cpu {

static void cpuid(
    uint32_t leaf,
    uint32_t subleaf,
    uint32_t& a,
    uint32_t& b,
    uint32_t& c,
    uint32_t& d
) {
    asm volatile(
        "cpuid"
        : "=a"(a), "=b"(b), "=c"(c), "=d"(d)
        : "a"(leaf), "c"(subleaf)
    );
}

Information detect() {
    Information info{};

    uint32_t a, b, c, d;

    cpuid(0, 0, a, b, c, d);
    info.maximum_basic_leaf = a;

    *reinterpret_cast<uint32_t*>(info.vendor + 0) = b;
    *reinterpret_cast<uint32_t*>(info.vendor + 4) = d;
    *reinterpret_cast<uint32_t*>(info.vendor + 8) = c;

    info.vendor[12] = '\0';

    cpuid(0x80000000, 0, a, b, c, d);
    info.maximum_extended_leaf = a;

    if (info.maximum_basic_leaf >= 1) {
        cpuid(1, 0, a, b, c, d);

        info.sse = (d & (1u << 25)) != 0;
        info.sse2 = (d & (1u << 26)) != 0;

        info.avx = (c & (1u << 28)) != 0;
    }

    if (info.maximum_basic_leaf >= 7) {
        cpuid(7, 0, a, b, c, d);

        info.avx2 = (b & (1u << 5)) != 0;
    }

    if (info.maximum_extended_leaf >= 0x80000001) {
        cpuid(0x80000001, 0, a, b, c, d);

        info.long_mode = (d & (1u << 29)) != 0;
    }

    return info;
}

}
