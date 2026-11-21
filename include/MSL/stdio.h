#ifndef MSL_STDIO_H
#define MSL_STDIO_H
/* Longest file name the library can open (C89 4.9.1). */
#define FILENAME_MAX 256
#include <stdarg.h>
#include <stddef.h>
#include <string.h>
#include <internal/file_struct.h>
#include <internal/FILE_POS.h>
#include <internal/file_io.h>
#include <internal/printf.h>
#include <internal/scanf.h>
#include <internal/wchar_io.h>
#ifdef __cplusplus
extern "C" {
#endif

int fprintf(FILE* stream, const char* format, ...);
int printf(const char* format, ...);

#ifdef __cplusplus
}
#endif
#endif
