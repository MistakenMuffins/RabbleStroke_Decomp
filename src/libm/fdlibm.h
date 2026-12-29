#ifndef FDLIBM_H
#define FDLIBM_H

// The inside of the C runtime's mathematics: fdlibm, which Sun Microsystems gives to everyone for free, with the versions for float that newlib added.
// Files, constants and local names are called as in the published library; the sources here were
// written from the game's code. The functions for the outside are in c_math.h.
// The notice of the published library:
//
// Copyright (C) 1993 by Sun Microsystems, Inc. All rights reserved.
// Developed at SunPro, a Sun Microsystems, Inc. business.
// Permission to use, copy, modify, and distribute this software is freely granted, provided that this notice is preserved.

#include "common.h"
#include "c_math.h"

typedef union ieee_double_shape_type {
    double value;
    struct {
        u32 msw;
        u32 lsw;
    } parts;
} ieee_double_shape_type;

typedef union ieee_float_shape_type {
    float value;
    u32 word;
} ieee_float_shape_type;

// Both halves of a double as whole numbers: sign, exponent (11 bits) and the first 20 bits of the fraction, then the other 32.
#define EXTRACT_WORDS(high, low, d) \
    do { \
        ieee_double_shape_type ew_u; \
        ew_u.value = (d); \
        (high) = ew_u.parts.msw; \
        (low) = ew_u.parts.lsw; \
    } while (0)

#define GET_HIGH_WORD(high, d) \
    do { \
        ieee_double_shape_type gh_u; \
        gh_u.value = (d); \
        (high) = gh_u.parts.msw; \
    } while (0)

#define GET_LOW_WORD(low, d) \
    do { \
        ieee_double_shape_type gl_u; \
        gl_u.value = (d); \
        (low) = gl_u.parts.lsw; \
    } while (0)

#define INSERT_WORDS(d, high, low) \
    do { \
        ieee_double_shape_type iw_u; \
        iw_u.parts.msw = (high); \
        iw_u.parts.lsw = (low); \
        (d) = iw_u.value; \
    } while (0)

#define SET_HIGH_WORD(d, high) \
    do { \
        ieee_double_shape_type sh_u; \
        sh_u.value = (d); \
        sh_u.parts.msw = (high); \
        (d) = sh_u.value; \
    } while (0)

#define SET_LOW_WORD(d, low) \
    do { \
        ieee_double_shape_type sl_u; \
        sl_u.value = (d); \
        sl_u.parts.lsw = (low); \
        (d) = sl_u.value; \
    } while (0)

// The same for a float: sign, exponent (8 bits), fraction (23 bits)
#define GET_FLOAT_WORD(word_, d) \
    do { \
        ieee_float_shape_type gf_u; \
        gf_u.value = (d); \
        (word_) = gf_u.word; \
    } while (0)

#define SET_FLOAT_WORD(d, word_) \
    do { \
        ieee_float_shape_type sf_u; \
        sf_u.word = (word_); \
        (d) = sf_u.value; \
    } while (0)

extern "C" {

double fn_7F629210(double x); // __ieee754_sqrt
double fn_7F629738(double x); // fabs
float fn_7F62A690(float x); // __ieee754_sqrtf
float fn_7F62AA74(float x); // fabsf
float fn_7F62CD1C(float x); // floorf
int fn_7F62ABF4(double x); // finite
double fn_7F62AC18(double x, int n); // scalbn: x * 2^n
float fn_7F62AD6C(float x, int n); // scalbnf
double fn_7F62AF8C(double x, double y); // __kernel_cos: y is the end of x, the bits that x has no room for
double fn_7F62B080(double x, double y, int iy); // __kernel_sin: iy says whether there is a y
int fn_7F62B12C(double x, double *y); // __ieee754_rem_pio2
float fn_7F62B490(float x, float y); // __kernel_cosf
float fn_7F62B57C(float x, float y, int iy); // __kernel_sinf
float fn_7F62B628(float x, float y, int iy); // __kernel_tanf
int fn_7F62B83C(float x, float *y); // __ieee754_rem_pio2f
double fn_7F62BB8C(double x, double y); // copysign
float fn_7F62BBDC(float x, float y); // copysignf
int fn_7F62BC10(double *x, double *y, int e0, int nx, int prec, const int *ipio2); // __kernel_rem_pio2
int fn_7F62C498(float *x, float *y, int e0, int nx, int prec, const int *ipio2); // __kernel_rem_pio2f

int *fn_800196CC(); // __errno

}

#endif
