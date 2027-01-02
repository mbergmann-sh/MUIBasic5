/*
 * MUIBasic5 - command line tool.
 *
 *   mb5 --list FILE    print a program as text, tokenised or not
 *   mb5 --tok FILE TO  save a program tokenised, for AmigaBASIC
 *   mb5 --pre FILE     print what the preprocessor makes of an ACE program
 *   mb5 --check FILE   look for errors
 *   mb5 --tree FILE    the same, and print the syntax tree
 *   mb5 --code FILE    print the intermediate code
 *   mb5 --run FILE     run a program
 *   mb5 --compile FILE TO  make a program for the Amiga
 *   mb5 --qbasic FILE TO   make a program for the dialect mb5 from one for QBasic
 *   mb5 --gui FILE PROGRAM  make or renew the GUI in a program from a .mbgui file
 *   mb5                direct mode
 *   mb5 --direct FILE  load a program and go to direct mode
 *
 * --printer FILE in front takes what LPRINT and LLIST print, --errors FILE the
 * messages. --debugger WHERE before --run is for the IDE, see mb5_debug.h.
 * --cpu 68000|68020|68030|68040|68060 (default 68000), --fpu (the program
 * calculates with the FPU, not for the 68000), -O0 to -O2 (default -O1) and --runtime
 * DIRECTORY in front are for --compile. The files mb5rt.* of the
 * runtime are expected where this tool is.
 * -I DIRECTORY (for #include) and -D NAME or -D NAME=VALUE (like #define) in
 * front are for the preprocessor of ACE programs.
 * --dialect amigabasic|ace|mb5 may stand in front. Without it, files that end
 * with .b are ACE and all others AmigaBASIC, except those with REM $DIALECT ACE,
 * MB5 or AMIGABASIC in one of the first lines.
 *
 * Exit codes are those of AmigaDOS: 0 good, 10 error in the program, 20 the
 * tool could not work.
 */
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include "bmap.h"
#include "debug.h"
#include "mb5_gui.h"
#include "mb5_parse.h"
#include "mb5_qbasic.h"
#include "mb5_tok.h"
#include "mb5_host.h"
#include "exe.h"
#include "pre.h"
#include "run.h"

#ifdef __amigaos__
unsigned long __stack = 65536;
#endif

static unsigned char *load(const char *name, long *size)
{
    FILE *f = fopen(name, "rb");
    unsigned char *data = NULL;

    if (f && !fseek(f, 0, SEEK_END) && (*size = ftell(f)) >= 0 &&
        !fseek(f, 0, SEEK_SET)) {
        data = malloc((size_t)*size + 1);
        if (data && fread(data, 1, (size_t)*size, f) != (size_t)*size) {
            free(data);
            data = NULL;
        }
    }
    if (data)
        data[*size] = 0;
    if (f)
        fclose(f);
    if (!data)
        fprintf(stderr, "mb5: cannot read %s\n", name);
    return data;
}

static int to_stdout(void *ctx, const char *text, long length)
{
    (void)ctx;
    return fwrite(text, 1, (size_t)length, stdout) == (size_t)length;
}

/* Texts for enum mb5_tok_status */
static const char *const what[] = {
    "", "not tokenised", "damaged file", "unknown token", "cannot write",
    "number, name or line too long", "no memory"
};

static int to_file(void *ctx, const char *text, long length)
{
    return fwrite(text, 1, (size_t)length, ctx) == (size_t)length;
}

/* Is there something at to that must not be overwritten: the source itself, or
 * another program text? Looks into the file, because names may differ and mean
 * the same. */
static int keep(const char *name, const char *to)
{
    static const char *const ending[] = {".bas", ".b", ".h"};
    FILE *f = fopen(to, "rb");
    size_t length = strlen(to), n;
    unsigned char start[4] = {0, 0, 0, 0};
    unsigned i, k;

    if (!f)
        return 0;
    n = fread(start, 1, sizeof start, f);
    fclose(f);
    if (n == 4 && !start[0] && !start[1] && start[2] == 3 && start[3] == 0xF3)
        return 0;                                /* a program for the Amiga */
    for (i = 0; i < sizeof ending / sizeof *ending; i++) {
        n = strlen(ending[i]);
        if (length <= n)
            continue;
        for (k = 0; k < n && (to[length - n + k] | 32) == (ending[i][k] | 32); k++)
            ;
        if (k == n)
            break;
    }
    if (i == sizeof ending / sizeof *ending && strcmp(name, to))
        return 0;
    fprintf(stderr, "mb5: %s is a program text, it is not overwritten\n", to);
    return 1;
}

static int tokenise(const char *name, const char *to)
{
    enum mb5_tok_status st;
    long size, line = 0;
    unsigned char *data = load(name, &size);
    FILE *f;

    if (!data)
        return 20;
    if (mb5_tok_is(data, size)) {
        fprintf(stderr, "%s: is tokenised\n", name);
        free(data);
        return 10;
    }
    f = fopen(to, "wb");
    st = f ? mb5_tok_make((const char *)data, size, to_file, f, &line)
           : MB5_TOK_STOPPED;
    free(data);
    if (f && fclose(f) && st == MB5_TOK_OK)
        st = MB5_TOK_STOPPED;
    if (st == MB5_TOK_OK)
        return 0;
    fprintf(stderr, "%s:%ld: %s\n", name, line, what[st]);
    return st == MB5_TOK_RANGE ? 10 : 20;
}

static int list(const char *name)
{
    enum mb5_tok_status st = MB5_TOK_OK;
    long size, line = 0;
    unsigned char *data = load(name, &size);

    if (!data)
        return 20;
    if (mb5_tok_is(data, size))
        st = mb5_tok_list(data, size, to_stdout, NULL, &line);
    else if (size && !to_stdout(NULL, (const char *)data, size))
        st = MB5_TOK_STOPPED;
    free(data);
    if (fflush(stdout))
        st = MB5_TOK_STOPPED;
    if (st == MB5_TOK_OK)
        return 0;
    fprintf(stderr, "%s:%ld: %s\n", name, line, what[st]);
    return st == MB5_TOK_STOPPED ? 20 : 10;
}

struct text {
    char *s;
    long  used, room;
};

static int to_memory(void *ctx, const char *s, long length)
{
    struct text *t = ctx;
    char *bigger;

    if (t->used + length > t->room) {
        bigger = realloc(t->s, (size_t)(t->used + length) * 2);
        if (!bigger)
            return 0;
        t->s = bigger;
        t->room = (t->used + length) * 2;
    }
    memcpy(t->s + t->used, s, (size_t)length);
    t->used += length;
    return 1;
}

/* Not printf("%.*s"): that of libnix prints nothing for the text "0". */
static void print_text(const char *before, const char *s, long length)
{
    fputs(before, stdout);
    fwrite(s, 1, (size_t)length, stdout);
}

void report_error(void *ctx, const struct mb5_error *e)
{
    long length;
    const char *detail = mb5_error_detail(e, &length);

    printf("%s:%ld:%ld: %s", pre_file(ctx, e->line), MB5_LINE(e->line), e->column,
           mb5_error_text(e->code));
    if (detail)
        print_text(" ", detail, length);
    putchar('\n');
}

int source_load(struct source *to, const char *name)
{
    struct text text = {NULL, 0, 0};
    long size, line = 0;
    unsigned char *data = load(name, &size);

    to->s = NULL;
    to->length = 0;
    if (!data)
        return 20;
    if (!mb5_tok_is(data, size) &&
        mb5_dialect_of((const char *)data, size) == MB5_QBASIC) {
        int good = mb5_qbasic_lines((const char *)data, size, to_memory, &text, NULL, NULL);

        free(data);
        if (!good) {
            free(text.s);
            return 20;
        }
        to->s = text.s;
        to->length = text.used;
        return 0;
    }
    if (!mb5_tok_is(data, size)) {
        to->s = (char *)data;
        to->length = size;
        return 0;
    }
    if (mb5_tok_list(data, size, to_memory, &text, &line) != MB5_TOK_OK) {
        fprintf(stderr, "%s:%ld: damaged file\n", name, line);
        free(data);
        free(text.s);
        return 10;
    }
    if (!text.s) {                      /* an empty program */
        to->s = (char *)data;
        return 0;
    }
    free(data);
    to->s = text.s;
    to->length = text.used;
    return 0;
}

int source_dialect(const char *name, int dialect)
{
    long length = name ? (long)strlen(name) : 0;
    char start[1000];
    int asked = 0;
    FILE *f;

    f = name && *name ? fopen(name, "rb") : NULL;
    if (f) {
        asked = mb5_dialect_of(start, (long)fread(start, 1, sizeof start, f));
        fclose(f);
    }
    if (asked == MB5_QBASIC)                     /* source_load() has made this of it */
        return MB5_MB5;
    if (dialect || asked)
        return dialect ? dialect : asked;
    return length > 2 && name[length - 2] == '.' &&
           (name[length - 1] == 'b' || name[length - 1] == 'B')
         ? MB5_ACE : MB5_AMIGABASIC;
}

struct notes {
    const char *name;
    int         count;
};

static void print_note(void *ctx, long line, enum mb5_note note, const char *word, long length)
{
    struct notes *n = ctx;
    const char *text = mb5_q_text(note), *at = strstr(text, "%s");

    printf("%s:%ld: ", n->name, line);
    fwrite(text, 1, (size_t)(at - text), stdout);
    fwrite(word, 1, (size_t)length, stdout);
    puts(at + 2);
    n->count++;
}

static int from_qbasic(const char *name, const char *to)
{
    struct notes notes;
    long size;
    unsigned char *data;
    FILE *f;
    int good;

    if (keep(name, to) || !(data = load(name, &size)))
        return 20;
    if (!mb5_q_is_text((const char *)data, size)) {
        fprintf(stderr, "%s: is not saved as text. In QuickBASIC: Save As, Text\n", name);
        free(data);
        return 10;
    }
    notes.name = name;
    notes.count = 0;
    f = fopen(to, "wb");
    good = f && mb5_qbasic((const char *)data, size, to_file, f, print_note, &notes);
    if (f && fclose(f))
        good = 0;
    free(data);
    if (!good)
        fprintf(stderr, "mb5: cannot write %s\n", to);
    return good ? notes.count ? 5 : 0 : 20;
}

static int from_gui(const char *name, const char *to)
{
    char message[80], *text = NULL;
    enum mb5_gui_wrong why;
    const struct mb5_gui *bad;
    struct mb5_gui *root;
    unsigned char *data, *old;
    long size, line;
    int good;
    FILE *f;

    if (!(data = load(name, &size)))
        return 20;
    root = mb5_gui_read((const char *)data, size, &line, message);
    free(data);
    if (!root) {
        fprintf(stderr, "%s:%ld: %s\n", name, line, message);
        return 10;
    }
    bad = mb5_gui_check(root, &why);
    if (bad) {
        fprintf(stderr, "%s: %s %s: %s\n", name, mb5_gui_kind_name(bad->kind), bad->name,
                mb5_gui_reason(why));
        mb5_gui_free(root);
        return 10;
    }
    f = fopen(to, "rb");
    if (f)
        fclose(f);
    old = f ? load(to, &size) : NULL;
    if (f && (!old || mb5_tok_is(old, size))) {
        fprintf(stderr, "%s: is not saved as text\n", to);
        free(old);
        mb5_gui_free(root);
        return 10;
    }
    text = mb5_gui_program(root, (const char *)old, name);
    free(old);
    mb5_gui_free(root);
    f = text ? fopen(to, "wb") : NULL;
    good = f && fwrite(text, 1, strlen(text), f) == strlen(text);
    if (f && fclose(f))
        good = 0;
    free(text);
    if (!good)
        fprintf(stderr, "mb5: cannot write %s\n", to);
    return good ? 0 : 20;
}

static void print_tree(const struct mb5_node *n, int depth)
{
    static const char *const kind[] = {
        "empty", "number", "string", "atom", "name", "index", "member",
        "address", "indirect", "unary", "binary", "function", "word", "point", "rect",
        "block", "label", "command", "assign", "call", "if", "for", "loop",
        "case", "on", "data", "dim", "variable", "sub", "deffn", "type",
        "generic", "declare", "params", "target", "directive"
    };
    static const char *const two[] = {"<=", ">=", "<>"};

    for (; n; n = n->next) {
        printf("%*s%s", depth * 2, "", kind[n->kind]);
        if (n->op >= MB5_OP_LE)
            printf(" %s", two[n->op - MB5_OP_LE]);
        else if (n->op >= MB5_OP_SIGN)
            printf(" %c", n->op - MB5_OP_SIGN);
        else if (n->op >= 0)
            printf(" %s", mb5_keyword(n->op));
        if (n->text)
            print_text(" ", n->text, n->length);
        if (n->type)
            printf(" :%c", n->type);
        if (n->tname)
            print_text(" of ", n->tname, n->tlength);
        if (n->flags)
            printf(" /%d", n->flags);
        printf("\n");
        print_tree(n->child, depth + 1);
    }
}

static int parse(const char *name, int dialect, int want_tree)
{
    struct mb5_tree tree;
    struct source text, ready;
    struct mb5_pre pre;
    struct where where;
    int result = source_load(&text, name);
    long errors;

    if (result)
        return result;
    dialect = source_dialect(name, dialect);
    if (!pre_source(&ready, &pre, &text, name, dialect)) {
        mb5_pre_free(&pre);
        free(text.s);
        return 10;
    }
    where.name = name;
    where.pre = &pre;
    mb5_parse(&tree, ready.s, ready.length, dialect, report_error, &where);
    if (!tree.errors)
        mb5_check(&tree, report_error, &where);
    if (tree.root && want_tree)
        print_tree(tree.root, 0);
    errors = tree.errors;
    mb5_tree_free(&tree);
    mb5_pre_free(&pre);
    free(text.s);
    return errors ? 10 : 0;
}

/* Prints the text behind the preprocessor; a blank line stands for a jump. */
static int preprocess(const char *name, int dialect)
{
    struct source text, ready;
    struct mb5_pre pre;
    int result = source_load(&text, name);
    long at, end;

    if (result)
        return result;
    if (!pre_source(&ready, &pre, &text, name, source_dialect(name, dialect)))
        result = 10;
    for (at = 0; !result && at < ready.length; at = end) {
        for (end = at; end < ready.length && ready.s[end] != '\n'; end++)
            ;
        end += end < ready.length;
        if (ready.s[at] == MB5_LINE_MARK)
            putchar('\n');
        else
            fwrite(ready.s + at, 1, (size_t)(end - at), stdout);
    }
    mb5_pre_free(&pre);
    free(text.s);
    return result;
}

/* Where the runtime is: in the directory of this tool. */
static const char *own_directory(const char *tool)
{
#ifdef __amigaos__
    (void)tool;
    return "PROGDIR:";
#else
    static char directory[1024];
    const char *end = strrchr(tool, '/');

    if (!end || (size_t)(end - tool) + 2 > sizeof directory)
        return "";
    memcpy(directory, tool, (size_t)(end - tool) + 1);
    return directory;
#endif
}

/* Takes an option for the preprocessor or --compile. Returns the number of words, 0 if it is none
 * and -1 if it is wrong. */
static int target_option(struct mb5_target *target, const char **directory,
                         int argc, char **argv)
{
    static const char *const cpu[] = {"68000", "68020", "68030", "68040", "68060"};
    int i;

    if (argv[1][0] == '-' && argv[1][1] == 'O') {
        target->level = argv[1][2] - '0';
        return target->level >= 0 && target->level <= 2 && !argv[1][3] ? 1 : -1;
    }
    if (argc >= 3 && !strcmp(argv[1], "-I"))
        return pre_directory(argv[2]) ? 2 : -1;
    if (argc >= 3 && !strcmp(argv[1], "-D"))
        return pre_define(argv[2]) ? 2 : -1;
    if (!strcmp(argv[1], "--fpu")) {
        target->fpu = 1;
        return 1;
    }
    if (argc >= 3 && !strcmp(argv[1], "--runtime")) {
        *directory = argv[2];
        return 2;
    }
    if (argc < 3 || strcmp(argv[1], "--cpu"))
        return 0;
    for (i = 0; i < 5; i++)
        if (!strcmp(argv[2], cpu[i])) {
            target->cpu = (enum mb5_cpu)i;
            return 2;
        }
    return -1;
}

/* Something is missing behind option: says what, with an example. */
static int missing(const char *option, const char *name)
{
    int compile = !strcmp(option, "--compile");
    size_t length = name ? strlen(name) : 0, n = length;

    if (!name) {
        fprintf(stderr, "mb5: name of the program text is missing after %s\n"
                        "example: mb5 %s program.bas%s\n", option, option,
                compile ? " program" : !strcmp(option, "--tok") ? " program.tok" : "");
        return 20;
    }
    while (n && name[n - 1] != '.' && name[n - 1] != '/' && name[n - 1] != ':')
        n--;
    if (n > 1 && name[n - 1] == '.')
        length = n - 1;
    fprintf(stderr, "mb5: name of the file to write is missing, add it at the end\n"
                    "example: ... %s %s %.*s%s\n", option, name, (int)length, name,
            compile ? length == strlen(name) ? ".exe" : "" : ".tok");
    return 20;
}

int main(int argc, char **argv)
{
    struct mb5_target target = {MB5_68000, 0, 1};
    const char *directory = own_directory(argc ? argv[0] : "");
    int dialect = 0, words;

    if (argc >= 3 && !strcmp(argv[1], "--printer")) {
        host_printer = argv[2];
        argv += 2;
        argc -= 2;
    }
    if (argc >= 3 && !strcmp(argv[1], "--errors")) {
        if (!freopen(argv[2], "w", stderr))
            return 20;
        argv += 2;
        argc -= 2;
    }
    if (argc >= 3 && !strcmp(argv[1], "--debugger")) {
        if (!debug_open(argv[2])) {
            fprintf(stderr, "mb5: there is no debugger %s\n", argv[2]);
            return 20;
        }
        argv += 2;
        argc -= 2;
    }
    if (argc >= 3 && !strcmp(argv[1], "--dialect")) {
        dialect = !strcmp(argv[2], "amigabasic") ? MB5_AMIGABASIC
                : !strcmp(argv[2], "ace") ? MB5_ACE
                : !strcmp(argv[2], "mb5") ? MB5_MB5 : -1;
        argv += 2;
        argc -= 2;
    }
    while (argc >= 2 &&
           (words = target_option(&target, &directory, argc, argv)) != 0) {
        if (words < 0) {
            dialect = -1;
            break;
        }
        argv += words;
        argc -= words;
    }
    if (argc == 4 && dialect >= 0 && !strcmp(argv[1], "--compile") &&
        exe_runtime(&target))
        return keep(argv[2], argv[3]) ? 20 : run_compile(argv[2], dialect, &target, directory, argv[3]);
    if (argc == 4 && dialect >= 0 && !strcmp(argv[1], "--compile")) {
        fprintf(stderr, "mb5: there is no runtime for this processor with --fpu\n");
        return 20;
    }
    if ((argc == 2 || argc == 3) && dialect >= 0 &&
        (!strcmp(argv[1], "--compile") || !strcmp(argv[1], "--tok")))
        return missing(argv[1], argc == 3 ? argv[2] : NULL);
    if (argc == 2 && dialect >= 0 &&
        (!strcmp(argv[1], "--run") || !strcmp(argv[1], "--check")))
        return missing(argv[1], NULL);
    if ((argc == 3 || argc == 4) && !strcmp(argv[1], "--bmap"))
        return make_bmap(argv[2], argc == 4 ? argv[3] : NULL);
    if (argc == 4 && !strcmp(argv[1], "--tok"))
        return tokenise(argv[2], argv[3]);
    if (argc == 4 && !strcmp(argv[1], "--gui"))
        return from_gui(argv[2], argv[3]);
    if (argc == 4 && !strcmp(argv[1], "--qbasic"))
        return from_qbasic(argv[2], argv[3]);
    if (argc > 3 && dialect >= 0 && !strcmp(argv[1], "--run")) {
        host_args = argv + 2;
        host_arg_count = argc - 2;
        return run_program(argv[2], dialect);
    }
    if (argc == 3 && dialect >= 0) {
        host_args = argv + 2;
        host_arg_count = 1;
        if (!strcmp(argv[1], "--list"))
            return list(argv[2]);
        if (!strcmp(argv[1], "--check") || !strcmp(argv[1], "--tree"))
            return parse(argv[2], dialect, argv[1][2] == 't');
        if (!strcmp(argv[1], "--pre"))
            return preprocess(argv[2], dialect);
        if (!strcmp(argv[1], "--code"))
            return run_code(argv[2], dialect);
        if (!strcmp(argv[1], "--run"))
            return run_program(argv[2], dialect);
        if (!strcmp(argv[1], "--direct"))
            return run_direct(argv[2], dialect);
    }
    if (argc == 1 && dialect >= 0)
        return run_direct(NULL, dialect);
    fprintf(stderr, "usage: mb5 [--printer FILE] [--errors FILE] [--dialect amigabasic|ace|mb5] "
                    "[-I DIRECTORY] [-D NAME[=VALUE]] "
                    "--list|--pre|--check|--tree|--code|--direct FILE\n"
                    "       mb5 [...] --run FILE [ARGUMENT...]\n"
                    "       mb5 [--cpu 68000|68020|68030|68040|68060] [--fpu] [-O0|-O1|-O2] "
                    "[--runtime DIRECTORY] --compile FILE TO\n"
                    "       mb5 --tok FILE TO\n"
                    "       mb5 --qbasic FILE TO\n"
                    "       mb5 --bmap FILE.fd [FILE.bmap]\n");
    return 20;
}
