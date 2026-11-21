#ifndef MSL_STDARG_H
#define MSL_STDARG_H
#include <internal/va_list.h>
#ifdef __cplusplus
extern "C" {
#endif

typedef enum _va_arg_type {
    arg_ARGPOINTER,
    arg_WORD,
    arg_DOUBLEWORD,
    arg_ARGREAL
} _va_arg_type;

void* __va_arg(va_list argp, int type);

#define va_start(ap, fmt) ((void)fmt, __builtin_va_info(&ap))
#define va_arg(ap, t) (*((t*)__va_arg(ap, _var_arg_typeof(t))))
#define va_end(ap) ((void)0)

#ifdef __cplusplus
}
#endif
#endif
