// The physics code is built without the MSL include path, so <types.h> is not available; these are the same
// typedefs as include/types.h and include/game/gtypes.h (a repeated typedef of the same type is legal C++).
#ifndef PHYSX_PX_TYPES_H
#define PHYSX_PX_TYPES_H

typedef unsigned long long u64;
typedef signed long long s64;
typedef unsigned long u32;
typedef unsigned int NxU32; // the SDK's own 32-bit type
typedef signed long s32;
typedef unsigned short u16;
typedef signed short s16;
typedef unsigned char u8;
typedef signed char s8;
typedef float f32;
typedef double f64;

// Nxf.h's limits as literals
#define NX_MAX_REAL 3.402823466e+38f
#define NX_MIN_REAL (-NX_MAX_REAL)

#ifndef offsetof
#define offsetof(type, member) ((unsigned long)&(((type*)0)->member))
#endif

#endif
