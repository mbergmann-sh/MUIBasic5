/*
 * MUIBasic5 - test of runtime/amiga/soft.c and softd.S: writes the results of
 * many operations. The same program on a PC writes what they have to be.
 *   soft FILE [ROUNDS]
 */
#include <math.h>
#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

static uint64_t state = 88172645463325252ULL;

static uint32_t next(void)
{
    state ^= state << 13;
    state ^= state >> 7;
    state ^= state << 17;
    return (uint32_t)(state >> 16);
}

static const uint32_t special[] = {
    0, 0x80000000UL, 1, 0x3FF00000UL, 0xBFF00000UL, 0x000FFFFFUL, 0x00100000UL,
    0x7FEFFFFFUL, 0x7FF00000UL, 0xFFF00000UL, 0x3FE00000UL, 0x3CA00000UL
};

static double number(uint32_t *from)
{
    uint32_t w[2], kind = next() % 16;
    uint64_t b;
    double d;

    w[0] = next();
    w[1] = next();
    if (kind < 2) {                              /* the special ones */
        w[0] = special[w[0] % 12];
        w[1] = w[0] == 0x7FF00000UL || w[0] == 0xFFF00000UL || w[1] & 1 ? 0
             : w[1] & 2 ? 0xFFFFFFFFUL : w[1];
    } else if (kind < 9) {                       /* not far from 1 */
        w[0] = (w[0] & 0x800FFFFFUL) | (1023 - 20 + next() % 40) << 20;
        if (kind < 4)
            w[1] = 0;
    } else if (kind < 12) {                      /* not far from the other one */
        w[0] = from[0] ^ (next() & 0x8000000FUL);
        w[1] = from[1] ^ (next() & next() & next());
    } else if (kind < 13) {
        w[0] &= 0x800FFFFFUL;
    }
    if ((w[0] & 0x7FF00000UL) == 0x7FF00000UL && (w[0] & 0xFFFFF || w[1]))
        w[0] ^= 0x40000000UL;
    from[0] = w[0];
    from[1] = w[1];
    b = (uint64_t)w[0] << 32 | w[1];
    memcpy(&d, &b, sizeof d);
    return d;
}

static void put(FILE *f, uint64_t b)
{
    unsigned char c[8];
    int i;

    for (i = 0; i < 8; i++)
        c[i] = (unsigned char)(b >> (56 - 8 * i));
    fwrite(c, 1, 8, f);
}

static void result(FILE *f, double d)
{
    uint64_t b;

    memcpy(&b, &d, sizeof b);
    if ((b & 0x7FFFFFFFFFFFFFFFULL) > 0x7FF0000000000000ULL)
        b = 0x7FF8000000000000ULL;               /* all NaN are the same */
    put(f, b);
}

static void single(FILE *f, float x)
{
    uint32_t b;

    memcpy(&b, &x, sizeof b);
    if ((b & 0x7FFFFFFFUL) > 0x7F800000UL)
        b = 0x7FC00000UL;
    put(f, b);
}

int main(int argc, char **argv)
{
    long rounds = argc > 2 ? atol(argv[2]) : 20000, i;
    FILE *f = argc > 1 ? fopen(argv[1], "wb") : NULL;
    uint32_t from[2] = {0x3FF00000UL, 0};
    volatile double a, b;
    volatile float x, y;
    int c;

    if (!f)
        return 20;
    for (i = 0; i < rounds; i++) {
        a = number(from);
        b = number(from);
        result(f, a);
        result(f, b);
        result(f, a + b);
        result(f, a - b);
        result(f, a * b);
        result(f, a / b);
        c = (a < b) | (a <= b) << 1 | (a == b) << 2 | (a != b) << 3 |
            (a > b) << 4 | (a >= b) << 5;
        x = (float)a;
        y = (float)b;
        c |= (x < y) << 6 | (x <= y) << 7 | (x == y) << 8 | (x >= y) << 9;
        put(f, (uint64_t)c);
        single(f, x);
        single(f, y);
        single(f, x + y);
        single(f, x - y);
        single(f, x * y);
        single(f, x / y);
        result(f, (double)x);
        result(f, floor(a));
        if (fabs(a) < 1e25 && fabs(b) > 1e-20)
            result(f, fmod(a, b));
        result(f, (double)(int32_t)next());
        result(f, (double)next());
        single(f, (float)(int32_t)next());
        if (fabs(a) < 2147483647.0)
            put(f, (uint64_t)(int64_t)(int32_t)a);
    }
    return fclose(f) ? 20 : 0;
}
