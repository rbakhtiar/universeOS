
#include <stdint.h>

uint64_t universe_hash64(const char *text) {
    if (text == 0) return 0;

    uint64_t hash = 14695981039346656037ULL;

    while (*text) {
        hash ^= (uint8_t)*text++;
        hash *= 1099511628211ULL;
    }

    return hash;
}
