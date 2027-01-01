/*
 * MUIBasic5 - decimal form of floating point numbers. See mb5_num.h.
 * The rules were measured with the original, see docs/NUMBERS.md.
 */
#include <stddef.h>
#include <string.h>
#include "mb5_num.h"

#define BASE  1000000000UL
#define LIMBS 90             /* the largest value has 767 digits */

struct big {
    uint32_t limb[LIMBS];    /* 9 digits each, lowest first */
    int      used;
};

static void multiply(struct big *b, uint32_t factor)
{
    uint64_t carry = 0;
    int i;

    for (i = 0; i < b->used; i++) {
        carry += (uint64_t)b->limb[i] * factor;
        b->limb[i] = (uint32_t)(carry % BASE);
        carry /= BASE;
    }
    for (; carry; carry /= BASE)
        b->limb[b->used++] = (uint32_t)(carry % BASE);
}

static void power(struct big *b, uint32_t factor, uint32_t step, int steps, int n)
{
    /* step = factor ^ steps */
    for (; n >= steps; n -= steps)
        multiply(b, step);
    while (n-- > 0)
        multiply(b, factor);
}

int mb5_num_whole_digits(uint32_t v, char *digit)
{
    char back[10];
    int n = 0, k = 0;
    uint16_t small;

    for (; v > 0xFFFF; v /= 10)
        back[n++] = (char)(v % 10);
    small = (uint16_t)v;                         /* much faster on a 68000 */
    do {
        back[n++] = (char)(small % 10);
        small = (uint16_t)(small / 10);
    } while (small);
    while (n)
        digit[k++] = back[--n];
    return k;
}

/* All digits of a number that is not too large and not too small, as many
 * behind the point as are needed for rounding; then a 1 if more follow.
 * Returns their count, or 0 if the long way has to be taken. */
static int quick_digits(uint64_t mant, int exp2, int n, int places, char *all,
                        int *exp10)
{
    uint64_t left;
    int count, first, k = -exp2, behind = 0;

    if (k < 0 || k > 60 || places > 40 || mant >> k > 0xFFFFFFFFUL)
        return 0;
    count = mb5_num_whole_digits((uint32_t)(mant >> k), all);
    first = all[0] ? 0 : count;                  /* digit that is not 0 */
    left = (mant - (mant >> k << k)) << (60 - k);
    while (left && (places >= 0 ? behind <= places : count - first <= n)) {
        left = (left << 3) + (left << 1);
        all[count] = (char)(left >> 60);
        left &= ((uint64_t)1 << 60) - 1;
        if (!all[count] && first == count)
            first++;
        count++;
        behind++;
    }
    if (left) {
        all[count++] = 1;
        behind++;
    }
    *exp10 = -behind;
    return count;
}

/* value = mant * 2^exp2, mant > 0. Writes n digits, returns the exponent.
 * With places >= 0 that many digits behind the point are written instead,
 * their number goes to *digits, and a tie is rounded up. */
static int decimal(uint64_t mant, int exp2, int n, char *digit, int places,
                   int *digits)
{
    static char all[LIMBS * 9 + 1];
    struct big b;
    int i, j, count = 0, first, exp10 = 0, half_up = digits != NULL;

    count = quick_digits(mant, exp2, n, places, all, &exp10);
    for (b.used = 0; mant && !count; mant /= BASE)
        b.limb[b.used++] = (uint32_t)(mant % BASE);
    if (count) {
        b.used = 0;
    } else if (exp2 >= 0) {
        power(&b, 2, 1UL << 24, 24, exp2);
    } else {                             /* m / 2^k = m * 5^k / 10^k */
        power(&b, 5, 244140625UL, 12, -exp2);
        exp10 = exp2;
    }
    for (i = b.used - 1; i >= 0; i--) {
        uint32_t v = b.limb[i];
        for (j = 8; j >= 0; j--) {
            all[count + j] = (char)(v % 10);
            v /= 10;
        }
        count += 9;
    }
    for (first = 0; !all[first]; first++)
        ;
    exp10 += count - first - 1;
    if (places >= 0) {
        n = exp10 + 1 + places;
        if (n < 0 || (!n && all[first] < 5))
            n = 0;
        else if (!n) {
            digit[0] = 1;
            n = 1;
            *digits = n;
            return exp10 + 1;
        }
        *digits = n;
        if (!n)
            return exp10;
    }
    for (i = 0; i < n; i++)
        digit[i] = first + i < count ? all[first + i] : 0;

    /* round; a tie goes to the even digit, or up */
    if (first + n < count && all[first + n] >= 5) {
        int up = half_up || all[first + n] > 5 || (digit[n - 1] & 1);
        for (i = first + n + 1; !up && i < count; i++)
            up = all[i] != 0;
        if (up) {
            for (i = n - 1; i >= 0 && digit[i] == 9; i--)
                digit[i] = 0;
            if (i >= 0) {
                digit[i]++;
            } else {
                digit[0] = 1;
                exp10++;
                if (places >= 0)
                    digit[(*digits)++] = 0;
            }
        }
    }
    return exp10;
}

static enum mb5_num_form format(int negative, uint64_t mant, int exp2, int n,
                                char letter, char *out)
{
    enum mb5_num_form form = MB5_NUM_WHOLE;
    char digit[16];
    int exp10, used = n, i;

    if (negative && mant)
        *out++ = '-';
    if (!mant) {
        *out++ = '0';
        *out = '\0';
        return form;
    }
    exp10 = decimal(mant, exp2, n, digit, -1, NULL);
    while (used > 1 && !digit[used - 1])
        used--;

    if (exp10 >= 0 && exp10 < n) {
        for (i = 0; i <= exp10 || i < used; i++) {
            if (i == exp10 + 1) {
                *out++ = '.';
                form = MB5_NUM_FRACTION;
            }
            *out++ = (char)('0' + digit[i]);
        }
    } else if (exp10 < 0 && used - exp10 - 1 <= n) {
        form = MB5_NUM_FRACTION;
        *out++ = '.';
        for (i = exp10 + 1; i < 0; i++)
            *out++ = '0';
        for (i = 0; i < used; i++)
            *out++ = (char)('0' + digit[i]);
    } else {
        form = MB5_NUM_EXPONENT;
        for (i = 0; i < used; i++) {
            if (i == 1)
                *out++ = '.';
            *out++ = (char)('0' + digit[i]);
        }
        *out++ = letter;
        *out++ = exp10 < 0 ? '-' : '+';
        if (exp10 < 0)
            exp10 = -exp10;
        if (exp10 >= 100)
            *out++ = (char)('0' + exp10 / 100);
        *out++ = (char)('0' + exp10 / 10 % 10);
        *out++ = (char)('0' + exp10 % 10);
    }
    *out = '\0';
    return form;
}

enum mb5_num_form mb5_num_single(uint32_t bits, char *out)
{
    uint32_t mant = bits & 0x7FFFFFUL;
    int e = (int)(bits >> 23 & 0xFF);

    if (e)
        mant |= 0x800000UL;
    return format((int)(bits >> 31), mant, (e ? e : 1) - 150, 7, 'E', out);
}

enum mb5_num_form mb5_num_double(uint64_t bits, char *out)
{
    uint64_t mant = bits & (((uint64_t)1 << 52) - 1);
    int e = (int)(bits >> 52 & 0x7FF);

    if (e)
        mant |= (uint64_t)1 << 52;
    return format((int)(bits >> 63), mant, (e ? e : 1) - 1075, 16, 'D', out);
}

static uint64_t split(uint64_t bits, int *exp2)
{
    int e = (int)(bits >> 52 & 0x7FF);

    *exp2 = (e ? e : 1) - 1075;
    return (bits & (((uint64_t)1 << 52) - 1)) | (e ? (uint64_t)1 << 52 : 0);
}

int mb5_num_fixed(uint64_t bits, int places, char *digit)
{
    int exp2, n = 0;
    uint64_t mant = split(bits, &exp2);

    if (mant)
        decimal(mant, exp2, 0, digit, places, &n);
    return n;
}

int mb5_num_digits(uint64_t bits, int n, char *digit)
{
    int exp2, unused, i;
    uint64_t mant = split(bits, &exp2);

    if (mant)
        return decimal(mant, exp2, n, digit, -1, &unused);
    for (i = 0; i < n; i++)
        digit[i] = 0;
    return 0;
}

/* ------------------------------------------------------------ reading --- */

#define WORDS 84             /* 32 bit each; enough for 10^600 with 250 digits */
#define DIGITS 250

struct bits {
    uint32_t w[WORDS];       /* lowest first */
    int      used;
};

static void mul_add(struct bits *b, uint32_t factor, uint32_t add)
{
    uint64_t carry = add;
    int i;

    for (i = 0; i < b->used; i++) {
        carry += (uint64_t)b->w[i] * factor;
        b->w[i] = (uint32_t)carry;
        carry >>= 32;
    }
    if (carry)
        b->w[b->used++] = (uint32_t)carry;
}

static int compare(const struct bits *a, const struct bits *b)
{
    int i;

    if (a->used != b->used)
        return a->used > b->used ? 1 : -1;
    for (i = a->used - 1; i >= 0; i--)
        if (a->w[i] != b->w[i])
            return a->w[i] > b->w[i] ? 1 : -1;
    return 0;
}

static void subtract(struct bits *a, const struct bits *b)
{
    uint32_t borrow = 0;
    int i;

    for (i = 0; i < a->used; i++) {
        uint64_t v = (uint64_t)a->w[i] - (i < b->used ? b->w[i] : 0) - borrow;
        a->w[i] = (uint32_t)v;
        borrow = (uint32_t)(v >> 32) & 1;
    }
    while (a->used && !a->w[a->used - 1])
        a->used--;
}

/* Nearest value to digits * 10^exp10, a tie goes to the even one. mbits is
 * the size of the mantissa with its hidden bit, emin the exponent of the
 * lowest bit of the smallest value. Returns 0 on overflow. */
static int nearest(const char *digit, int n, int exp10, int mbits, int emin,
                   int emax, uint64_t *mant, int *exp2)
{
    static struct bits a, b;
    uint64_t m = 0;
    int i, e = 0, c;

    a.used = b.used = 0;
    for (i = 0; i < n; i++)
        mul_add(&a, 10, (uint32_t)digit[i]);
    b.w[b.used++] = 1;
    for (i = exp10; i > 0; i--)
        mul_add(&a, 10, 0);
    for (i = exp10; i < 0; i++)
        mul_add(&b, 10, 0);
    /* scale until b <= a < 2b; the value is a/b * 2^e */
    while (compare(&a, &b) >= 0) {
        mul_add(&b, 2, 0);
        e++;
    }
    while (compare(&a, &b) < 0) {
        mul_add(&a, 2, 0);
        e--;
    }
    if (e - mbits + 1 < emin)
        mbits = e - emin + 1;                    /* very small: fewer bits */
    if (mbits < 0) {
        *mant = 0;
        *exp2 = emin;
        return 1;
    }
    for (i = 0; i < mbits; i++) {
        m <<= 1;
        if (compare(&a, &b) >= 0) {
            subtract(&a, &b);
            m |= 1;
        }
        mul_add(&a, 2, 0);
    }
    c = compare(&a, &b);
    if (c > 0 || (c == 0 && (m & 1)))
        m++;
    *exp2 = e - mbits + 1;
    *mant = m;
    return *exp2 <= emax;
}

static int is_digit(int c) { return c >= '0' && c <= '9'; }

/* Few digits and a small power of ten: one division or multiplication of two
 * exact numbers rounds as it should. Returns 0 if that is not so. */
static int quick_real(struct mb5_constant *c, const char *digit, int n, int exp10)
{
    static const float power[] = {1, 1e1F, 1e2F, 1e3F, 1e4F, 1e5F, 1e6F, 1e7F,
                                  1e8F, 1e9F, 1e10F};
    uint32_t m = 0, bits;
    float f;
    double d;

    if (n > (c->type == '#' ? 9 : 7) || exp10 < -10 || exp10 > 10)
        return 0;
    while (n--)
        m = m * 10 + (uint32_t)*digit++;
    if (c->type == '#') {
        d = (double)m;
        if (exp10 < 0)
            d /= power[-exp10];
        else if (exp10)
            d *= power[exp10];
        memcpy(&c->bits, &d, sizeof d);
    } else {
        f = (float)m;
        if (exp10 < 0)
            f /= power[-exp10];
        else if (exp10)
            f *= power[exp10];
        memcpy(&bits, &f, sizeof bits);
        c->bits = bits;
    }
    return 1;
}

static int make_real(struct mb5_constant *c, const char *digit, int n, int exp10)
{
    int is_double = c->type == '#', mbits = is_double ? 53 : 24, exp2 = 0;
    int emin = is_double ? -1074 : -149, emax = is_double ? 971 : 104;
    uint64_t m = 0;

    while (n && !*digit)
        digit++, n--;
    c->bits = 0;
    if (!n || n + exp10 < -340)
        return 1;
    if (quick_real(c, digit, n, exp10))
        return 1;
    if (n + exp10 > 310 || !nearest(digit, n, exp10, mbits, emin, emax, &m, &exp2))
        return 0;
    if (m >> mbits) {                            /* rounded up to 2^mbits */
        m >>= 1;
        exp2++;
        if (exp2 > emax)
            return 0;
    }
    if (m >> (mbits - 1))
        c->bits = (uint64_t)(exp2 - emin + 1) << (mbits - 1) |
                  (m & (((uint64_t)1 << (mbits - 1)) - 1));
    else
        c->bits = m;
    return 1;
}

static long read_constant(const char *s, long length, struct mb5_constant *c,
                          int as_double)
{
    char digit[DIGITS];
    int n = 0, count = 0, exp10 = 0, e = 0, sign = 1, point = 0, letter = 0, any = 0, ch;
    uint32_t v = 0;
    long p = 0, q;

#define AT(i) ((i) < length ? (unsigned char)s[i] : 0)
#define BLANKS(i) for (q = (i); AT(q) == ' ' || AT(q) == '\t'; q++) {}
    c->type = '%';
    c->base = 10;
    c->bits = 0;
    if (AT(0) == '&') {
        ch = AT(1) & 0xDF;
        c->base = ch == 'H' ? 16 : 8;
        for (p = ch == 'H' || ch == 'O' ? 2 : 1; ; p++) {
            ch = AT(p);
            if (is_digit(ch) && ch - '0' < c->base)
                ch -= '0';
            else if (c->base == 16 && (ch & 0xDF) >= 'A' && (ch & 0xDF) <= 'F')
                ch = (ch & 0xDF) - 'A' + 10;
            else
                break;
            any = 1;
            v = v * (uint32_t)c->base + (uint32_t)ch;
            if (v > 0xFFFF)
                return -1;
        }
        c->bits = v;
        while (!any && (AT(p) == ' ' || AT(p) == '\t'))
            p++;                                 /* a lone & is &O0 */
        return p;
    }
    for (;;) {
        BLANKS(p)                                /* "1 2" is 12 */
        ch = AT(q);
        if (is_digit(ch)) {
            count++;
            if (n < DIGITS) {
                digit[n++] = (char)(ch - '0');
                exp10 -= point;
            } else {
                exp10 += !point;
            }
        } else if (ch == '.' && !point) {
            point = 1;
        } else {
            break;
        }
        p = q + 1;
    }
    ch = AT(p) & 0xDF;
    if (ch == 'E' || ch == 'D') {
        q = p + 1;
        if (AT(q) == '+' || AT(q) == '-') {
            sign = AT(q) == '-' ? -1 : 1;
            q++;
        }
        if (is_digit(AT(q))) {
            letter = ch;
            for (; is_digit(AT(q)); q++, count++)
                e = e < 10000 ? e * 10 + AT(q) - '0' : e;
            p = q;
            exp10 += sign * e;
        }
    }
    ch = AT(p);
    if (ch == '%' || ch == '&' || ch == '!' || ch == '#')
        p++;
    else
        ch = 0;
#undef AT
#undef BLANKS
    if (as_double) {
        ch = '#';
    } else if (!ch && !point && !letter) {
        /* whole numbers take the smallest type */
        for (q = 0; q < n && v < 300000000UL; q++)
            v = v * 10 + (uint32_t)digit[q];
        ch = q < n || v > 2147483647UL ? '#' : v > 32767 ? '&' : '%';
    } else if (!ch) {
        ch = letter == 'D' || count > 7 ? '#' : '!';
    }
    c->type = (char)ch;
    if (ch == '%' || ch == '&') {
        struct mb5_constant d;
        uint64_t m;

        d.type = '#';
        if (!make_real(&d, digit, n, exp10))
            return -1;
        /* to a whole number; halves go to the even one */
        m = d.bits;
        e = (int)(m >> 52) - 1075;
        m = (m & (((uint64_t)1 << 52) - 1)) | (uint64_t)1 << 52;
        if (e < -60)
            m = 0;
        else if (e < 0) {
            uint64_t half = (uint64_t)1 << (-e - 1), rest = m & (2 * half - 1);
            m >>= -e;
            m += rest > half || (rest == half && (m & 1));
        } else if (e > 0) {
            return -1;
        }
        if (m > (ch == '%' ? 32767UL : 2147483647UL))
            return -1;
        c->bits = m;
        return p;
    }
    return make_real(c, digit, n, exp10) ? p : -1;
}

long mb5_num_constant(const char *s, long length, struct mb5_constant *c)
{
    return read_constant(s, length, c, 0);
}

long mb5_num_value(const char *s, long length, uint64_t *bits)
{
    struct mb5_constant c;
    long used = read_constant(s, length, &c, 1);

    *bits = c.bits;
    if (used < 0 || c.base == 10)
        return used;
    /* &H and &O: a whole number of 16 bits with sign */
    mb5_num_whole((int32_t)(c.bits & 0xFFFF) - (c.bits & 0x8000 ? 65536 : 0), bits);
    return used;
}

void mb5_num_whole(int32_t value, uint64_t *bits)
{
    uint64_t m = value < 0 ? (uint64_t)-(int64_t)value : (uint64_t)value;
    int e = 1075;

    *bits = value < 0 ? (uint64_t)1 << 63 : 0;
    if (!m)
        return;
    for (; !(m >> 52); m <<= 1)
        e--;
    *bits |= (uint64_t)e << 52 | (m & (((uint64_t)1 << 52) - 1));
}
