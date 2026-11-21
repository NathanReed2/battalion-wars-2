#line 1
#ifndef MSL_MATH_H
#define MSL_MATH_H
#include <types.h>

#include <internal/float.h>
#include <internal/math_api.h>
#include <internal/math_double.h>
#include <internal/math_ppc.h>
#include <internal/math_sun.h>
#ifdef __cplusplus
extern "C" {
#endif

#ifdef __MWERKS__
#define fabs(x) __fabs(x)
#endif

/* fabsl. */
inline long double fabsl(long double x) {
    return __fabs((double)x);
}

/* NAN, HUGE_VAL, INFINITY, HUGE_VALF. __float_nan/__float_huge/__double_huge are internal/float.h's arrays. */
#define NAN (*(float*)__float_nan)
#define HUGE_VALF (*(float*)__float_huge)
#define HUGE_VAL (*(double*)__double_huge)
#define INFINITY (*(float*)__float_huge)

/* Declarations and macros of <cmath>. __float_max/__float_epsilon are declared like internal/float.h's arrays;
 * only their addresses are used. */
double atan(double);
double pow(double, double);
double log(double);
double log10(double);
double __ieee754_acos(double);
double __ieee754_fmod(double, double);
double __ieee754_log(double);
double __ieee754_log10(double);
double __ieee754_pow(double, double);
double __ieee754_sqrt(double);
double __ieee754_atan2(double, double);
double __ieee754_asin(double);
double __kernel_sin(double, double, int);
double __kernel_cos(double, double);
double __kernel_tan(double, double, int);
int __ieee754_rem_pio2(double, double*);
extern unsigned long __float_max[];
extern unsigned long __float_epsilon[];
#define FLT_MAX (*(float*)__float_max)
#define FP_SNAN 0
#define FP_QNAN 1
#ifndef __HI
#define __HI(x) *(int*)&x
#define __LO(x) *(1 + (int*)&x)
#define __HIp(x) *(int*)x
#define __LOp(x) *(1 + (int*)x)
#endif

#define FP_NAN 1
#define FP_INFINITE 2
#define FP_ZERO 3
#define FP_NORMAL 4
#define FP_SUBNORMAL 5

#define M_PI 3.141592653589793f
#define M_SQRT3 1.73205f

#define FLT_EPSILON 1.19209289550781e-7f

#define fpclassify(x)                                                          \
    (sizeof(x) == sizeof(float)                                                \
         ? __fpclassifyf(x)                                                    \
         : (sizeof(x) == sizeof(double) ? __fpclassifyd(x) : __fpclassify(x)))

#define isfinite(x) (fpclassify(x) > FP_INFINITE)
#define isinfinite(x) (fpclassify(x) == FP_INFINITE)
#define isnan(x) (fpclassify(x) == FP_NAN)
#define isnormal(x) (fpclassify(x) == FP_NORMAL)

#ifdef __cplusplus
}
#endif
#endif
