#ifndef COMMON_H
#define COMMON_H

typedef unsigned char u8;
typedef signed char s8;
typedef unsigned short u16;
typedef short s16;

#ifdef __MWERKS__ // For the libraries that are C. u32 is a long there.
typedef unsigned long u32;
typedef long s32;
#define EXTERN_C extern
#else
typedef unsigned int u32;
typedef int s32;
#define EXTERN_C extern "C"
#endif

EXTERN_C u32 OSGetTick(); // the clock, see console.h
EXTERN_C long long OSGetTime(); // the same since the year 2000
EXTERN_C float cosf(float angle);
EXTERN_C void fn_8001FFE8(void); // waits until all writes are done

// A time as a date
typedef struct OSCalendarTime {
    int unk_0[2];
    int hour;
    int unk_c[7];
} OSCalendarTime;
EXTERN_C void OSTicksToCalendarTime(long long ticks, OSCalendarTime *calendar);

struct Color {
    u8 r;
    u8 g;
    u8 b;
    u8 a;
};

#ifndef __MWERKS__ // the libraries that are C have no use for it
// Sets the four parts of a color.
inline void RS_setColor(Color &color, u8 r, u8 g, u8 b, u8 a)
{
    color.r = r;
    color.g = g;
    color.b = b;
    color.a = a;
}
#endif

// The first one is chosen when both are equal.
#define MIN(a, b) ((a) <= (b) ? (a) : (b))
#define MAX(a, b) ((a) >= (b) ? (a) : (b))
#define CLAMP(value, low, high) ((value) < (low) ? (low) : (value) > (high) ? (high) : (value))

#define QUOTE(name) #name
#define TEXT(name) QUOTE(name)
// Links a function under another name.
#define NAMED(name) __asm__(QUOTE(name))

// Tests a condition and does nothing with the result.
#define CHECK(condition) \
    if (!(condition))    \
    ;

#endif
