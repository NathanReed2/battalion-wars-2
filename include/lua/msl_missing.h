#ifndef LUA_MSL_MISSING_H
#define LUA_MSL_MISSING_H
#include <ctype.h>
#include <stddef.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#ifdef __cplusplus
extern "C" {
#endif

/* <ctype.h>: MSL writes the classification functions as inline functions over _current_locale, with the range test
 * (c < 0 || c >= 0x100) in front (include/MSL/ctype.h has isalpha, isdigit, isspace, isupper, isxdigit, toupper, tolower in
 * exactly this form). */
MSL_INLINE int isalnum(int c) {
    return ((c < 0) || (c >= 0x100)) ? 0 : (int)(_current_locale.ctype_cmpt_ptr->ctype_map_ptr[c] & ctype_alnum);
}

MSL_INLINE int iscntrl(int c) {
    return ((c < 0) || (c >= 0x100)) ? 0 : (int)(_current_locale.ctype_cmpt_ptr->ctype_map_ptr[c] & ctype_cntrl);
}

MSL_INLINE int isprint(int c) {
    return ((c < 0) || (c >= 0x100)) ? 0 : (int)(_current_locale.ctype_cmpt_ptr->ctype_map_ptr[c] & ctype_print);
}

/* <stdlib.h> */
#define EXIT_SUCCESS 0
#define EXIT_FAILURE 1
void exit(int);

/* <string.h> */
size_t strcspn(const char*, const char*);
char* strerror(int);

/* <stdio.h> */
#define BUFSIZ 512
#define EOF (-1)
FILE* fopen(const char*, const char*);
int ferror(FILE*);
int feof(FILE*);
int getc(FILE*);
int ungetc(int, FILE*);
size_t fread(void*, size_t, size_t, FILE*);

#ifdef __cplusplus
}
#endif
#endif
