#ifndef C_MATH_H
#define C_MATH_H

#ifndef __MWERKS__ // some libraries are C
extern "C" {
#endif

double fn_7F628458(double x, double y); // fmod
double fn_7F6287B0(double x); // log
double pow(double x, double y);
double atan(double x);
double cos(double x);
double fn_7F629774(double x); // floor
double fn_7F6298D0(double x, int *exponent); // frexp
double fn_7F629988(double x, int exponent); // ldexp
double sin(double x);
double floor(double x); // the C runtime of main.dol has some of them again
double fmod(double x, double y);
double log(double x);
double log10(double x);

#ifndef __MWERKS__
}
#endif

#endif
