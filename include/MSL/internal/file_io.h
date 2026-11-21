#ifndef MSL_FILE_IO_H
#define MSL_FILE_IO_H
#include <internal/file_struct.h>
#ifdef __cplusplus
extern "C" {
#endif

int fclose(FILE*);
int fflush(FILE*);
int __msl_strnicmp(const char*, const char*, int);

#ifdef __cplusplus
}
#endif
#endif
