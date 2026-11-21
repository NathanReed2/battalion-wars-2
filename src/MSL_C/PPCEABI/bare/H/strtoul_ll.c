#include "stdio_api.h"
#include "errno.h"

#pragma exceptions on

unsigned long long __strtoull(int base, int max_width, int (*ReadProc)(void*, int, int), void* ReadProcArg, int* chars_scanned, int* negative, int* overflow);

#define LLONG_MAX_ 0x7FFFFFFFFFFFFFFFLL
#define LLONG_MIN_ (-0x7FFFFFFFFFFFFFFFLL - 1)

long long atoll(const char* str) {
    unsigned long long uvalue;
    long long svalue;
    int overflow, negative, count;

    __InStrCtrl isc;
    isc.NextChar = (char*)str;
    isc.NullCharDetected = 0;

    uvalue = __strtoull(10, 0x7FFFFFFF, &__StringRead, (void*)&isc, &count, &negative, &overflow);

    if (overflow || (!negative && uvalue > LLONG_MAX_) || (negative && uvalue > -LLONG_MIN_)) {
        svalue = (negative ? LLONG_MIN_ : LLONG_MAX_);
        errno = 0x22;
    }
    else {
        svalue = (negative ? (long long)-uvalue : (long long)uvalue);
    }

    return svalue;
}
