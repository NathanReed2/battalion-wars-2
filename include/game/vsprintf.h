// What the game code needs of <stdarg.h> / <stdio.h>: the game build has no MSL include path,
// so the one MSL header with no dependencies is used and the rest is declared here.
#ifndef GAME_VSPRINTF_H
#define GAME_VSPRINTF_H

#include "MSL/internal/va_list.h"

#define va_start(ap, fmt) ((void)fmt, __builtin_va_info(&ap))
#define va_end(ap) ((void)0)

extern "C" int vsprintf(char*, const char*, va_list);

#endif
