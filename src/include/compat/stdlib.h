#pragma once
#include <stddef.h>
#ifdef __cplusplus
extern "C" {
#endif
void  *malloc(size_t n);
void  *calloc(size_t count, size_t n);
void  *realloc(void *p, size_t n);
void   free(void *p);
int    posix_memalign(void **out, size_t align, size_t n);
void   abort(void) __attribute__((noreturn));
void   exit(int code) __attribute__((noreturn));
int    atexit(void (*fn)(void));
int    atoi(const char *s);
long   atol(const char *s);
double atof(const char *s);
long   strtol(const char *s, char **end, int base);
unsigned long strtoul(const char *s, char **end, int base);
double strtod(const char *s, char **end);
int    rand(void);
void   qsort(void *base, size_t n, size_t size, int (*cmp)(const void *, const void *));
#ifdef __cplusplus
}
#endif
