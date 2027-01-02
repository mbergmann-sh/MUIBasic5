/*
 * MUIBasic5 - command line tool: running programs, direct mode.
 */
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include "mb5_host.h"
#include "mb5_screen.h"
#include "mb5_tok.h"
#include "debug.h"
#include "exe.h"
#include "pre.h"
#include "run.h"

/* A program with all that belongs to it. The code needs neither tree nor text,
 * but SAVE, LIST and CHAIN MERGE need the text. */
struct loaded {
    struct source      text;
    struct mb5_program code;
};

struct session {
    struct mb5_vm *vm;
    struct loaded *now;
    char          *name;         /* file of the program, "" if there is none */
    int            dialect;      /* 0: from the name */
};

static int to_stdout(void *ctx, const char *s, long length)
{
    (void)ctx;
    return fwrite(s, 1, (size_t)length, stdout) == (size_t)length;
}

static int to_file(void *ctx, const char *s, long length)
{
    return fwrite(s, 1, (size_t)length, ctx) == (size_t)length;
}

static void unload(struct loaded *p)
{
    if (!p)
        return;
    mb5_program_free(&p->code);
    free(p->text.s);
    free(p);
}

static int set_name(struct session *s, const char *name)
{
    char *copy = malloc(strlen(name) + 1);

    if (!copy)
        return 0;
    strcpy(copy, name);
    free(s->name);
    s->name = copy;
    return 1;
}

static void warn(void *ctx, const struct mb5_error *e)
{
    long length;
    const char *detail = mb5_error_detail(e, &length);

    fprintf(stderr, "%s:%ld:%ld: %s ", pre_file(ctx, e->line), MB5_LINE(e->line), e->column,
            mb5_error_text(e->code));
    if (detail)
        fwrite(detail, 1, (size_t)length, stderr);
    fputc('\n', stderr);
}

/* Makes the code. direct is a line for direct mode or NULL. As in AmigaBASIC
 * most errors count only when their line is reached; a warning comes now,
 * unless there is a direct line. Returns an exit code. */
static int compile(struct loaded *p, const char *name, int dialect,
                   const char *direct, const struct mb5_program *before,
                   const struct mb5_target *target)
{
    static const int cpu[] = {0, 20, 30, 40, 60};
    struct mb5_machine_files files;
    mb5_report report = direct ? NULL : warn;
    struct mb5_tree tree, line;
    struct mb5_node *n;
    struct source ready;
    struct mb5_pre pre;
    struct where where;
    int good;

    mb5_program_free(&p->code);
    if (!pre_source(&ready, &pre, &p->text, name, dialect)) {
        mb5_pre_free(&pre);
        return 10;
    }
    where.name = name;
    where.pre = &pre;
    memset(&files, 0, sizeof files);
    files.cpu = target ? cpu[target->cpu] : 60;
    files.fpu = !target || target->fpu;
    if (dialect != MB5_AMIGABASIC && !pre_objects(&files, &p->text, name)) {
        pre_objects_free(&files);
        mb5_pre_free(&pre);
        return 10;
    }
    mb5_parse(&tree, ready.s, ready.length, dialect, report, &where);
    memset(&line, 0, sizeof line);
    if (direct && tree.root) {
        mb5_parse(&line, direct, (long)strlen(direct), dialect, NULL, NULL);
        if (!line.root || line.hard) {
            tree.hard++;
        } else {
            for (n = tree.root->child; n->next; n = n->next)
                ;
            n->next = line.root;
        }
    }
    tree.machine = &files;
    if (tree.root && !tree.hard)
        mb5_check(&tree, report, &where);
    good = tree.root && !tree.hard &&
           mb5_generate(&p->code, &tree, line.root, before, report, &where) &&
           mb5_program_files(&p->code, pre.file, pre.files);
    mb5_tree_free(&line);
    mb5_tree_free(&tree);
    mb5_pre_free(&pre);
    pre_objects_free(&files);
    return good ? 0 : 10;
}

int run_code(const char *name, int dialect)
{
    struct loaded *p = calloc(1, sizeof *p);
    int result = p ? source_load(&p->text, name) : 20;

    if (!result)
        result = compile(p, name, source_dialect(name, dialect), NULL, NULL, NULL);
    if (!result)
        mb5_program_dump(&p->code, to_stdout, NULL);
    unload(p);
    return result;
}

int run_compile(const char *name, int dialect, const struct mb5_target *target,
                const char *directory, const char *to)
{
    struct loaded *p = calloc(1, sizeof *p);
    struct mb5_image image;
    const char *file = exe_runtime(target);
    size_t length = strlen(directory);
    char *runtime = malloc(length + strlen(file) + 2);
    int result = p && runtime ? source_load(&p->text, name) : 20;

    if (!result)
        result = compile(p, name, source_dialect(name, dialect), NULL, NULL, target);
    if (!result) {
        strcpy(runtime, directory);
        if (length && directory[length - 1] != '/' && directory[length - 1] != ':')
            strcat(runtime, "/");
        strcat(runtime, file);
        if (mb5_compile(&p->code, target, &image)) {
            result = exe_write(to, runtime, &image);
        } else {
            fputs("mb5: not enough memory\n", stderr);
            result = 20;
        }
        free(image.data);
    }
    free(runtime);
    unload(p);
    return result;
}

/* ------------------------------------------------------ lines of text --- */

static long line_end(const struct source *t, long at)
{
    while (at < t->length && t->s[at] != '\n')
        at++;
    return at < t->length ? at + 1 : at;
}

static int upper(int c) { return c >= 'a' && c <= 'z' ? c - 32 : c; }

/* Number at the start of a line, or -1. */
static long line_number(const char *s, long length)
{
    long n = -1, i;

    for (i = 0; i < length && (s[i] == ' ' || s[i] == '\t'); i++)
        ;
    for (; i < length && s[i] >= '0' && s[i] <= '9' && n < 10000000L; i++)
        n = (n < 0 ? 0 : n) * 10 + s[i] - '0';
    return n;
}

/* Start of the line with a label or number, -1 if there is none. */
static long find_line(const struct source *t, const char *label, long length)
{
    long at, i, k, number = line_number(label, length);

    for (at = 0; at < t->length; at = line_end(t, at)) {
        if (number >= 0) {
            if (line_number(t->s + at, t->length - at) == number)
                return at;
            continue;
        }
        for (i = at; i < t->length && (t->s[i] == ' ' || t->s[i] == '\t'); i++)
            ;
        for (k = 0; k < length && i < t->length &&
                    upper((unsigned char)t->s[i]) ==
                    upper((unsigned char)label[k]); i++, k++)
            ;
        while (i < t->length && t->s[i] == ' ')
            i++;
        if (k == length && i < t->length && t->s[i] == ':')
            return at;
    }
    return -1;
}

/* Replaces the text from..to. Returns 0 without memory. */
static int replace(struct source *t, long from, long to, const char *s, long length)
{
    int line = from && t->s[from - 1] != '\n';       /* the last one is open */
    long size = t->length - (to - from) + length + line;
    char *text = malloc((size_t)size + 1);

    if (!text)
        return 0;
    if (from)
        memcpy(text, t->s, (size_t)from);
    if (line)
        text[from] = '\n';
    memcpy(text + from + line, s, (size_t)length);
    if (t->length > to)
        memcpy(text + from + line + length, t->s + to, (size_t)(t->length - to));
    free(t->s);
    t->s = text;
    t->length = size;
    return 1;
}

/* ------------------------------------------------------------ programs --- */

static int save(void *ctx, const char *name, int format)
{
    const struct session *s = ctx;
    const struct source *t = &s->now->text;
    FILE *f;
    long line;
    int good;

    if (!name)
        name = s->name;
    if (!*name)
        return 64;
    if (format == 'P')
        return 73;
    f = fopen(name, "wb");
    if (!f)
        return 53;
    good = format == 'A' ? to_file(f, t->s, t->length)
         : mb5_tok_make(t->s, t->length, to_file, f, &line) == MB5_TOK_OK;
    return fclose(f) || !good ? 57 : 0;
}

/* Gets the program CHAIN or RUN wants, compiles and loads it. */
static int follow(struct session *s)
{
    const struct mb5_chain *c = mb5_vm_chain(s->vm);
    struct loaded *p = calloc(1, sizeof *p);
    struct source add = {NULL, 0};
    const char *name = c->name ? c->name : s->name;
    char *copy = malloc(strlen(name) + 1);       /* loading forgets c->name */
    long from, to;
    int result = 0, merge = c->merge || !c->name, other = c->name && !merge, error;

    if (!p || !copy) {
        free(p);
        free(copy);
        return 20;
    }
    name = strcpy(copy, name);
    if (c->name)
        result = source_load(merge ? &add : &p->text, name);
    if (!result && merge) {
        p->text.s = NULL;
        if (!replace(&p->text, 0, 0, s->now->text.s, s->now->text.length))
            result = 20;
    }
    if (!result && c->merge) {
        if (c->from) {
            from = find_line(&p->text, c->from, (long)strlen(c->from));
            to = find_line(&p->text, c->to, (long)strlen(c->to));
            if (from < 0 || to < from) {
                fprintf(stderr, "%s: no lines to delete\n", s->name);
                result = 10;
            } else {
                replace(&p->text, from, line_end(&p->text, to), "", 0);
            }
        }
        if (!result && !replace(&p->text, p->text.length, p->text.length,
                                add.s, add.length))
            result = 20;
    }
    free(add.s);
    if (!result)
        result = compile(p, name, source_dialect(name, s->dialect), NULL, NULL, NULL);
    if (!result) {
        error = mb5_vm_load(s->vm, &p->code);
        if (error) {
            fprintf(stderr, "%s: error %d: %s\n", name, error,
                    mb5_runtime_text(error));
            result = 10;
        }
        if (error != 7) {
            if (other)
                set_name(s, name);
            unload(s->now);
            s->now = p;
            free(copy);
            return result;
        }
    }
    unload(p);
    free(copy);
    return result;
}

static int open_session(struct session *s, int dialect)
{
    struct mb5_host host = host_stdio;

    memset(s, 0, sizeof *s);
    host.ctx = s;
    host.save = save;
    s->dialect = dialect;
    s->vm = mb5_vm_new(&host);
    s->now = calloc(1, sizeof *s->now);
    host_init();
    return s->vm && s->now && set_name(s, "") &&
           replace(&s->now->text, 0, 0, "", 0);
}

static void close_session(struct session *s)
{
    mb5_vm_free(s->vm);
    unload(s->now);
    free(s->name);
    fflush(stdout);
    host_done();
}

/* --------------------------------------------------------- direct mode --- */

/* Loads the program into the interpreter; one that cannot run is left out, so
 * that direct lines still work. Variables are cleared. */
static void renew(struct session *s)
{
    struct loaded *old = s->now, *p = calloc(1, sizeof *p);

    if (!p || !replace(&p->text, 0, 0, old->text.s, old->text.length)) {
        unload(p);
        return;
    }
    mb5_program_free(&p->code);
    compile(p, s->name, source_dialect(s->name, s->dialect), "", NULL, NULL);
    if (!p->code.code) {
        struct source keep = p->text;

        memset(&p->text, 0, sizeof p->text);
        p->text.s = "";
        compile(p, "", source_dialect(s->name, s->dialect), "", NULL, NULL);
        p->text = keep;
    }
    mb5_vm_load(s->vm, &p->code);
    unload(old);
    s->now = p;
}

static void edit_line(struct session *s, const char *line, long length)
{
    struct source *t = &s->now->text;
    long number = line_number(line, length), at, n, i;
    char *text;

    for (at = 0; at < t->length; at = line_end(t, at)) {
        n = line_number(t->s + at, t->length - at);
        if (n >= number)
            break;
    }
    n = at < t->length && line_number(t->s + at, t->length - at) == number
      ? line_end(t, at) : at;
    for (i = 0; i < length && ((line[i] >= '0' && line[i] <= '9') ||
                               line[i] == ' '); i++)
        ;
    text = malloc((size_t)length + 1);
    if (!text)
        return;
    memcpy(text, line, (size_t)length);
    text[length] = '\n';
    replace(t, at, n, text, i < length ? length + 1 : 0);
    free(text);
    renew(s);
}

/* LIST and DELETE: l  l-  -l  l-l  or nothing for all. Returns an error number. */
static int range(const struct session *s, const struct mb5_chain *c,
                 long *from, long *to)
{
    const struct source *t = &s->now->text;
    const char *last = c->dash ? c->to : c->from;

    *from = c->from ? find_line(t, c->from, (long)strlen(c->from)) : 0;
    *to = last ? find_line(t, last, (long)strlen(last)) : t->length;
    if (*from < 0 || *to < 0)
        return 5;
    if (last)
        *to = line_end(t, *to);
    return 0;
}

static int exists(const char *name)
{
    FILE *f = fopen(name, "rb");

    if (f)
        fclose(f);
    return f != NULL;
}

/* Returns an error number. */
static int load_program(struct session *s, const char *name, int merge)
{
    struct source add;

    if (!exists(name))
        return 53;
    if (source_load(&add, name))
        return 57;
    if (merge) {
        replace(&s->now->text, s->now->text.length, s->now->text.length,
                add.s, add.length);
        free(add.s);
    } else {
        free(s->now->text.s);
        s->now->text = add;
        set_name(s, name);
    }
    renew(s);
    return 0;
}

static int list(const struct session *s, const struct mb5_chain *c)
{
    const char *text = s->now->text.s, *name = c->name ? c->name : "SCRN:";
    int printer = c->command == MB5_K_LLIST || !strcmp(name, "LPT1:");
    long from, to;
    int error = range(s, c, &from, &to), good;
    FILE *f;

    if (error || to <= from)
        return error;
    if (printer || !strcmp(name, "SCRN:")) {
        good = host_stdio.write(NULL, printer, text + from, to - from) &&
               (text[to - 1] == '\n' || host_stdio.write(NULL, printer, "\n", 1));
    } else {
        f = fopen(name, "wb");
        if (!f)
            return 53;
        good = to_file(f, text + from, to - from);
        good = !fclose(f) && good;
    }
    return good ? 0 : 57;
}

/* Does what the program or the direct line wants to have done with the text
 * of the program. Returns an error number; *done is set if nothing runs any
 * more. */
static int text_command(struct session *s, int *done)
{
    const struct mb5_chain *c = mb5_vm_chain(s->vm);
    long from, to;
    char *name;
    int error = 0;

    *done = 1;
    switch (c->command) {
    case MB5_K_LIST: case MB5_K_LLIST:
        *done = 0;
        return list(s, c);
    case MB5_K_DELETE:
        error = range(s, c, &from, &to);
        if (!error && to > from) {
            replace(&s->now->text, from, to, "", 0);
            renew(s);
        }
        break;
    case MB5_K_NEW:
        replace(&s->now->text, 0, s->now->text.length, "", 0);
        set_name(s, "");
        renew(s);
        break;
    default:                                     /* LOAD and MERGE */
        if (!c->name) {
            error = 64;
            break;
        }
        name = malloc(strlen(c->name) + 1);      /* renew() forgets it */
        if (!name)
            return 7;
        strcpy(name, c->name);
        error = load_program(s, name, c->command == MB5_K_MERGE);
        free(name);
    }
    if (error)
        *done = 0;
    return error;
}

/* Runs until the program ends and prints why. *leave is set by SYSTEM. */
static int go(struct session *s, int *leave)
{
    enum mb5_vm_status status;
    const char *name;
    int result, done, error;

    for (;;) {
        status = mb5_vm_run(s->vm);
        if (status == MB5_VM_PROGRAM) {
            error = text_command(s, &done);
            if (done)
                return 0;
            if (error)
                mb5_vm_raise(s->vm, error);
        } else if (status == MB5_VM_CHAIN) {
            name = mb5_vm_chain(s->vm)->name;
            if (name && !exists(name))
                mb5_vm_raise(s->vm, 53);
            else if ((result = follow(s)) != 0)
                return result;
        } else {
            break;
        }
    }
    *leave = status == MB5_VM_SYSTEM;
    return host_ended(s->vm, status, s->name);
}

static void direct_line(struct session *s, const char *line, int *leave)
{
    int dialect = source_dialect(s->name, s->dialect), wrong;
    static struct where line_name = {"line", NULL};
    struct mb5_tree tree;
    struct loaded *p;

    mb5_parse(&tree, line, (long)strlen(line), dialect, NULL, NULL);
    if (tree.root && tree.hard) {
        mb5_tree_free(&tree);
        mb5_parse(&tree, line, (long)strlen(line), dialect, warn, &line_name);
        mb5_tree_free(&tree);
        return;
    }
    mb5_tree_free(&tree);
    p = calloc(1, sizeof *p);
    if (!p || !replace(&p->text, 0, 0, s->now->text.s, s->now->text.length)) {
        unload(p);
        return;
    }
    if (compile(p, s->name, dialect, line, &s->now->code, NULL)) {
        /* the program has errors: the line alone */
        struct source keep = p->text;

        p->text.s = "";
        p->text.length = 0;
        wrong = compile(p, "", dialect, line, &s->now->code, NULL);
        p->text = keep;
        if (wrong) {
            fputs("error 2: Syntax error\n", stderr);
            unload(p);
            return;
        }
    }
    if (mb5_vm_direct(s->vm, &p->code)) {
        unload(p);
        return;
    }
    unload(s->now);
    s->now = p;
    go(s, leave);
}

int run_program(const char *name, int dialect)
{
    struct session s;
    int leave, result = 20;

    scr_title = name;
    if (open_session(&s, dialect) && set_name(&s, name)) {
        free(s.now->text.s);
        result = source_load(&s.now->text, name);
        if (!result)
            result = compile(s.now, name, source_dialect(name, dialect), NULL, NULL, NULL);
        if (!result) {
            debug_start(s.vm, &s.name);
            result = mb5_vm_load(s.vm, &s.now->code) ? 20 : go(&s, &leave);
        }
    }
    debug_close();
    close_session(&s);
    return result;
}

int run_direct(const char *name, int dialect)
{
    struct session s;
    char line[1024];
    long length, i;
    int leave = 0;

    if (!open_session(&s, dialect)) {
        close_session(&s);
        return 20;
    }
    renew(&s);
    if (name && load_program(&s, name, 0))
        fprintf(stderr, "mb5: cannot read %s\n", name);
    puts("MUIBasic5, direct mode. SYSTEM leaves.");
    while (!leave) {
        puts("Ok");
        length = host_stdio.read_line(NULL, line, sizeof line - 1);
        if (length < 0)
            break;
        host_break();
        line[length] = '\0';
        for (i = 0; line[i] == ' ' || line[i] == '\t'; i++)
            ;
        if (line[i] >= '0' && line[i] <= '9')
            edit_line(&s, line, length);
        else if (line[i])
            direct_line(&s, line, &leave);
    }
    close_session(&s);
    return 0;
}
