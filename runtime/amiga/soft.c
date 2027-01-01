/*
 * MUIBasic5 - DOUBLE and SINGLE without FPU, the unusual cases.
 *
 * The C library would use mathieeedoubbas.library. Without FPU its results are
 * not rounded as IEEE 754 wants it, so the same program would print other
 * numbers than on a computer with FPU (measured with Kickstart 47.115). These
 * routines take the names the compiler calls. Usual numbers are done in
 * softd.S; it calls mb5_soft_... here for zero, infinity, NaN, numbers that are
 * smaller than normal, and results at the ends of the range.
 *
 * Only whole numbers here: an operation with double would call itself.
 */
#include <stdint.h>

typedef uint64_t u64;
typedef uint32_t u32;

#define SIGN  0x8000000000000000ULL
#define INF   0x7FF0000000000000ULL
#define NOT_A 0x7FF8000000000000ULL

struct number {
    u64 sign, m;                 /* m: first bit at 62, or 0 */
    int e;                       /* as in the DOUBLE; can be too small */
};

static void unpack(struct number *n, u64 b)
{
    n->sign = b & SIGN;
    n->e = (int)((u32)(b >> 52) & 0x7FF);
    n->m = b & 0xFFFFFFFFFFFFFULL;
    if (n->e) {
        n->m = (n->m | 1ULL << 52) << 10;
    } else if (n->m) {
        n->e = 1;
        for (n->m <<= 10; !(n->m >> 62); n->m <<= 1)
            n->e--;
    }
}

/* m * 2^e: first bit of m at 62, the last one set if something is lost. */
static u64 pack(u64 sign, int e, u64 m)
{
    u32 rest;

    if (e >= 2047)
        return sign | INF;
    if (e < 1) {
        if (e < -60)
            return sign;
        m = m >> (1 - e) | ((m << (63 + e)) != 0);
        e = 1;
    }
    rest = (u32)m & 0x3FF;
    m >>= 10;
    if (rest > 0x200 || (rest == 0x200 && (m & 1)))
        m++;
    return sign | (((u64)(u32)(e - 1) << 52) + m);
}

static int is_nan(u64 b) { return (b & ~SIGN) > INF; }
static int is_inf(u64 b) { return (b & ~SIGN) == INF; }

u64 mb5_soft_add(u64 a, u64 b)
{
    struct number x, y;
    u64 m;
    int shift;

    if (is_nan(a) || is_nan(b) || (is_inf(a) && is_inf(b) && a != b))
        return NOT_A;
    if (is_inf(a) || !(b & ~SIGN))
        return a & ~SIGN || a == b ? a : 0;
    if (is_inf(b) || !(a & ~SIGN))
        return b;
    if ((a & ~SIGN) < (b & ~SIGN)) {
        m = a;
        a = b;
        b = m;
    }
    unpack(&x, a);
    unpack(&y, b);
    shift = x.e - y.e;
    if (shift > 62)
        y.m = 1;
    else if (shift)
        y.m = y.m >> shift | ((y.m << (64 - shift)) != 0);
    if (x.sign == y.sign) {
        m = x.m + y.m;
        if (m >> 63) {
            m = m >> 1 | (m & 1);
            x.e++;
        }
    } else {
        m = x.m - y.m;
        if (!m)
            return 0;
        for (; !(m >> 62); m <<= 1)
            x.e--;
    }
    return pack(x.sign, x.e, m);
}

u64 mb5_soft_mul(u64 a, u64 b)
{
    struct number x, y;
    u64 sign = (a ^ b) & SIGN, low, middle, m;
    u32 ah, al, bh, bl;
    int e;

    if (is_nan(a) || is_nan(b) || (is_inf(a) && !(b & ~SIGN)) ||
        (is_inf(b) && !(a & ~SIGN)))
        return NOT_A;
    if (is_inf(a) || is_inf(b))
        return sign | INF;
    if (!(a & ~SIGN) || !(b & ~SIGN))
        return sign;
    unpack(&x, a);
    unpack(&y, b);
    ah = (u32)(x.m >> 32);
    al = (u32)x.m;
    bh = (u32)(y.m >> 32);
    bl = (u32)y.m;
    low = (u64)al * bl;
    middle = (u64)ah * bl + (low >> 32);
    m = (u64)al * bh + (u32)middle;
    low = m << 32 | (u32)low;
    m = (u64)ah * bh + (middle >> 32) + (m >> 32);       /* first bit 60, 61 */
    e = x.e + y.e - 1022;
    m = m << 1 | low >> 63;
    low <<= 1;
    if (!(m >> 62)) {
        m = m << 1 | low >> 63;
        low <<= 1;
        e--;
    }
    return pack(sign, e, m | (low != 0));
}

u64 mb5_soft_div(u64 a, u64 b)
{
    struct number x, y;
    u64 sign = (a ^ b) & SIGN, m = 0;
    int e, i;

    if (is_nan(a) || is_nan(b) || (is_inf(a) && is_inf(b)) ||
        (!(a & ~SIGN) && !(b & ~SIGN)))
        return NOT_A;
    if (is_inf(a) || !(b & ~SIGN))
        return sign | INF;
    if (is_inf(b) || !(a & ~SIGN))
        return sign;
    unpack(&x, a);
    unpack(&y, b);
    e = x.e - y.e + 1023;
    if (x.m < y.m) {
        x.m <<= 1;
        e--;
    }
    for (i = 0; i < 63; i++) {
        m <<= 1;
        if (x.m >= y.m) {
            x.m -= y.m;
            m |= 1;
        }
        x.m <<= 1;
    }
    return pack(sign, e, m | (x.m != 0));
}

/* nan: the result for numbers that cannot be compared */
int mb5_soft_cmp(u64 a, u64 b, int nan)
{
    if (is_nan(a) || is_nan(b))
        return nan;
    if (!((a | b) & ~SIGN) || a == b)
        return 0;
    if ((a ^ b) & SIGN)
        return a & SIGN ? -1 : 1;
    return (a < b) != ((a & SIGN) != 0) ? -1 : 1;
}

/* ------------------------------------------------------- conversions --- */

u32 __truncdfsf2(u64 b)
{
    u32 sign = (u32)(b >> 32) & 0x80000000UL, m, rest;
    int e = (int)((u32)(b >> 52) & 0x7FF) - 1023 + 127;

    if (is_nan(b))
        return 0x7FC00000UL;
    if (e >= 255)
        return sign | 0x7F800000UL;
    if (e < -24)
        return sign;
    /* 24 bits, and 8 behind them */
    m = (u32)(b >> 21) | 0x80000000UL;
    rest = (b & 0x1FFFFF) != 0;
    if (e < 1) {
        rest |= (m << (31 + e)) != 0;
        m >>= 1 - e;
        e = 1;
    }
    rest |= (m & 0xFF) << 1;
    m >>= 8;
    if (rest > 0x100 || (rest == 0x100 && (m & 1)))
        m++;
    return sign | (((u32)(e - 1) << 23) + m);
}

u64 __extendsfdf2(u32 b)
{
    u32 low = b & 0x7FFFFF;
    int e = (int)(b >> 23 & 0xFF);
    u64 sign = (u64)(b & 0x80000000UL) << 32;

    if (e == 255)
        return low ? NOT_A : sign | INF;
    if (!e) {
        if (!low)
            return sign;
        for (e = 1; !(low & 0x800000); low <<= 1)
            e--;
        low &= 0x7FFFFF;
    }
    return sign | ((u64)(u32)(e + 1023 - 127) << 20 | low >> 3) << 32 | low << 29;
}

u64 __floatunsidf(u32 n)
{
    int e = 1023 + 31;

    if (!n)
        return 0;
    for (; !(n & 0xFFFF0000UL); n <<= 16)
        e -= 16;
    for (; !(n & 0x80000000UL); n <<= 1)
        e--;
    return (u64)((u32)e << 20 | (n << 1) >> 12) << 32 | n << 21;
}

u64 __floatsidf(int32_t n)
{
    return n < 0 ? SIGN | __floatunsidf(0 - (u32)n) : __floatunsidf((u32)n);
}

/* Without what is behind the point; too large: something. */
u32 __fixunsdfsi(u64 b)
{
    int e = (int)((u32)(b >> 52) & 0x7FF) - 1023;
    u32 m;

    if (e < 0)
        return 0;
    m = (u32)(b >> 21) | 0x80000000UL;
    m = e > 31 ? 0xFFFFFFFFUL : m >> (31 - e);
    return b & SIGN ? 0 - m : m;
}

int32_t __fixdfsi(u64 b) { return (int32_t)__fixunsdfsi(b); }

/* --------------------------- SINGLE: DOUBLE has more than enough bits --- */

u64 __adddf3(u64 a, u64 b);
u64 __subdf3(u64 a, u64 b);
u64 __muldf3(u64 a, u64 b);
u64 __divdf3(u64 a, u64 b);

u32 __addsf3(u32 a, u32 b)
{
    return __truncdfsf2(__adddf3(__extendsfdf2(a), __extendsfdf2(b)));
}

u32 __subsf3(u32 a, u32 b)
{
    return __truncdfsf2(__subdf3(__extendsfdf2(a), __extendsfdf2(b)));
}

u32 __mulsf3(u32 a, u32 b)
{
    return __truncdfsf2(__muldf3(__extendsfdf2(a), __extendsfdf2(b)));
}

u32 __divsf3(u32 a, u32 b)
{
    return __truncdfsf2(__divdf3(__extendsfdf2(a), __extendsfdf2(b)));
}

u32 __floatsisf(int32_t n) { return __truncdfsf2(__floatsidf(n)); }
u32 __floatunsisf(u32 n) { return __truncdfsf2(__floatunsidf(n)); }
int32_t __fixsfsi(u32 a) { return __fixdfsi(__extendsfdf2(a)); }
u32 __fixunssfsi(u32 a) { return __fixunsdfsi(__extendsfdf2(a)); }

#define COMPARE(name, nan) \
    int name(u32 a, u32 b) \
    { return mb5_soft_cmp(__extendsfdf2(a), __extendsfdf2(b), nan); }
COMPARE(__cmpsf2, 1)
COMPARE(__eqsf2, 1)
COMPARE(__nesf2, 1)
COMPARE(__ltsf2, 1)
COMPARE(__lesf2, 1)
COMPARE(__gtsf2, -1)
COMPARE(__gesf2, -1)

/* ------------------------------------------- functions of <math.h> --- */

union both { double d; u64 b; };

double floor(double d)
{
    union both n;
    int e;
    u64 behind;

    n.d = d;
    e = (int)((u32)(n.b >> 52) & 0x7FF) - 1023;
    if (e >= 52)
        return d;
    if (e < 0) {
        n.b = n.b & SIGN ? n.b & ~SIGN ? 0xBFF0000000000000ULL : n.b : 0;
        return n.d;
    }
    behind = 0xFFFFFFFFFFFFFULL >> e;
    if (n.b & behind) {
        if (n.b & SIGN)
            n.b += behind;
        n.b &= ~behind;
    }
    return n.d;
}

double fmod(double a, double b)
{
    union both n, t;
    struct number x, y;

    n.d = a;
    t.d = b;
    if (is_nan(n.b) || is_nan(t.b) || is_inf(n.b) || !(t.b & ~SIGN)) {
        n.b = NOT_A;
        return n.d;
    }
    if (is_inf(t.b) || !(n.b & ~SIGN))
        return a;
    unpack(&x, n.b);
    unpack(&y, t.b);
    for (; x.e >= y.e && x.m; x.e--) {
        if (x.m >= y.m)
            x.m -= y.m;
        x.m <<= 1;
    }
    if (x.m) {
        for (; !(x.m >> 62); x.m <<= 1)
            x.e--;
        if (x.m >> 63) {
            x.m >>= 1;
            x.e++;
        }
    }
    n.b = x.m ? pack(x.sign, x.e, x.m) : x.sign;
    return n.d;
}
