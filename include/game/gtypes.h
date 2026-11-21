// Basic types for the game code (src/game): the same typedefs as include/types.h (a repeated typedef of the same type is legal C++).
#ifndef GAME_GTYPES_H
#define GAME_GTYPES_H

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

// <stddef.h> is not always on the include path: the same definitions as include/MSL/stddef.h, so both may be seen.
typedef unsigned long size_t;
#ifndef offsetof
#define offsetof(type, member) ((size_t) & (((type*)0)->member))
#endif

// The SDK's revolution/OS/OSFastCast.h defines nine static functions that would be emitted into every file including
// <revolution/OS.h>; the game has them inline in game/fastcast.h (its only users).
#define RVL_SDK_OS_FAST_CAST_H

#endif
