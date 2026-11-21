#ifndef MSL_SETJMP_H
#define MSL_SETJMP_H
#ifdef __cplusplus
extern "C" {
#endif

typedef unsigned long jmp_buf[100]; /* 0x190 bytes */

int __setjmp(jmp_buf env);
void longjmp(jmp_buf env, int status);

#define setjmp(env) __setjmp(env)

#ifdef __cplusplus
}
#endif
#endif
