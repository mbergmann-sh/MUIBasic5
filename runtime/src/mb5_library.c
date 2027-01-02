/*
 * MUIBasic5 - LIBRARY and CALL of routines outside of BASIC. Errors as measured
 * with lib1.bas to lib5.bas in the original.
 *
 * A .bmap file has for each routine its name and a 0, the offset in two bytes, one
 * byte for each argument (1 to 8 for d0 to d7, 9 to 13 for a0 to a4) and a 0.
 */
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include "mb5_library.h"
#include "mb5_code.h"
#include "mb5_screen.h"

#define PLACES 16
#define OPEN   5                        /* at the same time in AmigaBASIC */

/* A closed one is kept, because the error is another one then. */
static struct library {
    char           name[40];            /* without .library */
    unsigned char *map;
    long           size;
    void          *base;
} library[PLACES];

static int upper(int c) { return c >= 'a' && c <= 'z' ? c - 32 : c; }

static int alike(const char *a, const char *b)
{
    for (; *a && upper((unsigned char)*a) == upper((unsigned char)*b); a++, b++)
        ;
    return !*a && !*b;
}

/* ------------------------------------------------------------- .bmap --- */

static const unsigned char *search(const unsigned char *map, long size, const char *name)
{
    const unsigned char *p = map, *end = map + size, *entry;

    while (p < end) {
        entry = memchr(p, 0, (size_t)(end - p));
        if (!entry || end - entry < 4)
            return NULL;
        if (alike((const char *)p, name))
            return entry + 1;
        p = memchr(entry + 3, 0, (size_t)(end - entry - 3));
        if (!p)
            return NULL;
        p++;
    }
    return NULL;
}

const unsigned char *mb5_bmap_find(const unsigned char *map, long size, const char *name)
{
    const unsigned char *p = search(map, size, name);
    char other[64];

    if (p || strlen(name) > sizeof other - 2)
        return p;
    other[0] = 'x';
    strcpy(other + 1, name + (*name == '_'));
    p = search(map, size, other);
    return p || *name != '_' ? p : search(map, size, name + 1);
}

static unsigned char *read_map(const char *place, const char *name, long *size)
{
    char path[256];
    unsigned char *map = NULL;
    FILE *f;
    long n = 0;

    if (strlen(place) + strlen(name) + 6 > sizeof path)
        return NULL;
    strcpy(path, place);
    strcat(path, name);
    strcat(path, ".bmap");
    nat_quiet(1);
    f = fopen(path, "rb");
    nat_quiet(0);
    if (!f)
        return NULL;
    if (!fseek(f, 0, SEEK_END) && (n = ftell(f)) > 0 && !fseek(f, 0, SEEK_SET) &&
        (map = malloc((size_t)n)) != NULL && fread(map, 1, (size_t)n, f) != (size_t)n) {
        free(map);
        map = NULL;
    }
    *size = n;
    fclose(f);
    return map;
}

/* --------------------------------------------------- open and close --- */

static void forget(struct library *l)
{
    if (l->base)
        nat_close(l->base);
    free(l->map);
    memset(l, 0, sizeof *l);
}

static int open_library(const char *wanted, int ace)
{
    static const char *const places[] = {"LIBS:", "ACEbmaps:", "PROGDIR:bmaps/"};
    char name[200], full[60];
    const char *base;
    struct library *l, *place = NULL;
    unsigned char *map;
    long size = 0, n = (long)strlen(wanted);
    int i, open = 0, bare;

    if (n > 190)
        return 53;
    strcpy(name, wanted);
    if (n > 8 && alike(name + n - 8, ".library"))
        name[n - 8] = 0;
    else if (ace && n > 5 && alike(name + n - 5, ".bmap"))
        name[n - 5] = 0;
    bare = !ace && !strcmp(name, wanted);
    for (base = name + strlen(name); base > name && base[-1] != '/' && base[-1] != ':'; base--)
        ;
    if (!*base || strlen(base) >= sizeof l->name)
        return 53;
    for (i = 0, l = library; i < PLACES; i++, l++) {
        open += l->base != NULL;
        if (l->map && alike(l->name, base)) {
            if (l->base)
                return 0;
            forget(l);                           /* another file perhaps */
        }
    }
    map = read_map("", name, &size);
    for (i = 0; !map && i < 3; i++)
        map = read_map(places[i], base, &size);
    if (!map)
        return 53;
    for (i = 0, l = library; i < PLACES; i++, l++)
        if (!l->base && (!place || (place->map && !l->map)))
            place = l;
    if (!place || (!ace && open >= OPEN)) {
        free(map);
        return 67;
    }
    forget(place);
    strcpy(place->name, base);
    place->map = map;
    place->size = size;
    strcpy(full, base);
    if (!bare)
        strcat(full, ".library");
    nat_quiet(1);
    place->base = nat_open(full);
    nat_quiet(0);
    if (!place->base) {
        forget(place);
        return 53;
    }
    return 0;
}

static void close_library(const char *wanted)
{
    size_t n = wanted ? strlen(wanted) : 0;
    struct library *l;

    if (n > 8 && alike(wanted + n - 8, ".library"))
        n -= 8;
    else if (n > 5 && alike(wanted + n - 5, ".bmap"))
        n -= 5;
    for (l = library; l < library + PLACES; l++)
        if (l->base && (!wanted || (strlen(l->name) == n && upper(*wanted) == upper(*l->name) &&
                                    !memcmp(l->name + 1, wanted + 1, n - 1)))) {
            nat_close(l->base);
            l->base = NULL;
        }
}

int lib_statement(int form, const struct mb5_arg *a, int count)
{
    int error;

    if (count && a[0].type != '$')
        return 13;
    if (MB5_WORD(form) == MB5_K_CLOSE) {
        close_library(count ? a[0].s : NULL);
        return 0;
    }
    error = open_library(a[0].s, form & MB5_STEP1);
    return form & MB5_STEP2 ? 0 : error;         /* only mentioned in DECLARE */
}

void lib_done(void)
{
    int i;

    for (i = 0; i < PLACES; i++)
        forget(&library[i]);
}

/* -------------------------------------------------------------- CALL --- */

static const unsigned char *find(const char *name, int open, struct library **in)
{
    const unsigned char *p;

    for (*in = library; *in < library + PLACES; ++*in)
        if ((*in)->map && !(*in)->base == !open &&
            (p = mb5_bmap_find((*in)->map, (*in)->size, name)) != NULL)
            return p;
    return NULL;
}

/* ACE knows the routines of these libraries without LIBRARY. */
static const unsigned char *find_standard(const char *name, struct library **in)
{
    static const char *const standard[] = {"dos", "intuition", "graphics", "exec",
        "mathieeesingbas", "mathieeesingtrans", "translator"};
    const unsigned char *p;
    unsigned i;

    for (i = 0; i < sizeof standard / sizeof *standard; i++)
        if (!open_library(standard[i], 1) && (p = find(name, 1, in)) != NULL)
            return p;
    return NULL;
}

/* What a program for MUI needs is known without .bmap and LIBRARY, in ACE and MB5.
 * The numbers are those of the .fd files. */
static const struct { const char *library; int size; const char *map; } known[] = {
#define KNOWN(library, map) {library, sizeof map, map}
    KNOWN("muimaster", "MUI_NewObjectA\0\377\342\11\12\0"
                       "MUI_DisposeObject\0\377\334\11\0"
                       "MUI_RequestA\0\377\326\1\2\3\11\12\13\14\0"
                       "MUI_Error\0\377\276\0"
                       "MUI_MakeObjectA\0\377\210\1\11"),
    KNOWN("intuition", "SetAttrsA\0\375\170\11\12\0"
                       "GetAttr\0\375\162\1\11\12"),
    KNOWN("utility",   "CallHookPkt\0\377\232\11\13\12"),
    KNOWN("exec",      "xWait\0\376\302\1\0"
                       "SetSignal\0\376\316\1\2\0"
                       "CopyMem\0\375\220\11\12\1")
};

static const unsigned char *find_known(const char *name, struct library **in)
{
    const unsigned char *map, *p;
    struct library *l, *place;
    char full[40];
    unsigned i;

    for (i = 0; i < sizeof known / sizeof *known; i++) {
        map = (const unsigned char *)known[i].map;
        if (!(p = mb5_bmap_find(map, known[i].size, name)))
            continue;
        strcpy(full, known[i].library);
        strcat(full, ".library");
        for (l = library, place = NULL; l < library + PLACES; l++) {
            if (l->base && !strcmp(l->name, full) && l->size == known[i].size)
                break;
            if (!l->base && (!place || (place->map && !l->map)))
                place = l;
        }
        if (l == library + PLACES) {
            if (!(l = place))
                return NULL;
            forget(l);
            l->map = malloc(known[i].size);      /* like one from a file */
            if (!l->map)
                return NULL;
            memcpy(l->map, map, known[i].size);
            l->size = known[i].size;
            strcpy(l->name, full);               /* with .library no LIBRARY finds it */
            nat_quiet(1);
            l->base = nat_open(full);
            nat_quiet(0);
            if (!l->base) {
                forget(l);
                return NULL;
            }
        }
        *in = l;
        return p;
    }
    return NULL;
}

int lib_call(const char *name, int flags, long address, const long *arg, int count,
             long *result)
{
    long reg[MB5_REGISTERS];
    const unsigned char *p;
    struct library *in;
    int offset, i;

    result[0] = result[1] = 0;
    p = find(name, 1, &in);
    if (!p && (flags & MB5_OUT_ACE) && !address)
        p = find_known(name, &in);
    if (!p && (flags & MB5_OUT_ACE) && !address)
        p = find_standard(name, &in);
    if (!p) {
        if (address) {
            nat_code(address, arg, count);
            scr_changed();
            return 0;
        }
        return find(name, 0, &in) ? 52 : flags & MB5_OUT_FUNCTION ? 5 : 35;
    }
    memset(reg, 0, sizeof reg);
    offset = p[0] << 8 | p[1];
    if (offset > 32767)
        offset -= 65536;
    for (i = 0, p += 2; *p; i++, p++) {
        if (i >= count || *p > MB5_REGISTERS)
            return 5;                            /* the original crashes */
        reg[*p - 1] = arg[i];
    }
    nat_library(in->base, offset, reg, result);
    scr_changed();
    return 0;
}
