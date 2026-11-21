#line 1
#ifndef TYPES_H
#define TYPES_H

#ifdef __cplusplus
#include <cstdarg>
#include <cstddef>
#include <new>
#else
#include <stdarg.h>
#include <stddef.h>
#endif

#include <cw/compat.h>
#include <cw/helpers.h>
#include <cw/lang.h>

#include <macros.h>

typedef unsigned long long u64;
typedef signed long long s64;

typedef unsigned long u32;
typedef signed long s32;

typedef unsigned short u16;
typedef signed short s16;

typedef unsigned char u8;
typedef signed char s8;

typedef float f32;
typedef double f64;

typedef int UNKWORD;
typedef void UNKTYPE;

/* Guarded, because bte's data_types.h defines TRUE/FALSE as macros (1/0, the same values); with the
 * macros first, the unguarded enum would read `enum { 0, 1 };`. */
#if !defined(TRUE) && !defined(FALSE)
enum { FALSE, TRUE };
#endif
typedef int BOOL;

typedef void (*funcptr_t)(void);

/* The RVL SDK's other basic names (vu32, ATTRIBUTE_ALIGN, ...), which SDK files expect from any SDK header. */
#include <revolution/types.h>

#endif
