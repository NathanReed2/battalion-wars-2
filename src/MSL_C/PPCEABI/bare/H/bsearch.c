#include <stddef.h>

#pragma exceptions on

void* bsearch(const void* key, const void* base, size_t num, size_t size, int (*compare)(const void*, const void*)) {
    char* p;
    size_t lo;
    size_t hi;
    size_t mid;
    int cmp;

    if (key == NULL || base == NULL || num == 0 || size == 0 || compare == NULL) {
        return NULL;
    }

    cmp = compare(key, base);
    if (cmp == 0) {
        return (void*)base;
    }
    if (cmp < 0) {
        return NULL;
    }

    lo = 1;
    hi = num - 1;
    while (lo <= hi) {
        mid = (lo + hi) >> 1;
        p = (char*)base + size * mid;
        cmp = compare(key, p);
        if (cmp == 0) {
            return p;
        }
        if (cmp < 0) {
            hi = mid - 1;
        } else {
            lo = mid + 1;
        }
    }

    return NULL;
}
