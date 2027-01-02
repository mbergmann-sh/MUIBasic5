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
#include "mb5_library.h"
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

/* Like #include "name" */
static int read_object(const char *wanted, const char *from, struct mb5_object_file *to)
{
    char *full = malloc(strlen(from) + strlen(wanted) + 1);
    const char *end = from + strlen(from);
    unsigned char *data = NULL;
    FILE *f;
    long size = 0;

    if (!full)
        return 0;
    while (end > from && end[-1] != '/' && end[-1] != ':')
        end--;
    strcpy(full, wanted);
    f = fopen(full, "rb");
    if (!f && end > from) {
        sprintf(full, "%.*s%s", (int)(end - from), from, wanted);
        f = fopen(full, "rb");
    }
    if (f && !fseek(f, 0, SEEK_END) && (size = ftell(f)) > 0 && !fseek(f, 0, SEEK_SET) &&
        (data = malloc((size_t)size)) != NULL && fread(data, 1, (size_t)size, f) != (size_t)size) {
        free(data);
        data = NULL;
    }
    if (f)
        fclose(f);
    if (!data) {
        free(full);
        return 0;
    }
    to->name = full;
    to->data = data;
    to->size = size;
    return 1;
}

static int word_here(const char **s, const char *end, const char *word)
{
    const char *p = *s;

    for (; *word; word++, p++)
        if (p == end || (*p >= 'A' && *p <= 'Z' ? *p + 32 : *p) != *word)
            return 0;
    if (p == end || (*p != ' ' && *p != '\t'))
        return 0;
    while (p < end && (*p == ' ' || *p == '\t'))
        p++;
    *s = p;
    return 1;
}

int pre_objects(struct mb5_machine_files *to, const struct source *text, const char *name)
{
    const char *s = text->s, *all = s + text->length, *end, *from;
    struct mb5_object_file *more;
    char *wanted;
    long line = 0;
    int found;

    for (; s < all; s = end + 1) {
        line++;
        end = memchr(s, '\n', (size_t)(all - s));
        if (!end)
            end = all;
        while (s < end && (*s == ' ' || *s == '\t'))
            s++;
        if (!word_here(&s, end, "rem") || !word_here(&s, end, "#using"))
            continue;
        for (from = s; s < end && *s != ' ' && *s != '\t' && *s != '\r'; s++)
            ;
        wanted = malloc((size_t)(s - from) + 1);
        more = realloc((void *)to->file, (size_t)(to->files + 1) * sizeof *more);
        if (more)
            to->file = more;
        if (!wanted || !more) {
            free(wanted);
            fputs("mb5: not enough memory\n", stderr);
            return 0;
        }
        memcpy(wanted, from, (size_t)(s - from));
        wanted[s - from] = '\0';
        nat_quiet(1);
        found = read_object(wanted, name, &more[to->files]);
        nat_quiet(0);
        if (!found) {
            fprintf(stderr, "%s:%ld: cannot read %s\n", *name ? name : "program", line, wanted);
            free(wanted);
            return 0;
        }
        free(wanted);
        to->files++;
    }
    return 1;
}

void pre_objects_free(struct mb5_machine_files *files)
{
    int i;

    for (i = 0; i < files->files; i++) {
        free((void *)files->file[i].name);
        free((void *)files->file[i].data);
    }
    free((void *)files->file);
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
