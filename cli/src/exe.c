/*
 * MUIBasic5 - command line tool: writing programs for the Amiga.
 */
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include "exe.h"

#define HUNK_HEADER 0x3F3
#define HUNK_CODE   0x3E9
#define HUNK_END    0x3F2

const char *exe_runtime(const struct mb5_target *target)
{
    static const char *const names[2][5] = {
        {"mb5rt.000", "mb5rt.020", "mb5rt.020", "mb5rt.020", "mb5rt.020"},
        {NULL, "mb5rt.020fpu", "mb5rt.020fpu", "mb5rt.040fpu", "mb5rt.060fpu"}
    };

    return names[target->fpu != 0][target->cpu];
}

static unsigned long get(const unsigned char *s)
{
    return (unsigned long)s[0] << 24 | (unsigned long)s[1] << 16 |
           (unsigned long)s[2] << 8 | s[3];
}

static int put(FILE *f, unsigned long n)
{
    unsigned char four[4];

    four[0] = (unsigned char)(n >> 24);
    four[1] = (unsigned char)(n >> 16);
    four[2] = (unsigned char)(n >> 8);
    four[3] = (unsigned char)n;
    return fwrite(four, 1, 4, f) == 4;
}

static unsigned char *load(const char *name, long *size)
{
    FILE *f = fopen(name, "rb");
    unsigned char *data = NULL;

    if (f && !fseek(f, 0, SEEK_END) && (*size = ftell(f)) > 0 &&
        !fseek(f, 0, SEEK_SET)) {
        data = malloc((size_t)*size);
        if (data && fread(data, 1, (size_t)*size, f) != (size_t)*size) {
            free(data);
            data = NULL;
        }
    }
    if (f)
        fclose(f);
    return data;
}

int exe_write(const char *name, const char *runtime, const struct mb5_image *m)
{
    long size;
    unsigned char *rt = load(runtime, &size);
    unsigned long hunks, head;
    FILE *f;
    int good;

    if (!rt) {
        fprintf(stderr, "mb5: cannot read the runtime %s\n", runtime);
        return 20;
    }
    /* header: id, 0 names, table size, first and last hunk, sizes */
    hunks = size >= 24 ? get(rt + 8) : 0;
    head = 20 + hunks * 4;
    if (!hunks || hunks > 100 || (long)head > size || get(rt) != HUNK_HEADER ||
        get(rt + 4) || get(rt + 12) || get(rt + size - 4) != HUNK_END) {
        fprintf(stderr, "mb5: %s is no runtime\n", runtime);
        free(rt);
        return 20;
    }
    f = fopen(name, "wb");
    good = f && put(f, HUNK_HEADER) && put(f, 0) && put(f, hunks + 1) &&
           put(f, 0) && put(f, hunks) &&
           fwrite(rt + 20, 4, hunks, f) == hunks &&
           put(f, (unsigned long)m->size / 4) &&
           fwrite(rt + head, 1, (size_t)size - head, f) == (size_t)size - head &&
           put(f, HUNK_CODE) && put(f, (unsigned long)m->size / 4) &&
           fwrite(m->data, 1, (size_t)m->size, f) == (size_t)m->size &&
           put(f, HUNK_END);
    if (f && fclose(f))
        good = 0;
    free(rt);
    if (!good)
        fprintf(stderr, "mb5: cannot write %s\n", name);
    return good ? 0 : 20;
}
