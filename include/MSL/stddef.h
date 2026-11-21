#ifndef MSL_STDDEF_H
#define MSL_STDDEF_H
#include <internal/__internal/__NULL.h>
#include <internal/__internal/__size_t.h>
#include <internal/wchar_t.h>
#ifdef __cplusplus
extern "C" {
#endif

#define offsetof(type, member) ((size_t) & (((type*)0)->member))

typedef signed long intptr_t;
typedef unsigned long uintptr_t;
typedef intptr_t ptrdiff_t;

#ifdef __cplusplus
}
#endif
#endif
