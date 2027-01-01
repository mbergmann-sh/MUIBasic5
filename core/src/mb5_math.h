/*
 * MUIBasic5 - mathematical functions, the same on every processor.
 *
 * The libraries of the system are not used: they give other last digits with
 * and without FPU, and on a 68040 or 68060 they need emulated instructions.
 * Errors are less than one unit of the last place (tests/core/test_math.c).
 */
#ifndef MB5_MATH_H
#define MB5_MATH_H

double mb5_sqrt(double d);              /* d >= 0 */
double mb5_sin(double d);               /* these three up to 2^27 */
double mb5_cos(double d);
double mb5_tan(double d);
double mb5_atn(double d);
double mb5_exp(double d);               /* HUGE_VAL if it is too large, 0 if
                                           it is no normal number any more */
double mb5_log(double d);               /* d > 0 */
double mb5_pow(double a, double b);     /* a < 0 only with a whole b, a = 0 only
                                           with b >= 0 */

/* The quick way to a result that will be rounded to SINGLE; d as for the
 * functions above. Returns 0 if that one is needed after all. */
enum mb5_quick {
    MB5_QUICK_SIN, MB5_QUICK_COS, MB5_QUICK_TAN, MB5_QUICK_ATN, MB5_QUICK_EXP,
    MB5_QUICK_LOG, MB5_QUICK_SQRT
};
int mb5_quick(enum mb5_quick function, double d, double *result);

#endif
