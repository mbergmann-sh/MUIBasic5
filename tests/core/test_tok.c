/*
 * Tests the reader for tokenised programs.
 *
 *   test_tok NAME...    compare the listing of NAME.tok with NAME.asc, the text
 *                       saved by the original, and back again
 *   test_tok -t DIR NAME...  make DIR/NAME.bas tokenised and compare it with
 *                       DIR/original/NAME.tok byte by byte
 */
#include <ctype.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include "mb5_num.h"
#include "mb5_tok.h"

static int passed, failed;

struct text { char *s; long used, room; };

static int collect(void *ctx, const char *s, long n)
{
    struct text *t = ctx;
    if (t->used + n > t->room) {
        t->room = (t->used + n) * 2;
        t->s = realloc(t->s, (size_t)t->room);
        if (!t->s)
            exit(2);
    }
    memcpy(t->s + t->used, s, (size_t)n);
    t->used += n;
    return 1;
}

static void load(const char *name, const char *ext, struct text *t)
{
    char path[512], buf[4096];
    size_t n;
    FILE *f;

    memset(t, 0, sizeof *t);
    snprintf(path, sizeof path, "%s%s", name, ext);
    f = fopen(path, "rb");
    if (!f) {
        printf("cannot open %s\n", path);
        exit(2);
    }
    while ((n = fread(buf, 1, sizeof buf, f)) > 0)
        collect(t, buf, (long)n);
    fclose(f);
}

/* SAVE "x",A of the original drops these four in REM and DATA; we keep them. */
static int lost(int c)
{
    return c == 0xF8 || c == 0xFA || c == 0xFC || c == 0xFE;
}

static void compare(const char *name)
{
    struct text tok, asc, out = {NULL, 0, 0};
    long line, a = 0, b = 0, at = 1;
    enum mb5_tok_status st;

    load(name, ".tok", &tok);
    load(name, ".asc", &asc);
    st = mb5_tok_list((unsigned char *)tok.s, tok.used, collect, &out, &line);
    while (st == MB5_TOK_OK && (a < out.used || b < asc.used)) {
        if (a < out.used && b < asc.used && out.s[a] == asc.s[b]) {
            at += out.s[a] == '\n';
            a++, b++;
        } else if (a < out.used && lost((unsigned char)out.s[a])) {
            a++;
        } else {
            break;
        }
    }
    if (st == MB5_TOK_OK && a == out.used && b == asc.used) {
        passed++;
    } else {
        failed++;
        printf("FAILED %s: status %d, line %ld\n", name, (int)st,
               st == MB5_TOK_OK ? at : line);
    }

    /* A damaged file must be refused or read, but never crash the reader. */
    for (a = 0; a < tok.used && a < 3000; a++) {
        unsigned char *cut = malloc((size_t)a + 1);
        unsigned char old = (unsigned char)tok.s[a];
        if (!cut)
            exit(2);
        memcpy(cut, tok.s, (size_t)a);
        out.used = 0;
        mb5_tok_list(cut, a, collect, &out, NULL);
        free(cut);
        tok.s[a] = (char)(old ^ 0x81);
        out.used = 0;
        mb5_tok_list((unsigned char *)tok.s, tok.used, collect, &out, NULL);
        tok.s[a] = (char)old;
    }
    free(tok.s);
    free(asc.s);
    free(out.s);
}

static void number(double v, int single, const char *want)
{
    char buf[MB5_NUM_MAX];
    float f = (float)v;
    uint32_t u;
    uint64_t d;

    memcpy(&u, &f, sizeof u);
    memcpy(&d, &v, sizeof d);
    if (single)
        mb5_num_single(u, buf);
    else
        mb5_num_double(d, buf);
    if (!strcmp(buf, want)) {
        passed++;
    } else {
        failed++;
        printf("FAILED number: %s instead of %s\n", buf, want);
    }
}

/* Against the C library of the host, which rounds exactly. */
static void random_numbers(void)
{
    uint64_t x = 88172645463325252ULL;
    int i, bad = 0;

    for (i = 0; i < 200000; i++) {
        char mine[MB5_NUM_MAX], host[40], *p, *q, flat[40];
        double v;
        x ^= x << 13; x ^= x >> 7; x ^= x << 17;
        if ((x >> 52 & 0x7FF) == 0x7FF || !(x << 1))
            continue;
        memcpy(&v, &x, sizeof v);
        if (mb5_num_double(x, mine) != MB5_NUM_EXPONENT)
            continue;
        snprintf(host, sizeof host, "%.15E", v);
        /* drop zeros in front of the E */
        p = strchr(host, 'E');
        q = p;
        while (q[-1] == '0')
            q--;
        if (q[-1] == '.')
            q--;
        snprintf(flat, sizeof flat, "%.*sD%s", (int)(q - host), host, p + 1);
        bad += strcmp(flat, mine) != 0;
    }
    if (bad) {
        failed++;
        printf("FAILED random numbers: %d\n", bad);
    } else {
        passed++;
    }
}

static void result(int ok, const char *what, const char *name, long line)
{
    passed += ok;
    failed += !ok;
    if (!ok)
        printf("FAILED: %s: %s, line %ld\n", what, name, line);
}

/* Text to tokens and back gives the same text, with two exceptions that lie in
 * the text. Capitals: our tool that made these files added the name A at the
 * end of the table, but in the text it comes first. Constants like
 * 1.234568E+07: by the number of their digits they are DOUBLE when read again,
 * also for the original (docs/NUMBERS.md). */
static void round_trip(const char *name)
{
    struct text asc, tok = {NULL, 0, 0}, out = {NULL, 0, 0};
    const char *a, *b, *ae, *be;
    long line, i;
    int ok;

    load(name, ".asc", &asc);
    ok = mb5_tok_make(asc.s, asc.used, collect, &tok, &line) == MB5_TOK_OK &&
         mb5_tok_list((unsigned char *)tok.s, tok.used, collect, &out, &line)
             == MB5_TOK_OK;
    a = asc.s;
    b = out.s;
    for (line = 0; ok && a < asc.s + asc.used; a = ae + 1, b = be + 1) {
        int exponent = 0;
        line++;
        ae = memchr(a, '\n', (size_t)(asc.s + asc.used - a));
        be = b < out.s + out.used
           ? memchr(b, '\n', (size_t)(out.s + out.used - b)) : NULL;
        if (!ae || !be) {
            ok = 0;
            break;
        }
        for (i = 1; i < ae - a; i++)
            exponent |= a[i - 1] == 'E' && (a[i] == '+' || a[i] == '-');
        if (exponent)
            continue;
        ok = ae - a == be - b;
        for (i = 0; ok && i < ae - a; i++)
            ok = toupper((unsigned char)a[i]) == toupper((unsigned char)b[i]);
    }
    result(ok && b == out.s + out.used, "round trip", name, line);
    free(asc.s);
    free(tok.s);
    free(out.s);
}

/* The same bytes as the original, but for the 3 bytes behind 08 (an address,
 * we write 0) and the filling byte in front of the names. */
static void same_file(const char *dir, const char *name)
{
    char path[512];
    struct text bas, want, got = {NULL, 0, 0};
    long line = 0, i;
    int ok;

    snprintf(path, sizeof path, "%s/%s", dir, name);
    load(path, ".bas", &bas);
    snprintf(path, sizeof path, "%s/original/%s", dir, name);
    load(path, ".tok", &want);
    ok = mb5_tok_make(bas.s, bas.used, collect, &got, &line) == MB5_TOK_OK &&
         got.used == want.used;
    for (i = 0; ok && i < got.used; i++) {
        if (i + 3 < got.used && !memcmp(got.s + i, "\10\0\0", 4) &&
            want.s[i] == 8)
            i += 3;
        else if (got.s[i] != want.s[i])
            ok = i > 3 && !memcmp(got.s + i - 3, "\0\0", 3) && !got.s[i];
    }
    result(ok, "tokenised file", name, line);
    free(bas.s);
    free(want.s);
    free(got.s);
}

static void constant(const char *s, int type, uint64_t bits)
{
    struct mb5_constant c;
    long n = mb5_num_constant(s, (long)strlen(s), &c);

    if (!type)
        result(n == -1, "constant", s, 0);
    else
        result(n == (long)strlen(s) && c.type == type && c.bits == bits,
               "constant", s, 0);
}

/* Random values against strtod() and strtof() of the C library. */
static void constants(void)
{
    char s[64];
    union { double d; uint64_t u; } d;
    union { float f; uint32_t u; } f;
    struct mb5_constant c;
    int i, k, ok = 1;

    constant("32767", '%', 32767);
    constant("32768", '&', 32768);
    constant("2147483648", '#', (uint64_t)0x41E00000 << 32);
    constant("&HFFFF", '%', 65535);
    constant("&17", '%', 15);
    constant("&H10000", 0, 0);
    constant("1 2", '%', 12);
    constant("2.5%", '%', 2);
    constant("3.5%", '%', 4);
    constant("40000%", 0, 0);
    constant("1E39", 0, 0);
    constant("1D309", 0, 0);
    constant("1E-60!", '!', 0);
    constant("0!", '!', 0);
    for (i = 0; i < 100000 && ok; i++) {
        d.u = 0;
        for (k = 0; k < 5; k++)
            d.u = d.u << 15 ^ (uint64_t)(rand() & 0x7FFF);
        d.u &= ~((uint64_t)1 << 63);
        if ((d.u >> 52) == 0x7FF)
            continue;
        snprintf(s, sizeof s, "%.*e#", rand() % 20, d.d);
        *strchr(s, 'e') = 'D';
        if (mb5_num_constant(s, (long)strlen(s), &c) < 0)
            continue;                            /* rounded up to infinity */
        *strchr(s, 'D') = 'e';
        d.d = strtod(s, NULL);
        ok = c.bits == d.u;
        f.u = (uint32_t)(d.u >> 7) & 0x7FFFFFFF;
        if (ok && (f.u >> 23) != 0xFF) {
            snprintf(s, sizeof s, "%.*E!", rand() % 12, (double)f.f);
            if (mb5_num_constant(s, (long)strlen(s), &c) < 0)
                continue;
            f.f = strtof(s, NULL);
            ok = c.bits == f.u;
        }
    }
    result(ok, "random constant", s, 0);
}

int main(int argc, char **argv)
{
    int i;

    if (argc > 2 && !strcmp(argv[1], "-t")) {
        for (i = 3; i < argc; i++)
            same_file(argv[2], argv[i]);
        printf("writing tokenised files: %d passed, %d failed\n", passed, failed);
        return failed != 0;
    }
    constants();

    /* measured with the original: tests/amigabasic/original/format.out */
    number(0, 1, "0");
    number(-.1, 1, "-.1");
    number(1e7, 1, "1E+07");
    number(9999999, 1, "9999999");
    number(12345678, 1, "1.234568E+07");
    number(.25, 1, ".25");
    number(10.0 / 3, 1, "3.333333");
    number(1.5e-7, 1, "1.5E-07");
    number(2.0 / 3, 0, ".6666666666666666");
    number(.01 / 3, 0, "3.333333333333334D-03");
    number(1e15, 0, "1000000000000000");
    number(1e16, 0, "1D+16");
    number(1e-16, 0, ".0000000000000001");
    number(1e-17, 0, "1D-17");
    random_numbers();
    for (i = 1; i < argc; i++)
        compare(argv[i]), round_trip(argv[i]);
    printf("tokenised programs: %d passed, %d failed\n", passed, failed);
    return failed != 0;
}
