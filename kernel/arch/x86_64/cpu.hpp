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
    bool has_xsave;
    bool has_osxsave;
    bool has_avx_hardware;
    bool has_avx; // Requires OSXSAVE and XCR0 XMM/YMM state.
    bool has_pcid;
    bool has_tsc_deadline;
    bool has_rdrand;
    bool has_fsgsbase;
    bool has_erms;
    bool has_invpcid;
    bool has_smep;
    bool has_smap;
    bool has_rdseed;
    bool has_nx;
    bool has_1g_pages;
    bool has_rdtscp;
    bool has_invariant_tsc;
};

// Reads CPUID leaves supported by the processor. Does not enable CPU features.
bool initialize();
const Information& information();
bool self_test();
}
