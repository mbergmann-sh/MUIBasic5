/*
 * MUIBasic5 - command line tool: files for the preprocessor.
 *
 * #include "name" is looked for as written, then where the file with the line
 * is, then like #include <name>: in the directories of -I, then in ACEinclude:
 * if there is such an assign.
 */
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include "mb5_sys.h"
#include "pre.h"

enum { MOST = 32 };

static const char *directory[MOST + 1], *names[MOST + 1];
static int directories, defines;

int pre_directory(const char *s)
{
    if (directories == MOST)
        return 0;
    directory[directories++] = s;
    return 1;
}

int pre_define(const char *s)
{
    if (defines == MOST)
        return 0;
    names[defines++] = s;
    return 1;
}

/* directory has length characters. Returns 0 if there is no such file. */
static int try_file(const char *place, size_t length, const char *wanted,
                    struct source *to, char **name)
{
    int slash = length && place[length - 1] != '/' && place[length - 1] != ':';
    char *full = malloc(length + strlen(wanted) + 2);
    FILE *f;

    if (!full)
        return 0;
    memcpy(full, place, length);
    strcpy(full + length, slash ? "/" : "");
    strcat(full, wanted);
    f = fopen(full, "rb");
    if (f) {
        fclose(f);
        if (!source_load(to, full)) {
            *name = full;
            return 1;
        }
    }
    free(full);
    return 0;
}

static int read_file(void *ctx, const char *wanted, int system, const char *from,
                     char **text, long *length, char **name)
{
    struct source s = {NULL, 0};
    const char *end = from + strlen(from);
    int found = 0, i;

    (void)ctx;
    if (!system) {
        while (end > from && end[-1] != '/' && end[-1] != ':')
            end--;
        found = try_file("", 0, wanted, &s, name) ||
                (end > from && try_file(from, (size_t)(end - from), wanted, &s, name));
    }
    for (i = 0; !found && i < directories; i++)
        found = try_file(directory[i], strlen(directory[i]), wanted, &s, name);
    if (!found && sys_assign("ACEinclude"))
        found = try_file("ACEinclude:", 11, wanted, &s, name);
    *text = s.s;
    *length = s.length;
    return found;
}

const char *pre_file(const struct where *w, long line)
{
    long file = MB5_LINE_FILE(line);

    if (w->pre && file > 0 && file < w->pre->files)
        return w->pre->file[file];
    return *w->name ? w->name : "program";
}

int pre_source(struct source *to, struct mb5_pre *p, const struct source *from,
               const char *name, int dialect)
{
    static const struct mb5_pre_files files = {read_file, NULL};
    struct where w;

    memset(p, 0, sizeof *p);
    *to = *from;
    if (dialect == MB5_AMIGABASIC)
        return 1;
    if (mb5_preprocess(p, from->s, from->length, name, names, &files)) {
        to->s = p->text;
        to->length = p->length;
        return 1;
    }
    w.name = name;
    w.pre = p;
    fprintf(stderr, "%s:%ld: %s", pre_file(&w, p->line), MB5_LINE(p->line), p->error);
    if (p->detail) {
        fputs(" ", stderr);
        fputs(p->detail, stderr);
    }
    fputc('\n', stderr);
    return 0;
}
