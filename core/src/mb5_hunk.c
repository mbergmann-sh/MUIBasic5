/*
 * MUIBasic5 - object files and libraries of AmigaOS (hunks), for EXTERNAL and ASSEM.
 * The numbers are those of <dos/doshunks.h>.
 */
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include "mb5_asm.h"

enum {
    H_UNIT = 999, H_NAME, H_CODE, H_DATA, H_BSS, H_RELOC32, H_RELOC16, H_RELOC8, H_EXT,
    H_SYMBOL, H_DEBUG, H_END, H_HEADER, H_DREL32 = 1015, H_DREL16, H_DREL8, H_LIB, H_INDEX,
    H_RELOC32SHORT, H_RELRELOC32, H_ABSRELOC16
};
enum {
    X_DEF = 1, X_ABS, X_RES, X_REF32 = 129, X_COMMON, X_REF16, X_REF8, X_DEXT32, X_DEXT16,
    X_DEXT8, X_RELREF32, X_RELCOMMON, X_ABSREF16, X_ABSREF8
};
#define HUNKS 256

struct in {
    struct mb5_machine  *m;
    const unsigned char *data;
    long                 at, end;                /* in LONGs */
    long                 base[HUNKS];
    int                  hunks;
};

static int wrong(struct in *f, const char *why, const char *name)
{
    if (!*f->m->message)
        snprintf(f->m->message, sizeof f->m->message, "%s%s%s", why, *name ? ": " : "", name);
    return 0;
}

static int broken(struct in *f) { return wrong(f, "this is no complete object file", ""); }

static unsigned long get(const unsigned char *p, int size)
{
    unsigned long n = 0;

    while (size--)
        n = n << 8 | *p++;
    return n;
}

static long whole(const unsigned char *p, int size)
{
    unsigned long n = get(p, size);

    return size == 1 ? (long)(signed char)n : size == 2 ? (long)(short)n : (long)(int)(unsigned)n;
}

/* The next LONG; behind the end 0. */
static unsigned long next(struct in *f)
{
    return f->at < f->end ? get(f->data + 4 * f->at++, 4) : 0;
}

static int skip(struct in *f, unsigned long longs)
{
    if (longs > (unsigned long)(f->end - f->at))
        return broken(f);
    f->at += (long)longs;
    return 1;
}

/* A name of so many LONGs, with zeros at its end. */
static int name(struct in *f, unsigned long longs, char *to)
{
    const unsigned char *s = f->data + 4 * f->at;
    size_t n = 0;

    if (!skip(f, longs))
        return 0;
    while (n < longs * 4 && s[n])
        n++;
    if (n >= MB5_ASM_NAME) {
        memcpy(to, s, MB5_ASM_NAME - 1);
        to[MB5_ASM_NAME - 1] = '\0';
        return wrong(f, "the name is too long", to);
    }
    memcpy(to, s, n);
    to[n] = '\0';
    return 1;
}

static int define(struct in *f, const char *what, long v, int state)
{
    int i = mb5_symbol_make(f->m, what);
    struct mb5_symbol *s;

    if (i < 0)
        return 0;
    s = &f->m->symbol[i];
    if (s->state && !(s->state == state && s->value == v))
        return wrong(f, "two files have this name", what);
    s->value = v;
    s->state = (unsigned char)state;
    s->public = 1;
    return 1;
}

/* A place in hunk h that needs a symbol (-1: only the address) */
static int refer(struct in *f, int h, unsigned long offset, int symbol, long more, int kind)
{
    static const int sizes[] = {4, 2, 1, 4, 2, 1};
    long at = f->base[h] + (long)offset;

    if (offset > 0x1000000 || at + sizes[kind] > f->m->size)
        return broken(f);
    return mb5_machine_ref(f->m, at, symbol, more + whole(f->m->data + at, sizes[kind]), kind, 0);
}

static int relocations(struct in *f, int h, int kind, int narrow)
{
    unsigned long count, i, target, offset;
    long half = f->at * 2;
    const unsigned char *d = f->data;

    for (;;) {
        if (narrow ? half >= f->end * 2 : f->at >= f->end)
            return broken(f);
        count = narrow ? get(d + 2 * half++, 2) : next(f);
        if (!count)
            break;
        if (narrow ? half >= f->end * 2 : f->at >= f->end)
            return broken(f);
        target = narrow ? get(d + 2 * half++, 2) : next(f);
        if (target >= (unsigned long)f->hunks)
            return broken(f);
        for (i = 0; i < count; i++) {
            if (narrow ? half >= f->end * 2 : f->at >= f->end)
                return broken(f);
            offset = narrow ? get(d + 2 * half++, 2) : next(f);
            if (!refer(f, h, offset, -1, f->base[target], kind))
                return 0;
        }
    }
    if (narrow)
        f->at = (half + 1) / 2;
    return 1;
}

/* HUNK_EXT of hunk h, or NULL for the first look: then only what it defines counts.
 * wanted: set if it defines a name that somebody is waiting for. */
static int names(struct in *f, int h, int *wanted)
{
    char s[MB5_ASM_NAME];
    unsigned long n, count, size, i, kind;
    int symbol, at, ref;

    while ((n = next(f)) != 0) {
        kind = n >> 24;
        if (!name(f, n & 0xFFFFFF, s))
            return 0;
        if (kind < 128) {
            n = next(f);
            if (kind != X_DEF && kind != X_ABS && kind != X_RES)
                continue;
            if (wanted) {
                at = mb5_symbol_find(f->m, s);
                if (at >= 0 && !f->m->symbol[at].state)
                    *wanted = 1;
            } else if (!define(f, s, (long)(int)(unsigned)n + (kind == X_DEF ? f->base[h] : 0),
                               kind == X_DEF ? MB5_SYM_PLACE : MB5_SYM_NUMBER)) {
                return 0;
            }
            continue;
        }
        size = kind == X_COMMON || kind == X_RELCOMMON ? next(f) : 0;
        count = next(f);
        if (wanted) {
            if (!skip(f, count))
                return 0;
            continue;
        }
        switch (kind) {
        case X_REF32: case X_COMMON:  ref = MB5_REF_32; break;
        case X_REF16:                 ref = MB5_REF_PC16; break;
        case X_REF8:                  ref = MB5_REF_PC8; break;
        case X_RELREF32: case X_RELCOMMON: ref = MB5_REF_PC32; break;
        case X_ABSREF16:              ref = MB5_REF_16; break;
        case X_ABSREF8:               ref = MB5_REF_8; break;
        default: return wrong(f, "code for a small data model is not possible", s);
        }
        symbol = mb5_symbol_make(f->m, s);
        if (symbol < 0)
            return 0;
        if (size > (unsigned long)f->m->symbol[symbol].common)
            f->m->symbol[symbol].common = (long)size;
        for (i = 0; i < count; i++) {
            if (f->at >= f->end)
                return broken(f);
            if (!refer(f, h, next(f), symbol, 0, ref))
                return 0;
        }
    }
    return 1;
}

/* Goes through a unit from f->at to the next one. round 0: does somebody need it?
 * 1: takes the sections, 2: what they refer to. */
static int unit(struct in *f, int round, int *wanted)
{
    unsigned long type, n, k;
    int h = -1;
    char s[MB5_ASM_NAME];
    long at;

    f->hunks = round == 2 ? f->hunks : 0;
    while (f->at < f->end) {
        type = next(f);
        k = type & 0x3FFFFFFF;
        if (k == H_UNIT) {
            f->at--;
            return 1;
        }
        switch (k) {
        case H_NAME:
            if (!skip(f, next(f)))
                return 0;
            break;
        case H_CODE: case H_DATA: case H_BSS:
            n = type >> 30 == 3 ? (next(f) >> 1 & 1) : type >> 30 == 1;
            if (round == 1 && n)                 /* 3: the kind of memory has its own LONG */
                f->m->chip = 1;
            n = next(f) & 0x3FFFFFFF;
            if (++h >= HUNKS)
                return wrong(f, "there are too many sections", "");
            at = f->at;
            if (k != H_BSS && !skip(f, n))
                return 0;
            if (round == 1) {
                f->base[f->hunks++] = f->m->size;
                if (!mb5_machine_zeros(f->m, (long)(n > 0x400000 ? 0x400001 : n) * 4))
                    return 0;
                if (k != H_BSS && n)
                    memcpy(f->m->data + f->base[h], f->data + 4 * at, n * 4);
            }
            break;
        case H_RELOC32: case H_RELOC16: case H_RELOC8: case H_RELOC32SHORT:
        case H_RELRELOC32: case H_ABSRELOC16:
            if (h < 0)
                return broken(f);
            if (round == 2) {
                if (!relocations(f, h, k == H_RELOC16 ? MB5_REF_PC16 : k == H_RELOC8 ? MB5_REF_PC8
                                     : k == H_RELRELOC32 ? MB5_REF_PC32
                                     : k == H_ABSRELOC16 ? MB5_REF_16 : MB5_REF_32,
                                 k == H_RELOC32SHORT))
                    return 0;
            } else if (k == H_RELOC32SHORT) {
                at = f->at * 2;
                while (at < f->end * 2 && (n = get(f->data + 2 * at, 2)) != 0)
                    at += (long)n + 2;
                if (at >= f->end * 2)
                    return broken(f);
                f->at = (at + 2) / 2;
            } else {
                while ((n = next(f)) != 0)
                    if (!skip(f, 1) || !skip(f, n))
                        return 0;
            }
            break;
        case H_EXT:
            if (h < 0)
                return broken(f);
            if (round == 1) {                    /* only skipped */
                int nobody = 0;

                if (!names(f, h, &nobody))
                    return 0;
            } else if (!names(f, h, round ? NULL : wanted)) {
                return 0;
            }
            break;
        case H_SYMBOL:
            while ((n = next(f)) != 0)
                if (!name(f, n & 0xFFFFFF, s) || !skip(f, 1))
                    return 0;
            break;
        case H_DEBUG:
            if (!skip(f, next(f)))
                return 0;
            break;
        case H_END:
            break;
        case H_HEADER:
            return wrong(f, "this is a program and no object file", "");
        case H_LIB: case H_INDEX:
            return wrong(f, "this kind of library is not possible", "");
        case H_DREL32: case H_DREL16: case H_DREL8:
            return wrong(f, "code for a small data model is not possible", "");
        default:
            return broken(f);
        }
    }
    return 1;
}

static int take_unit(struct in *f, long start)
{
    int nobody = 0;

    f->at = start;
    if (!unit(f, 1, &nobody))
        return 0;
    f->at = start;
    return unit(f, 2, &nobody);
}

int mb5_object(struct mb5_machine *m, const unsigned char *data, long size)
{
    struct in f;
    long at, start;
    int units = 0, wanted = 0, again;

    memset(&f, 0, sizeof f);
    f.m = m;
    f.data = data;
    f.end = size / 4;
    if (!mb5_machine_zeros(m, 0))
        return 0;
    if (size < 8 || (get(data, 4) != H_UNIT && get(data, 4) != H_LIB && get(data, 4) != H_HEADER))
        return wrong(&f, "this is no object file", "");
    if (get(data, 4) != H_UNIT)
        return unit(&f, 0, &wanted);
    for (at = 0; at < f.end; ) {                 /* how many are there? */
        f.at = at + 1;
        wanted = 0;
        if (!skip(&f, next(&f)) || !unit(&f, 0, &wanted))
            return 0;
        at = f.at;
        units++;
    }
    if (units == 1) {
        f.at = 1;
        skip(&f, next(&f));
        return take_unit(&f, f.at);
    }
    do {                                         /* what one brings may need others */
        again = 0;
        for (at = 0; at < f.end; at = f.at) {
            f.at = at + 1;
            skip(&f, next(&f));
            start = f.at;
            wanted = 0;
            if (!unit(&f, 0, &wanted))
                return 0;
            if (wanted) {
                at = f.at;
                if (!take_unit(&f, start))
                    return 0;
                f.at = at;
                again = 1;
            }
        }
    } while (again);
    return 1;
}
