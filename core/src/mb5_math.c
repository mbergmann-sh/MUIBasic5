/*
 * MUIBasic5 - mathematical functions. See mb5_math.h.
 *
 * Only + - * / on DOUBLE and whole numbers, so that the results are the same
 * to the last bit on every processor that rounds to DOUBLE, with or without
 * FPU. Where the last digit depends on it, numbers are kept as the sum of two
 * (struct two): about 106 bits.
 */
#include <math.h>
#include <stdint.h>
#include <string.h>
#include "mb5_math.h"

struct two { double h, l; };

static uint64_t bits_of(double d)
{
    uint64_t b;

    memcpy(&b, &d, sizeof b);
    return b;
}

static double from_bits(uint64_t b)
{
    double d;

    memcpy(&d, &b, sizeof d);
    return d;
}

/* 2^n for a normal number */
static double power_of_2(int n)
{
    return from_bits((uint64_t)(n + 1023) << 52);
}

/* d = result * 2^n with 1 <= result < 2; d is positive. */
static double take_apart(double d, int *n)
{
    uint64_t b = bits_of(d);
    int add = 0;

    if (b >> 52 == 0) {                          /* smaller than normal */
        b = bits_of(d * 18014398509481984.0);    /* 2^54 */
        add = -54;
    }
    *n = (int)(b >> 52) - 1023 + add;
    return from_bits((b & 0xFFFFFFFFFFFFFULL) | 1023ULL << 52);
}

static int32_t nearest(double d)
{
    return (int32_t)(d < 0 ? d - .5 : d + .5);
}

/* ----------------------------------------------- sums of two numbers --- */

static struct two sum(double a, double b)
{
    struct two r;
    double part;

    r.h = a + b;
    part = r.h - a;
    r.l = (a - (r.h - part)) + (b - part);
    return r;
}

/* The same if a is not smaller than b. */
static struct two quick_sum(double a, double b)
{
    struct two r;

    r.h = a + b;
    r.l = b - (r.h - a);
    return r;
}

static struct two product(double a, double b)
{
    const double split = 134217729.0;            /* 2^27 + 1 */
    struct two r;
    double c, ah, al, bh, bl;

    c = split * a;
    ah = c - (c - a);
    al = a - ah;
    c = split * b;
    bh = c - (c - b);
    bl = b - bh;
    r.h = a * b;
    r.l = ((ah * bh - r.h) + ah * bl + al * bh) + al * bl;
    return r;
}

static struct two add(struct two a, struct two b)
{
    struct two s = sum(a.h, b.h), t = sum(a.l, b.l);

    s = quick_sum(s.h, s.l + t.h);
    return quick_sum(s.h, s.l + t.l);
}

static struct two multiply(struct two a, struct two b)
{
    struct two r = product(a.h, b.h);

    return quick_sum(r.h, r.l + (a.h * b.l + a.l * b.h));
}

static struct two divide(struct two a, struct two b)
{
    double q = a.h / b.h;
    struct two r = product(q, b.h);

    /* what is left, divided once more */
    return quick_sum(q, ((((a.h - r.h) - r.l) + a.l) - q * b.l) / b.h);
}

/* ------------------------------------------------------- square root --- */

double mb5_sqrt(double d)
{
    double m, y;
    struct two r;
    int n, i;

    if (!(d > 0))
        return 0;
    m = take_apart(d, &n);
    if (n & 1) {
        m *= 2;
        n--;
    }
    y = .5 + m * .5;                             /* 1 <= m < 4 */
    for (i = 0; i < 5; i++)
        y = (y + m / y) * .5;
    r = product(y, y);
    y += ((m - r.h) - r.l) / (2 * y);
    return y * power_of_2(n / 2);
}

/* ------------------------------------------------ sine, cosine, tangent --- */

/* d without quarters of a circle: the rest, -pi/4 to pi/4. Returns their
 * number. Good up to 2^27: the first parts of pi/2 have 25 bits, so that the
 * products are exact. */
static int32_t reduce(double d, struct two *rest)
{
    static const struct two small = {1.5893254712295857e-08, 6.123233932053594e-17};
    int32_t n = nearest(d * .6366197723675814);
    struct two r;

    r = sum(d - n * 1.5707963109016418, -(n * small.h));
    r = add(r, sum(-(n * small.l), -(n * 6.36831716351095e-25)));
    *rest = r;
    return n;
}

static struct two sine(struct two x)
{
    double z = x.h * x.h, p;

    p = -1.0 / 1307674368000.0 + z * (1.0 / 355687428096000.0);
    p = 1.0 / 6227020800.0 + z * p;
    p = -1.0 / 39916800.0 + z * p;
    p = 1.0 / 362880.0 + z * p;
    p = -1.0 / 5040.0 + z * p;
    p = 1.0 / 120.0 + z * p;
    p = -1.0 / 6.0 + z * p;
    return quick_sum(x.h, x.h * z * p + x.l * (1 - .5 * z));
}

static struct two cosine(struct two x)
{
    struct two z = product(x.h, x.h), r;
    double p;

    p = 1.0 / 20922789888000.0 - z.h * (1.0 / 6402373705728000.0);
    p = -1.0 / 87178291200.0 + z.h * p;
    p = 1.0 / 479001600.0 + z.h * p;
    p = -1.0 / 3628800.0 + z.h * p;
    p = 1.0 / 40320.0 + z.h * p;
    p = -1.0 / 720.0 + z.h * p;
    p = 1.0 / 24.0 + z.h * p;
    r = quick_sum(1, -.5 * z.h);
    return quick_sum(r.h, r.l + (z.h * z.h * p - .5 * z.l - x.h * x.l));
}

double mb5_sin(double d)
{
    struct two x, r;
    int32_t n = reduce(d, &x);

    if (!d)
        return d;
    r = n & 1 ? cosine(x) : sine(x);
    return n & 2 ? -r.h : r.h;
}

double mb5_cos(double d)
{
    struct two x, r;
    int32_t n = reduce(d, &x) + 1;

    r = n & 1 ? cosine(x) : sine(x);
    return n & 2 ? -r.h : r.h;
}

double mb5_tan(double d)
{
    struct two x;
    int32_t n = reduce(d, &x);

    if (!d)
        return d;
    return n & 1 ? -divide(cosine(x), sine(x)).h : divide(sine(x), cosine(x)).h;
}

/* -------------------------------------------------------- arctangent --- */

double mb5_atn(double d)
{
    /* of 0/8 to 8/8; the last one is pi/4 */
    static const struct two known[] = {
        {0, 0},
        {0.12435499454676144, -3.1253241424539383e-18},
        {0.24497866312686414, 1.0698755618734451e-17},
        {0.35877067027057225, -2.4623815582638635e-17},
        {0.4636476090008061, 2.2698777452961687e-17},
        {0.5585993153435624, -5.4556305485916264e-18},
        {0.6435011087932844, 1.5834785051444286e-17},
        {0.7188299996216245, -2.1478388444456983e-17},
        {0.7853981633974483, 3.061616997868383e-17}
    };
    static const struct two half_pi = {1.5707963267948966, 6.123233995736766e-17};
    struct two x, t, r, one;
    double c, z, p;
    int i;

    if (!d)
        return d;
    x.h = d < 0 ? -d : d;
    x.l = 0;
    one.h = 1;
    one.l = 0;
    if (x.h > 1e17)
        return d < 0 ? -half_pi.h : half_pi.h;
    if (x.h > 1)
        x = divide(one, x);
    /* atn(x) = atn(c) + atn((x - c) / (1 + x * c)) */
    i = (int)nearest(x.h * 8);
    t = x;
    if (i) {
        c = i * .125;
        t = divide(sum(x.h - c, x.l), add(one, product(x.h, c)));
    }
    z = t.h * t.h;
    p = -1.0 / 15 + z * (1.0 / 17);
    p = 1.0 / 13 + z * p;
    p = -1.0 / 11 + z * p;
    p = 1.0 / 9 + z * p;
    p = -1.0 / 7 + z * p;
    p = 1.0 / 5 + z * p;
    p = -1.0 / 3 + z * p;
    r = add(known[i], quick_sum(t.h, t.l + t.h * z * p));
    if (d > 1 || d < -1) {
        r.h = -r.h;
        r.l = -r.l;
        r = add(half_pi, r);
    }
    return d < 0 ? -r.h : r.h;
}

/* ------------------------------------------- exponential and logarithm --- */

static double exponential(struct two x)
{
    struct two r, s;
    double p, y;
    int32_t n;

    if (x.h > 709.79)
        return HUGE_VAL;
    if (x.h < -708.4)
        return 0;
    n = nearest(x.h * 1.4426950408889634);       /* 1 / ln 2 */
    r = sum(x.h - n * 0.6931471806019545, n * 4.2009150726810846e-11 + x.l);
    p = 1.0 / 87178291200.0 + r.h * (1.0 / 1307674368000.0);
    p = 1.0 / 6227020800.0 + r.h * p;
    p = 1.0 / 479001600.0 + r.h * p;
    p = 1.0 / 39916800.0 + r.h * p;
    p = 1.0 / 3628800.0 + r.h * p;
    p = 1.0 / 362880.0 + r.h * p;
    p = 1.0 / 40320.0 + r.h * p;
    p = 1.0 / 5040.0 + r.h * p;
    p = 1.0 / 720.0 + r.h * p;
    p = 1.0 / 120.0 + r.h * p;
    p = 1.0 / 24.0 + r.h * p;
    p = 1.0 / 6.0 + r.h * p;
    s = quick_sum(1, r.h);
    y = s.h + (s.l + (r.l + r.h * r.h * (.5 + r.h * p)));
    if (n > 1023)
        return y * 2 * power_of_2(n - 1);
    if (n < -1022)
        return 0;
    return y * power_of_2(n);
}

double mb5_exp(double d)
{
    struct two x;

    x.h = d;
    x.l = 0;
    return exponential(x);
}

static struct two logarithm(double d)
{
    static const struct two third = {1.0 / 3, 1.850371707708594e-17};
    static const struct two ln2 = {0.6931471805599453, 2.3190468138462996e-17};
    struct two s, z, r, k;
    double m, p;
    int n;

    m = take_apart(d, &n);
    if (m > 1.4142135623730951) {
        m *= .5;
        n++;
    }
    /* ln(m) = 2 (s + s^3/3 + s^5/5 ...) with s = (m - 1) / (m + 1) */
    s.h = m - 1;
    s.l = 0;
    s = divide(s, sum(m, 1));
    z = multiply(s, s);
    p = 1.0 / 21 + z.h * (1.0 / 23);
    p = 1.0 / 19 + z.h * p;
    p = 1.0 / 17 + z.h * p;
    p = 1.0 / 15 + z.h * p;
    p = 1.0 / 13 + z.h * p;
    p = 1.0 / 11 + z.h * p;
    p = 1.0 / 9 + z.h * p;
    p = 1.0 / 7 + z.h * p;
    p = 1.0 / 5 + z.h * p;
    r = multiply(z, add(third, product(z.h, p)));
    r = add(s, multiply(s, r));
    r.h *= 2;
    r.l *= 2;
    if (!n)
        return r;
    k.h = n;
    k.l = 0;
    return add(multiply(k, ln2), r);
}

double mb5_log(double d)
{
    return logarithm(d).h;
}

double mb5_pow(double a, double b)
{
    struct two r, x;
    double y;
    int odd;

    if (!b || a == 1)
        return 1;
    if (!a)
        return 0;
    /* all numbers from 2^53 on are even */
    odd = a < 0 && fabs(b) < 9007199254740992.0 && fmod(b, 2) != 0;
    r = logarithm(a < 0 ? -a : a);
    y = r.h * b;
    if (y > 800)
        y = HUGE_VAL;
    else if (y < -800)
        y = 0;
    else {
        x = product(r.h, b);
        x = quick_sum(x.h, x.l + r.l * b);
        y = exponential(x);
    }
    return odd ? -y : y;
}

/* ---------------------------------------------- results for SINGLE --- */

/* The same series with fewer steps: errors below 2^-38. If the result is so
 * near to the middle between two SINGLE numbers that this matters, the caller
 * has to take the long way. So the results are the same. */
static int certain(double d)
{
    int32_t rest = (int32_t)(bits_of(d) & 0x1FFFFFFF) - 0x10000000;

    return rest > 0x8000 || rest < -0x8000;
}

static double quick_reduce(double d, int32_t *n)
{
    *n = nearest(d * .6366197723675814);
    return (d - *n * 1.5707963109016418) - *n * 1.5893254773528196e-08;
}

static double quick_sine(double x, int32_t n)
{
    double z = x * x, p;

    if (n & 1) {
        p = 1.0 / 479001600.0 - z * (1.0 / 87178291200.0);
        p = -1.0 / 3628800.0 + z * p;
        p = 1.0 / 40320.0 + z * p;
        p = -1.0 / 720.0 + z * p;
        p = 1.0 / 24.0 + z * p;
        p = 1 + z * (-.5 + z * p);
    } else {
        p = -1.0 / 39916800.0 + z * (1.0 / 6227020800.0);
        p = 1.0 / 362880.0 + z * p;
        p = -1.0 / 5040.0 + z * p;
        p = 1.0 / 120.0 + z * p;
        p = x + x * z * (-1.0 / 6.0 + z * p);
    }
    return n & 2 ? -p : p;
}

static double quick_atn(double d)
{
    static const double known[] = {
        0, 0.12435499454676144, 0.24497866312686414, 0.35877067027057225,
        0.4636476090008061, 0.5585993153435624, 0.6435011087932844,
        0.7188299996216245, 0.7853981633974483
    };
    double x = d < 0 ? -d : d, t, z, p;
    int large = x > 1, i;

    if (large)
        x = 1 / x;
    i = (int)nearest(x * 8);
    t = i ? (x - i * .125) / (1 + x * (i * .125)) : x;
    z = t * t;
    p = 1.0 / 9 - z * (1.0 / 11);
    p = -1.0 / 7 + z * p;
    p = 1.0 / 5 + z * p;
    p = -1.0 / 3 + z * p;
    x = known[i] + (t + t * z * p);
    if (large)
        x = 1.5707963267948966 - x;
    return d < 0 ? -x : x;
}

static double quick_exp(double x)
{
    int32_t n = nearest(x * 1.4426950408889634);
    double r = x - n * 0.6931471806019545 + n * 4.2009150726810846e-11, p;

    p = 1.0 / 39916800.0 + r * (1.0 / 479001600.0);
    p = 1.0 / 3628800.0 + r * p;
    p = 1.0 / 362880.0 + r * p;
    p = 1.0 / 40320.0 + r * p;
    p = 1.0 / 5040.0 + r * p;
    p = 1.0 / 720.0 + r * p;
    p = 1.0 / 120.0 + r * p;
    p = 1.0 / 24.0 + r * p;
    p = 1.0 / 6.0 + r * p;
    return (1 + r * (1 + r * (.5 + r * p))) * power_of_2(n);
}

static double quick_log(double d)
{
    double m, s, z, p;
    int n;

    m = take_apart(d, &n);
    if (m > 1.4142135623730951) {
        m *= .5;
        n++;
    }
    s = (m - 1) / (m + 1);
    z = s * s;
    p = 1.0 / 15 + z * (1.0 / 17);
    p = 1.0 / 13 + z * p;
    p = 1.0 / 11 + z * p;
    p = 1.0 / 9 + z * p;
    p = 1.0 / 7 + z * p;
    p = 1.0 / 5 + z * p;
    p = 1.0 / 3 + z * p;
    s = 2 * (s + s * z * p);
    return n ? n * 0.6931471805599453 + s : s;
}

/* Square root of a SINGLE, bit by bit: 25 of them and whether there is a
 * rest. Its bits behind that are not those of the true root. */
static double quick_sqrt(double d)
{
    uint64_t b = bits_of(d);
    int n = (int)(b >> 52) - 1023, i;
    uint32_t m = (uint32_t)(b >> 29 & 0x7FFFFF) | 0x800000, root = 0, rest = 0;

    if (n & 1) {
        m <<= 1;
        n--;
    }
    m <<= 7;                                     /* first two bits: 1 to 3 */
    for (i = 0; i < 25; i++) {
        rest = rest << 2 | m >> 30;
        m <<= 2;
        root <<= 1;
        if (rest > root << 1) {
            rest -= root << 1 | 1;
            root |= 1;
        }
    }
    b = (uint64_t)((n >> 1) + 1023) << 52;
    b |= (uint64_t)(root & 0xFFFFFF) << 28;
    if (rest)
        b |= 1;
    return from_bits(b);
}

int mb5_quick(enum mb5_quick function, double d, double *result)
{
    int32_t n;
    double x;

    if (!(fabs(d) >= 1e-18 && fabs(d) < 1e18))
        return 0;
    switch (function) {
    case MB5_QUICK_SIN: case MB5_QUICK_COS: case MB5_QUICK_TAN:
        x = quick_reduce(d, &n);
        if (fabs(x) < 1e-7 && n)
            return 0;
        if (function == MB5_QUICK_TAN)
            x = quick_sine(x, n) / quick_sine(x, n + 1);
        else
            x = quick_sine(x, function == MB5_QUICK_COS ? n + 1 : n);
        break;
    case MB5_QUICK_ATN:
        x = quick_atn(d);
        break;
    case MB5_QUICK_EXP:
        if (fabs(d) > 80)
            return 0;
        x = quick_exp(d);
        break;
    case MB5_QUICK_LOG:
        x = quick_log(d);
        break;
    default:
        if (bits_of(d) & 0x1FFFFFFF)
            return 0;                            /* not a SINGLE */
        *result = quick_sqrt(d);
        return 1;
    }
    *result = x;
    return certain(x);
}
