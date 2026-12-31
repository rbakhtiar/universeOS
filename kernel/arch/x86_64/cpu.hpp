#pragma once
#include <stdint.h>

namespace CPU {
struct Information {
    char vendor[13];
    char brand[49];
    uint32_t max_basic_leaf;
    uint32_t max_extended_leaf;
    uint32_t stepping;
    uint32_t model;
    uint32_t family;
    uint32_t type;
    uint32_t logical_processors;
    uint32_t initial_apic_id;
    bool has_tsc;
    bool has_msr;
    bool has_apic;
    bool has_x2apic;
    bool has_sse;
    bool has_sse2;
    bool has_sse3;
    bool has_ssse3;
    bool has_sse41;
    bool has_sse42;
    bool has_avx;
    bool has_nx;
    bool has_1g_pages;
    bool has_rdtscp;
    bool has_invariant_tsc;
};

// Reads CPUID leaves supported by the processor. No MSRs are modified.
bool initialize();
const Information& information();
}
