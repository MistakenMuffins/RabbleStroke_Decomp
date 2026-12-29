#ifndef STDLIB_H
#define STDLIB_H
#include <stddef.h>
#include "stdarg.h"
#ifndef __MWERKS__
extern "C" {
#endif
void* malloc(size_t size);
void* calloc(size_t count, size_t size);
void free(void* memory);
void qsort(void *base, unsigned int count, unsigned int size, int (*compare)(const void *, const void *));
int sprintf(char *result, const char *format, ...);
int vsprintf(char *result, const char *format, va_list arguments);
int RS_gsysStrncmp(const char *a, const char *b, int length); // strncmp: 0 if they are the same
int vprintf(const char *format, va_list arguments);
#ifndef __MWERKS__
}
#endif
#endif
