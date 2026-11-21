#ifndef MSL_STDLIB_H
#define MSL_STDLIB_H
#include <stddef.h>
#include <internal/mbstring.h>
#include <internal/rand.h>
#include <internal/strtold.h>
#include <arith.h>
#ifdef __cplusplus
extern "C" {
#endif

void free(void*);
void abort(void);
int atoi(const char*);
double strtod(const char*, char**);
/* for the C imports (DWC, GameSpy); hidden from C++, where each declaration would renumber the Lua units' @N literals */
#ifndef __cplusplus
void* malloc(size_t);
void* calloc(size_t, size_t);
void* realloc(void*, size_t);
unsigned long strtoul(const char* nptr, char** endptr, int base);
#endif

/* CodeWarrior lowers abs/labs to inline intrinsics; C only, C++ code calls abs. */
#ifndef __cplusplus
#ifndef abs
#define abs(x) __abs(x)
#endif
#ifndef labs
#define labs(x) __labs(x)
#endif
#endif

#ifdef __cplusplus
}
#endif
#endif
