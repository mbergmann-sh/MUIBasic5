/*
 * MUIBasic5 - decimal form of floating point numbers. See mb5_num.h.
 * The rules were measured with the original, see docs/NUMBERS.md.
 */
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

/* value = mant * 2^exp2, mant > 0. Writes n digits, returns the exponent. */
static int decimal(uint64_t mant, int exp2, int n, char *digit)
{
    static char all[LIMBS * 9];
    struct big b;
    int i, j, count = 0, first, exp10 = 0;

    for (b.used = 0; mant; mant /= BASE)
        b.limb[b.used++] = (uint32_t)(mant % BASE);
    if (exp2 >= 0) {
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
    for (i = 0; i < n; i++)
        digit[i] = first + i < count ? all[first + i] : 0;

    /* round; a tie goes to the even digit */
    if (first + n < count && all[first + n] >= 5) {
        int up = all[first + n] > 5 || (digit[n - 1] & 1);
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
    exp10 = decimal(mant, exp2, n, digit);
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
