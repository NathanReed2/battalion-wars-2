// The C library declarations the PhysX units use, one each, with the parameter types of include/MSL and
// include/revolution/os/OSThread.h (size_t = unsigned long).
#ifndef PHYSX_PX_LIBC_H
#define PHYSX_PX_LIBC_H

#include "MSL/internal/va_list.h"
#include "physx/px_types.h"

struct OSThread;

extern "C" {
void* malloc(unsigned long);
void free(void*);
void* realloc(void*, unsigned long);
void* memcpy(void*, const void*, unsigned long);
void* memset(void*, int, unsigned long);
int vsnprintf(char*, unsigned long, const char*, va_list);
double acos(double);
double atan2(double, double);
double sqrt(double);
OSThread* OSGetCurrentThread(void);
f32 PxFastSqrt(f32); // IceContainer.cpp: the frsqrte square root
}

#endif
