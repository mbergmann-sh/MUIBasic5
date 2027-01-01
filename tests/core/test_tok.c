/*
 * Tests the reader for tokenised programs.
 *
 *   test_tok NAME...    compare the listing of NAME.tok with NAME.asc, the text
 *                       saved by the original
 */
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

int main(int argc, char **argv)
{
    int i;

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
        compare(argv[i]);
    printf("tokenised programs: %d passed, %d failed\n", passed, failed);
    return failed != 0;
}
