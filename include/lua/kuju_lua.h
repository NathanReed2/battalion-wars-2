extern void kassert(bool c);
#define lua_assert(c) kassert(c)
extern void *kRealloc(void *b, unsigned long os, unsigned long s);
extern void kFree(void *b, unsigned long os);
#define l_realloc(b,os,s) kRealloc(b,os,s)
#define l_free(b,os) kFree(b,os)
#pragma readonly_strings on
#include "msl_missing.h"
