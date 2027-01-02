/*
 * MUIBasic5 - mb5 --bmap: .fd to .bmap.
 */
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include "mb5_fd.h"
#include "bmap.h"

static void left_out(const char *name)
{
    printf("left out, BASIC cannot load its registers: %s\n", name);
}

static int ends(const char *name, const char *end)
{
    size_t n = strlen(name), k = strlen(end);

    if (n < k)
        return 0;
    for (name += n - k; *name; name++, end++)
        if ((*name >= 'A' && *name <= 'Z' ? *name + 32 : *name) != *end)
            return 0;
    return 1;
}

/* path/exec_lib.fd: exec.bmap */
static char *own_name(const char *from)
{
    const char *base = from + strlen(from);
    size_t n;
    char *to;

    while (base > from && base[-1] != '/' && base[-1] != ':' && base[-1] != '\\')
        base--;
    n = strlen(base) - (ends(base, "_lib.fd") ? 7 : ends(base, ".fd") ? 3 : 0);
    to = malloc(n + 6);
    if (to) {
        memcpy(to, base, n);
        strcpy(to + n, ".bmap");
    }
    return to;
}

int make_bmap(const char *from, const char *to)
{
    struct mb5_fd fd;
    char *text = NULL, *own = NULL;
    long length = 0;
    int error, code = 20;
    FILE *f = fopen(from, "rb");

    if (to && !ends(to, ".bmap")) {
        fprintf(stderr, "mb5: the name of the new file has to end in .bmap: %s\n", to);
        if (f)
            fclose(f);
        return 20;
    }
    if (!f || fseek(f, 0, SEEK_END) || (length = ftell(f)) < 0 || fseek(f, 0, SEEK_SET) ||
        !(text = malloc((size_t)length + 1)) ||
        fread(text, 1, (size_t)length, f) != (size_t)length) {
        fprintf(stderr, "mb5: cannot read %s\n", from);
        if (f)
            fclose(f);
        free(text);
        return 20;
    }
    fclose(f);
    error = mb5_fd_convert(text, length, &fd, left_out);
    free(text);
    if (!to)
        to = own = own_name(from);
    if (error == 2) {
        fprintf(stderr, "%s:%ld: this is no line of an .fd file\n", from, fd.line);
    } else if (error || !to) {
        fprintf(stderr, "mb5: out of memory\n");
    } else if (!fd.routines) {
        fprintf(stderr, "mb5: no routines in %s\n", from);
    } else if (!(f = fopen(to, "wb"))) {
        fprintf(stderr, "mb5: cannot write %s\n", to);
    } else {
        error = fwrite(fd.map, 1, (size_t)fd.size, f) != (size_t)fd.size;
        if (fclose(f) || error) {
            fprintf(stderr, "mb5: cannot write %s\n", to);
            remove(to);
        } else {
            printf("%s: %d routines\n", to, fd.routines);
            code = 0;
        }
    }
    free(fd.map);
    free(own);
    return code;
}
