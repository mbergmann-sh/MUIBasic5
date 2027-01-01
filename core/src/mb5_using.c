/*
 * MUIBasic5 - formats of PRINT USING. See mb5_using.h.
 * Measured with the original: docs/NUMBERS.md, original/format.out. Rounding
 * uses the exact value; a half goes up.
 */
#include <stdint.h>
#include <string.h>
#include "mb5_using.h"
#include "mb5_num.h"

#define PLACES 24            /* more # than that are an error */

struct field {
    int plus;                /* + in front */
    int trail;               /* + or - behind */
    int star, dollar;
    int before, after;       /* positions; commas and signs count as well */
    int point, comma;
    int exponent;
    int too_long;
    long length;
};

static int at(const char *f, long length, long i)
{
    return i < length ? (unsigned char)f[i] : 0;
}

/* The numeric field at f, if there is one. */
static int scan(const char *f, long length, struct field *d)
{
    long i = 0;

    memset(d, 0, sizeof *d);
    if (at(f, length, i) == '+') {
        d->plus = 1;
        i++;
    }
    if (at(f, length, i) == '*' && at(f, length, i + 1) == '*') {
        d->star = 1;
        d->before = 2;
        i += 2;
        if (at(f, length, i) == '$') {
            d->dollar = 1;
            i++;
        }
    } else if (at(f, length, i) == '$' && at(f, length, i + 1) == '$') {
        d->dollar = 1;
        d->before = 1;
        i += 2;
    } else if (at(f, length, i) != '#' &&
               !(at(f, length, i) == '.' && at(f, length, i + 1) == '#')) {
        return 0;
    }
    for (; d->before < PLACES; i++) {
        if (at(f, length, i) == ',')
            d->comma = 1;
        else if (at(f, length, i) != '#')
            break;
        d->before++;
    }
    if (at(f, length, i) == '.') {
        d->point = 1;
        for (i++; at(f, length, i) == '#' && d->after < PLACES; i++)
            d->after++;
    }
    d->too_long = at(f, length, i) == '#';
    if (length - i >= 4 && !memcmp(f + i, "^^^^", 4)) {
        d->exponent = 1;
        i += 4;
    }
    if (!d->plus && (at(f, length, i) == '+' || at(f, length, i) == '-'))
        d->trail = at(f, length, i++);
    d->length = i;
    return 1;
}

/* Length of the text field at f, 0 if there is none. */
static long scan_text(const char *f, long length)
{
    long i;

    if (at(f, length, 0) == '!' || at(f, length, 0) == '&')
        return 1;
    if (at(f, length, 0) == '\\') {
        for (i = 1; at(f, length, i) == ' '; i++)
            ;
        if (at(f, length, i) == '\\')
            return i + 1;
    }
    return 0;
}

int mb5_using_next(const char *f, long length, long *pos, mb5_using_put put,
                   void *ctx)
{
    struct field d;

    for (; *pos < length; ++*pos) {
        if (scan_text(f + *pos, length - *pos))
            return '$';
        if (scan(f + *pos, length - *pos, &d))
            return d.too_long ? -1 : '#';
        if (f[*pos] == '_' && *pos + 1 < length)
            ++*pos;
        put(ctx, f + *pos, 1);
    }
    return 0;
}

void mb5_using_text(const char *f, long length, long *pos, const char *text,
                    long size, mb5_using_put put, void *ctx)
{
    long width = scan_text(f + *pos, length - *pos);
    int whole = at(f, length, *pos) == '&';

    *pos += width;
    if (whole) {
        put(ctx, text, size);
        return;
    }
    put(ctx, text, size < width ? size : width);
    for (; size < width; size++)
        put(ctx, " ", 1);
}

void mb5_using_number(const char *f, long length, long *pos, double value,
                      int is_double, mb5_using_put put, void *ctx)
{
    char digit[MB5_NUM_FIXED + 2 * PLACES], out[2 * MB5_NUM_FIXED + 64];
    struct field d;
    uint64_t bits;
    int n, whole, i, used = 0, negative, exp10 = 0, count;

    if (!scan(f + *pos, length - *pos, &d))
        return;
    *pos += d.length;
    memcpy(&bits, &value, sizeof bits);
    if (d.exponent) {
        whole = d.before - (!d.plus && !d.trail && d.before > 0);
        count = whole + d.after;
        if (!count)
            count = whole = 1;
        exp10 = mb5_num_digits(bits, count, digit);
        n = count;
        for (i = 0; i < n && !digit[i]; i++)
            ;
        exp10 = i == n ? 0 : exp10 - whole + 1;
    } else {
        n = mb5_num_fixed(bits, d.after, digit);
        whole = n - d.after;
    }
    for (i = 0; i < n && !digit[i]; i++)
        ;
    negative = value < 0 && i < n;
    if (negative && !d.trail)
        out[used++] = '-';
    else if (d.plus)
        out[used++] = '+';
    if (d.dollar)
        out[used++] = '$';
    if (whole <= 0 && d.before - (negative && !d.trail && !d.plus &&
                                  !d.exponent) > 0)
        out[used++] = '0';
    for (i = 0; i < whole; i++) {
        out[used++] = (char)('0' + digit[i]);
        if (d.comma && i < whole - 1 && (whole - 1 - i) % 3 == 0)
            out[used++] = ',';
    }
    if (d.point)
        out[used++] = '.';
    for (i = whole; i < n || i - whole < d.after; i++) {
        if (i - whole >= d.after)
            break;
        out[used++] = (char)('0' + (i < 0 || i >= n ? 0 : digit[i]));
    }
    if (d.exponent) {
        out[used++] = is_double ? 'D' : 'E';
        out[used++] = exp10 < 0 ? '-' : '+';
        if (exp10 < 0)
            exp10 = -exp10;
        if (exp10 > 99)
            out[used++] = (char)('0' + exp10 / 100);
        out[used++] = (char)('0' + exp10 / 10 % 10);
        out[used++] = (char)('0' + exp10 % 10);
    }
    if (d.trail)
        out[used++] = negative ? '-' : d.trail == '+' ? '+' : ' ';
    if (used > d.length && !d.exponent)          /* measured */
        put(ctx, "%", 1);
    for (i = used; i < d.length; i++)
        put(ctx, d.star ? "*" : " ", 1);
    put(ctx, out, used);
}
