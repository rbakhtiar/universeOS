
#pragma once

#include <stdint.h>

namespace universe::cpu {

struct Information {
    uint32_t maximum_basic_leaf;
    uint32_t maximum_extended_leaf;
    bool sse;
    bool sse2;
    bool avx;
    bool avx2;
    bool long_mode;
    char vendor[13];
};

Information detect();

}
