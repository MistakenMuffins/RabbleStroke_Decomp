#ifndef NEWLIB_H
#define NEWLIB_H

// The inside of the C library in main.dol: newlib, by Cygnus Solutions and others. After newlib, written anew. Its license:
// licenses/newlib.txt

#include "ctype.h"
#include "stdarg.h"
#include "stdlib.h"

typedef struct __sFILE FILE; // a stream for stdio

#define _ATEXIT_SIZE 32

// Functions that wait for the end of the program (exit).
struct _atexit {
    _atexit *_next;
    int _ind; // how many there are in _fns
    void (*_fns[_ATEXIT_SIZE])();
};

// What the library keeps for a thread: the game has one of these.
struct _reent {
    int _errno;
    FILE *_stdin;
    FILE *_stdout;
    FILE *_stderr;
    int _inc; // for the names of temporary files
    char _emergency[25];
    int _current_category; // for setlocale()
    const char *_current_locale; // "C", or the name of one of three Japanese character sets
    int __sdidinit; // whether the streams are ready
    void (*__cleanup)(_reent *); // writes out and closes the files
    unsigned char unk_40[264]; // for numbers as texts, random numbers and dates
    _atexit *_atexit; // the newest part of the list
};

struct __sbuf {
    unsigned char *_base;
    int _size;
};

// A stream for stdio, or the text in memory that sprintf writes to.
struct __sFILE {
    unsigned char *_p; // where the next character goes
    int _r;
    int _w; // how much room is left
    short _flags; // __S...
    short _file; // its number: 1 is the standard output
    __sbuf _bf;
    int _lbfsize;
    void *_cookie;
    unsigned char unk_20[60];
    _reent *_data; // whose it is
};

// __sFILE::_flags
#define __SWR 0x0008 // it can be written to
#define __SSTR 0x0200 // it is no file but a text in memory

#define INT_MAX 0x7fffffff

// How numbers are written in a country.
struct lconv {
    const char *decimal_point;
    const char *thousands_sep;
    const char *grouping;
    const char *int_curr_symbol;
    const char *currency_symbol;
    const char *mon_decimal_point;
    const char *mon_thousands_sep;
    const char *mon_grouping;
    const char *positive_sign;
    const char *negative_sign;
    char int_frac_digits;
    char frac_digits;
    char p_cs_precedes;
    char p_sep_by_space;
    char n_cs_precedes;
    char n_sep_by_space;
    char p_sign_posn;
    char n_sign_posn;
};

extern "C" {

extern _reent *lbl_800A1348; // _impure_ptr
extern int lbl_800A1368; // __mb_cur_max: how many bytes a character can have
extern const lconv lbl_80043724; // the one of the locale "C"
extern const char lbl_80043870[]; // _ctype_: flags for each character, from -1 (the end of a file) on

const lconv *_localeconv_r(_reent *reent);
const lconv *localeconv();
int fn_8001A1C0(FILE *file, const char *format, va_list arguments); // vfprintf
void exit(int status) __attribute__((noreturn));
void _exit(int status) __attribute__((noreturn));
int _mbtowc_r(_reent *reent, int *wide, const char *text, unsigned int length, int *state);

}

// Flags in _ctype_
enum {
    CTYPE_UPPER = 1,
    CTYPE_LOWER = 2,
};

// The string functions work on whole words of 4 bytes where they can.
#define WORD_SIZE (sizeof(long))
#define IS_UNALIGNED(address) ((long)(address) & (WORD_SIZE - 1))
#define ARE_UNALIGNED(a, b) (((long)(a) | (long)(b)) & (WORD_SIZE - 1))
#define IS_TOO_SMALL(length) ((length) < WORD_SIZE)
#define HAS_ZERO_BYTE(word) (((word) - 0x01010101) & ~(word) & 0x80808080) // not zero if one of the 4 bytes is 0

#endif
