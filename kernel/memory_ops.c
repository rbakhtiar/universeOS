
#include <stddef.h>

void *memset(void *destination, int value, size_t count) {
    unsigned char *dst = (unsigned char *)destination;

    for (size_t i = 0; i < count; ++i) {
        dst[i] = (unsigned char)value;
    }

    return destination;
}

void *memcpy(void *destination, const void *source, size_t count) {
    unsigned char *dst = (unsigned char *)destination;
    const unsigned char *src = (const unsigned char *)source;

    for (size_t i = 0; i < count; ++i) {
        dst[i] = src[i];
    }

    return destination;
}

void *memmove(void *destination, const void *source, size_t count) {
    unsigned char *dst = (unsigned char *)destination;
    const unsigned char *src = (const unsigned char *)source;

    if (dst == src || count == 0) return destination;

    if (dst < src || dst >= src + count) {
        for (size_t i = 0; i < count; ++i) {
            dst[i] = src[i];
        }
    } else {
        for (size_t i = count; i > 0; --i) {
            dst[i - 1] = src[i - 1];
        }
    }

    return destination;
}

int memcmp(const void *left, const void *right, size_t count) {
    const unsigned char *a = (const unsigned char *)left;
    const unsigned char *b = (const unsigned char *)right;

    for (size_t i = 0; i < count; ++i) {
        if (a[i] != b[i]) {
            return (int)a[i] - (int)b[i];
        }
    }

    return 0;
}
