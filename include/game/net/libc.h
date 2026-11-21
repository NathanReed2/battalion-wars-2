// The libc calls of the network game code; labs.
#ifndef GAME_NET_LIBC_H
#define GAME_NET_LIBC_H

extern "C" {
void* memcpy(void* dst, const void* src, unsigned long n);
void* memset(void* dst, int c, unsigned long n);
int memcmp(const void* a, const void* b, unsigned long n);
char* strcpy(char* dst, const char* src);
char* strncpy(char* dst, const char* src, unsigned long n);
char* strrchr(const char*, int);
int strcmp(const char* a, const char* b);
unsigned long strlen(const char* s);
long labs(long value);
}

#endif
