#line 1
/**
 * CodeWarrior helper macros
 * (The macros declare prototypes for -requireprotos)
 */

#ifndef CW_HELPERS_H
#define CW_HELPERS_H

#include <macros.h>

// Code parsers (IntelliSense, clangd).
#if defined(COMPAT_ANY)
#define CW_FORCEACTIVE(module, ...)
#define CW_FORCELITERAL(module, ...)
#define CW_FORCEACTIVE_DTOR(module, cls)
#define CW_INLINE
#define CW_DONT_INLINE
// CodeWarrior.
// (This version of CW does not support pragmas inside macros.)
#else
// Force reference specific data
#define CW_FORCEACTIVE(module, ...)                                        \
    void fake_function(...);                                                   \
    void CONCAT(FORCEACTIVE##module, __LINE__)(void);                          \
    void CONCAT(FORCEACTIVE##module, __LINE__)(void) {                         \
        fake_function(__VA_ARGS__);                                            \
    }

// Force literal ordering, such as floats in sdata2
#define CW_FORCELITERAL(module, ...)                                       \
    void CONCAT(FORCELITERAL##module, __LINE__)(void);                         \
    void CONCAT(FORCELITERAL##module, __LINE__)(void) {                        \
        (__VA_ARGS__);                                                         \
    }

// Force reference destructor
#define CW_FORCEACTIVE_DTOR(module, cls)                                   \
    void CONCAT(FORCEDTOR##module##cls, __LINE__)(void);                       \
    void CONCAT(FORCEDTOR##module##cls, __LINE__)(void) {                      \
        cls dummy;                                                             \
        dummy.~cls();                                                          \
    }

#define CW_INLINE inline
#define CW_DONT_INLINE __attribute__((never_inline))
#endif

#endif
