#ifndef STRING_H
#define STRING_H
#include <stddef.h>
#ifndef __MWERKS__
extern "C" {
#endif
void* memcpy(void* to, const void* from, size_t size);
void* memset(void* to, int value, size_t size);
int fn_80019A38(const char* a, const char* b); // strcmp
unsigned int strlen(const char *text);
int memcmp(const void *a, const void *b, unsigned int length);
void *memmove(void *to, const void *from, unsigned int length);
void *memchr(const void *memory, int value, unsigned int length);
int strncmp(const char *a, const char *b, unsigned int length);
char *strncpy(char *to, const char *from, unsigned int length);
#ifndef __MWERKS__
}
#endif
#endif
