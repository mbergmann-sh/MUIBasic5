/*
 * Accuracy of core/src/mb5_math.c, against long double of the C library. Needs
 * a computer whose long double has more bits than double (x86).
 */
#include <float.h>
#include <math.h>
#include <stdint.h>
#include <stdio.h>
#include <string.h>
#include "../../core/src/mb5_math.h"

static int failed;
static uint64_t seed = 88172645463325252ULL;

static uint64_t next(void)
{
    seed ^= seed << 13;
    seed ^= seed >> 7;
    seed ^= seed << 17;
    return seed;
}

static double between(double a, double b)
{
    return a + (b - a) * ((double)(next() >> 11) / 9007199254740992.0);
}

/* any size, from 2^low to 2^high */
static double any(int low, int high)
{
    return ldexp(between(1, 2), low + (int)(next() % (uint64_t)(high - low)));
}

/* error in units of the last place */
static double error(double got, long double want)
{
    double near = fabs((double)want);
    double unit = nextafter(near, HUGE_VAL) - near;

    if (isinf(got) && isinf((double)want))
        return 0;
    if (near < DBL_MIN)
        return fabs(got) <= DBL_MIN ? 0 : 1e9;
    return (double)(fabsl(got - want) / unit);
}

static void report(const char *name, double worst, double at, double at2, double limit)
{
    printf("%-22s worst error %.3f at %.17g %.17g%s\n", name, worst, at, at2,
           worst < limit ? "" : "  TOO LARGE");
    if (!(worst < limit))
        failed++;
}

#define MANY 400000

#define CHECK(name, mine, other, argument, limit) do {                      \
        double worst = 0, at = 0, x, e;                                     \
        long i;                                                             \
        for (i = 0; i < MANY; i++) {                                        \
            x = (argument);                                                 \
            e = error(mine(x), other((long double)x));                      \
            if (!(e <= worst)) {                                            \
                worst = e;                                                  \
                at = x;                                                     \
            }                                                               \
        }                                                                   \
        report(name, worst, at, 0, limit);                                  \
    } while (0)

static void powers(const char *name, double low, double high, double most, int whole)
{
    double worst = 0, at = 0, at2 = 0, a, b, e;
    long i;

    for (i = 0; i < MANY; i++) {
        a = between(low, high);
        b = between(-most, most);
        if (whole) {
            a = floor(a);
            b = floor(b);
        }
        if (!a || (a < 0 && b != floor(b)))
            continue;
        e = error(mb5_pow(a, b), powl(a, b));
        if (!(e <= worst)) {
            worst = e;
            at = a;
            at2 = b;
        }
    }
    report(name, worst, at, at2, 1);
}

static void same(const char *name, double got, double want)
{
    if (memcmp(&got, &want, sizeof got)) {
        printf("%s: %.17g instead of %.17g\n", name, got, want);
        failed++;
    }
}

/* The quick way may give up, but not give another SINGLE. */
static void quick(void)
{
    static const struct {
        const char *name;
        enum mb5_quick function;
        double (*full)(double);
        int from, to, negative;
    } test[] = {
        {"quick sin", MB5_QUICK_SIN, mb5_sin, -20, 14, 1},
        {"quick cos", MB5_QUICK_COS, mb5_cos, -20, 14, 1},
        {"quick tan", MB5_QUICK_TAN, mb5_tan, -20, 13, 1},
        {"quick atn", MB5_QUICK_ATN, mb5_atn, -30, 50, 1},
        {"quick exp", MB5_QUICK_EXP, mb5_exp, -30, 6, 1},
        {"quick log", MB5_QUICK_LOG, mb5_log, -50, 50, 0},
        {"quick sqrt", MB5_QUICK_SQRT, mb5_sqrt, -55, 55, 0}
    };
    unsigned i;
    long n, gave_up, wrong;
    float x;
    double r;

    for (i = 0; i < sizeof test / sizeof *test; i++) {
        gave_up = wrong = 0;
        for (n = 0; n < 1000000; n++) {
            x = (float)any(test[i].from, test[i].to);
            if (test[i].negative && n & 1)
                x = -x;
            if (!test[i].negative)
                x = fabsf(x);
            if (test[i].function == MB5_QUICK_LOG && n & 1)
                x = (float)between(.9, 1.1);
            if (!mb5_quick(test[i].function, x, &r))
                gave_up++;
            else if ((float)r != (float)test[i].full(x))
                wrong++;
        }
        printf("%-22s %ld of %ld gave up, %ld wrong\n", test[i].name, gave_up, n, wrong);
        failed += wrong != 0 || gave_up > n / 20;
    }
}

int main(void)
{
    double p;
    int i, k;

    CHECK("sqrt", mb5_sqrt, sqrtl, any(-1020, 1020), .501);
    CHECK("sin, small", mb5_sin, sinl, between(-4, 4), 1);
    CHECK("sin, whole numbers", mb5_sin, sinl, (double)(next() >> 40), 1);
    CHECK("sin", mb5_sin, sinl, between(-134217728, 134217728), 1);
    CHECK("sin, tiny", mb5_sin, sinl, any(-500, 0), 1);
    CHECK("cos, small", mb5_cos, cosl, between(-4, 4), 1);
    CHECK("cos", mb5_cos, cosl, between(-134217728, 134217728), 1);
    CHECK("tan, small", mb5_tan, tanl, between(-4, 4), 1);
    CHECK("tan", mb5_tan, tanl, between(-67108864, 67108864), 1);
    CHECK("atn, small", mb5_atn, atanl, between(-2, 2), 1);
    CHECK("atn", mb5_atn, atanl, any(-500, 500), 1);
    CHECK("exp, small", mb5_exp, expl, between(-1, 1), 1);
    CHECK("exp", mb5_exp, expl, between(-708, 709.7), 1);
    CHECK("log, near 1", mb5_log, logl, between(.5, 2), 1);
    CHECK("log", mb5_log, logl, any(-1070, 1020), 1);
    powers("power", 0, 100, 150, 0);
    powers("power, near 1", .9, 1.1, 5000, 0);
    powers("power, whole numbers", -50, 50, 40, 1);

    quick();

    /* whole powers of whole numbers are exact as long as they fit */
    for (i = 2; i <= 30; i++)
        for (k = 1, p = i; p < 9007199254740992.0; k++, p *= i)
            same("whole power", mb5_pow(i, k), p);
    for (i = 1; i < 30000; i++)
        same("square root", mb5_sqrt((double)i * i), i);
    same("exp(0)", mb5_exp(0), 1);
    same("log(1)", mb5_log(1), 0);
    same("atn(1)", mb5_atn(1), 0.7853981633974483);
    same("2 ^ 1023", mb5_pow(2, 1023), ldexp(1, 1023));
    same("2 ^ 1024", mb5_pow(2, 1024), HUGE_VAL);
    same("2 ^ -1022", mb5_pow(2, -1022), DBL_MIN);
    same("(-2) ^ 3", mb5_pow(-2, 3), -8);
    same("(-2) ^ -2", mb5_pow(-2, -2), .25);
    same("exp(710)", mb5_exp(710), HUGE_VAL);
    same("exp(-800)", mb5_exp(-800), 0);
    same("sqrt(0)", mb5_sqrt(0), 0);
    printf("mathematics: %d failed\n", failed);
    return failed != 0;
}
