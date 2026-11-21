#ifndef RVL_SDK_REVOLUTION_TYPES_H
#define RVL_SDK_REVOLUTION_TYPES_H

#include <types.h>

typedef volatile u8 vu8;
typedef volatile u16 vu16;
typedef volatile u32 vu32;
typedef volatile u64 vu64;
typedef volatile s8 vs8;
typedef volatile s16 vs16;
typedef volatile s32 vs32;
typedef volatile s64 vs64;
typedef volatile f32 vf32;
typedef volatile f64 vf64;

#ifdef __MWERKS__
#define __REGISTER register
#else
#define __REGISTER
#endif

#if !defined(AT_ADDRESS)
#if defined(__MWERKS__)
#define AT_ADDRESS(x) : x
#else
#define AT_ADDRESS(x)
#endif
#endif

#if __MWERKS__
#if !defined(METRO_TRK) && __MWERKS__ >= 0x3000
#define ALWAYS_INLINE __attribute__((always_inline))
#define NO_INLINE __attribute__((noinline))
#else
#define ALWAYS_INLINE
#define NO_INLINE
#endif
#define ATTRIBUTE_ALIGN(num) __attribute__((aligned(num)))
#define ATTRIBUTE_PACKED __attribute__((packed))
#define ATTRIBUTE_WEAK __attribute__((weak))
#else
#define ALWAYS_INLINE
#define NO_INLINE
#define ATTRIBUTE_ALIGN(num)
#define ATTRIBUTE_PACKED
#define ATTRIBUTE_WEAK
#endif

#define ALIGN_PREV(X, N) ((X) & ~((N) - 1))
#define ALIGN_NEXT(X, N) ALIGN_PREV(((X) + (N) - 1), N)
#define ARRAY_SIZEU(o) (sizeof(o) / sizeof(o[0]))
#define IS_ALIGNED(x, align) (((unsigned long)(x) & ((align) - 1)) == 0)
#define IS_NOT_ALIGNED(X, N) (((X) & ((N) - 1)) != 0)

#endif
