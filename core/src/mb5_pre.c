/*
 * MUIBasic5 - preprocessor. See mb5_pre.h.
 *
 * Written from the description in the documentation of ACE and from what YAP,
 * the preprocessor of ACE, does with small files; docs/DECISIONS.md lists the
 * differences.
 */
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include "mb5_pre.h"

enum { NAMES = 256, INCLUDES = 16, CONDITIONS = 32, ARGUMENTS = 16, AGAIN = 32 };

struct text {
    char *s;
    long  length, room;
};

struct macro {
    struct macro *next;
    char         *name;
    char         *value;         /* arguments are \002 and 'a' + number */
    int           arguments;     /* -1: none, and no brackets */
    int           busy;          /* being replaced */
};

struct state {
    struct mb5_pre             *p;
    const struct mb5_pre_files *files;
    struct macro               *macro[NAMES];
    struct text                 out;
    long                        expected;      /* line number without a mark */
    int                         comment;       /* depth of { } */
    int                         c_comment;     /* and of the other kind */
    int                         deep;
    int                         no_memory;
};

static int is_blank(int c) { return c == ' ' || c == '\t' || c == '\r'; }
static int is_digit(int c) { return c >= '0' && c <= '9'; }
static int is_start(int c)
{
    return (c >= 'a' && c <= 'z') || (c >= 'A' && c <= 'Z') || c == '_';
}
static int is_name(int c) { return is_start(c) || is_digit(c) || c == '.'; }
static int is_type(int c)
{
    return c == '$' || c == '%' || c == '&' || c == '!' || c == '#';
}
static int upper(int c) { return c >= 'a' && c <= 'z' ? c - 32 : c; }

static int same(const char *a, long length, const char *b)
{
    long i;

    for (i = 0; i < length && b[i]; i++)
        if (upper((unsigned char)a[i]) != upper((unsigned char)b[i]))
            return 0;
    return i == length && !b[i];
}

static char *copy(const char *s, long length)
{
    char *to = malloc((size_t)length + 1);

    if (to) {
        memcpy(to, s, (size_t)length);
        to[length] = '\0';
    }
    return to;
}

static void append(struct state *st, struct text *t, const char *s, long length)
{
    long room = (t->length + length) * 2 + 80;
    char *more;

    if (t->length + length >= t->room) {
        more = realloc(t->s, (size_t)room);
        if (!more) {
            st->no_memory = 1;
            return;
        }
        t->s = more;
        t->room = room;
    }
    if (length)
        memcpy(t->s + t->length, s, (size_t)length);
    t->length += length;
    t->s[t->length] = '\0';
}

static void wrong(struct state *st, long line, const char *what,
                  const char *detail, long length)
{
    if (st->p->error)
        return;
    st->p->error = what;
    st->p->line = line;
    st->p->detail = detail ? copy(detail, length) : NULL;
}

/* ------------------------------------------------------------- macros --- */

/* ONE and one are different names: gels.h of ACE has both VSPRITE and VSprite. */
static struct macro **find(struct state *st, const char *name, long length)
{
    unsigned h = 0;
    long i;
    struct macro **at;

    for (i = 0; i < length; i++)
        h = h * 31 + (unsigned char)name[i];
    for (at = &st->macro[h % NAMES]; *at; at = &(*at)->next)
        if (!strncmp(name, (*at)->name, (size_t)length) && !(*at)->name[length])
            break;
    return at;
}

static void forget(struct macro **at)
{
    struct macro *m = *at;

    *at = m->next;
    free(m->name);
    free(m->value);
    free(m);
}

static void define(struct state *st, const char *name, long length,
                   int arguments, const char *value, long size)
{
    struct macro **at = find(st, name, length), *m;

    if (*at)
        forget(at);
    at = find(st, name, length);
    m = calloc(1, sizeof *m);
    if (m) {
        m->name = copy(name, length);
        m->value = copy(value, size);
        m->arguments = arguments;
    }
    if (!m || !m->name || !m->value) {
        if (m) {
            free(m->name);
            free(m->value);
            free(m);
        }
        st->no_memory = 1;
        return;
    }
    *at = m;
}

/* End of a name with its type character. X&1 and X#1 are two things. */
static long name_end(const char *s, long p, long length)
{
    while (p < length && is_name((unsigned char)s[p]))
        p++;
    if (p < length && is_type((unsigned char)s[p]) &&
        (p + 1 >= length || !is_name((unsigned char)s[p + 1])))
        p++;
    return p;
}

/* End of a text in quotes. */
static long quoted(const char *s, long p, long length)
{
    for (p++; p < length && s[p] != '"'; p++)
        ;
    return p < length ? p + 1 : p;
}

static void expand(struct state *st, struct text *to, const char *s, long length,
                   long line, int depth);

/* The arguments of a macro, from the bracket at p. Returns the place behind
 * the closing one, or -1. */
static long arguments(const char *s, long p, long length, long *from, long *to,
                      int *count)
{
    int depth = 0;

    *count = 0;
    from[0] = p + 1;
    for (; p < length; p++) {
        if (s[p] == '"') {
            p = quoted(s, p, length) - 1;
        } else if (s[p] == '(') {
            depth++;
        } else if ((s[p] == ',' && depth == 1) || (s[p] == ')' && !--depth)) {
            if (*count >= ARGUMENTS)
                return -1;
            to[(*count)++] = p;
            if (!depth)
                return p + 1;
            if (*count < ARGUMENTS)
                from[*count] = p + 1;
        }
    }
    return -1;
}

static void replace(struct state *st, struct text *to, struct macro *m,
                    const char *s, const long *from, const long *end, long line,
                    int depth)
{
    struct text value = {NULL, 0, 0};
    const char *v;
    long a, b;
    int n;

    append(st, &value, "", 0);
    for (v = m->value; *v && !st->no_memory; v++) {
        if (*v != '\002') {
            append(st, &value, v, 1);
            continue;
        }
        n = *++v - 'a';
        a = from[n];
        b = end[n];
        while (a < b && is_blank((unsigned char)s[a]))
            a++;
        while (b > a && is_blank((unsigned char)s[b - 1]))
            b--;
        append(st, &value, s + a, b - a);
    }
    if (!st->no_memory) {
        m->busy = 1;
        expand(st, to, value.s, value.length, line, depth + 1);
        m->busy = 0;
    }
    free(value.s);
}

/* Appends s with its macros replaced. Comments are gone already. */
static void expand(struct state *st, struct text *to, const char *s, long length,
                   long line, int depth)
{
    long p = 0, start, end, from[ARGUMENTS], stop[ARGUMENTS];
    struct macro *m;
    int count;

    while (p < length && !st->no_memory) {
        start = p;
        if (s[p] == '"') {
            p = quoted(s, p, length);
        } else if (is_start((unsigned char)s[p])) {
            p = name_end(s, p, length);
            m = *find(st, s + start, p - start);
            if (m && !m->busy && depth < AGAIN) {
                if (m->arguments < 0) {
                    replace(st, to, m, s, NULL, NULL, line, depth);
                    continue;
                }
                for (end = p; end < length && is_blank((unsigned char)s[end]); end++)
                    ;
                if (end < length && s[end] == '(') {
                    end = arguments(s, end, length, from, stop, &count);
                    if (end < 0 || count != m->arguments) {
                        wrong(st, line, "wrong number of arguments for the macro",
                              m->name, (long)strlen(m->name));
                        return;
                    }
                    replace(st, to, m, s, from, stop, line, depth);
                    p = end;
                    continue;
                }
            }
        } else if (is_digit((unsigned char)s[p]) || s[p] == '&') {
            /* 1E5, &HFF: no names */
            for (p++; p < length && is_name((unsigned char)s[p]); p++)
                ;
        } else {
            p++;
        }
        append(st, to, s + start, p - start);
    }
}

/* -------------------------------------------------------------- lines --- */

/* Copies a line without its comments. Inside of a comment over several lines
 * nothing is left. */
static void without_comments(struct state *st, struct text *to, const char *s,
                             long length)
{
    long p = 0, start;

    while (p < length) {
        start = p;
        if (st->c_comment) {
            if (s[p] == '*' && p + 1 < length && s[p + 1] == '/') {
                st->c_comment--;
                p++;
            } else if (s[p] == '/' && p + 1 < length && s[p + 1] == '*') {
                st->c_comment++;
                p++;
            }
            p++;
        } else if (st->comment) {
            st->comment += s[p] == '{' ? 1 : s[p] == '}' ? -1 : 0;
            p++;
        } else if (s[p] == '"') {
            p = quoted(s, p, length);
            append(st, to, s + start, p - start);
        } else if (s[p] == '{') {
            st->comment = 1;
            append(st, to, " ", 1);
            p++;
        } else if (s[p] == '/' && p + 1 < length && s[p + 1] == '*') {
            st->c_comment = 1;
            append(st, to, " ", 1);
            p += 2;
        } else if (s[p] == '\'' ||
                   (s[p] == '/' && p + 1 < length && s[p + 1] == '/')) {
            break;
        } else if (is_start((unsigned char)s[p])) {
            while (p < length && is_name((unsigned char)s[p]))
                p++;
            if (same(s + start, p - start, "REM"))
                break;
            append(st, to, s + start, p - start);
        } else {
            append(st, to, s + p++, 1);
        }
    }
    while (to->length && is_blank((unsigned char)to->s[to->length - 1]))
        to->length--;
}

static void put_line(struct state *st, const char *s, long length, long line)
{
    char mark[24];

    if (line != st->expected) {
        sprintf(mark, "%c%ld\n", MB5_LINE_MARK, line);
        append(st, &st->out, mark, (long)strlen(mark));
    }
    expand(st, &st->out, s, length, line, 0);
    append(st, &st->out, "\n", 1);
    st->expected = line + 1;
}

static long skip(const char *s, long p, long length)
{
    while (p < length && is_blank((unsigned char)s[p]))
        p++;
    return p;
}

/* #define name value   #define name(a,b) value */
static void define_line(struct state *st, const char *s, long p, long length,
                        long line)
{
    long name = p, end = name_end(s, p, length), q, from[ARGUMENTS],
         to[ARGUMENTS];
    struct text value = {NULL, 0, 0};
    char mark[2];
    int count = -1, i;

    if (end == name || !is_start((unsigned char)s[name])) {
        wrong(st, line, "name expected behind #define", NULL, 0);
        return;
    }
    p = end;
    append(st, &value, "", 0);
    if (p < length && s[p] == '(') {             /* without a blank */
        p = arguments(s, p, length, from, to, &count);
        if (p < 0) {
            wrong(st, line, "wrong arguments behind #define", s + name, end - name);
            free(value.s);
            return;
        }
        for (i = 0; i < count; i++) {
            from[i] = skip(s, from[i], to[i]);
            while (to[i] > from[i] && is_blank((unsigned char)s[to[i] - 1]))
                to[i]--;
        }
        if (count == 1 && from[0] == to[0])
            count = 0;
    }
    for (p = skip(s, p, length); p < length && !st->no_memory; p = q) {
        q = p + 1;
        if (s[p] == '"') {
            q = quoted(s, p, length);
        } else if (is_start((unsigned char)s[p])) {
            q = name_end(s, p, length);
            for (i = 0; i < count; i++)
                if (q - p == to[i] - from[i] && !memcmp(s + p, s + from[i],
                                                        (size_t)(q - p)))
                    break;
            if (i < count) {
                mark[0] = '\002';
                mark[1] = (char)('a' + i);
                append(st, &value, mark, 2);
                continue;
            }
        }
        append(st, &value, s + p, q - p);
    }
    if (!st->no_memory)
        define(st, s + name, end - name, count, value.s, value.length);
    free(value.s);
}

static void process(struct state *st, const char *text, long length,
                    const char *name, int file);

static void include(struct state *st, const char *s, long p, long length,
                    long line, const char *from)
{
    struct mb5_pre *o = st->p;
    int system = p < length && s[p] == '<', i;
    long end, size = 0;
    char *wanted, *text = NULL, *name = NULL, **more;

    for (end = p + 1; end < length && s[end] != (system ? '>' : '"'); end++)
        ;
    if (p >= length || (s[p] != '"' && !system) || end >= length) {
        wrong(st, line, "file name expected behind #include", NULL, 0);
        return;
    }
    if (st->deep >= INCLUDES) {
        wrong(st, line, "#include nested too deep", NULL, 0);
        return;
    }
    wanted = copy(s + p + 1, end - p - 1);
    if (!wanted) {
        st->no_memory = 1;
        return;
    }
    if (!st->files || !st->files->read(st->files->ctx, wanted, system, from,
                                       &text, &size, &name)) {
        wrong(st, line, "file not found", wanted, (long)strlen(wanted));
        free(wanted);
        return;
    }
    free(wanted);
    /* every file once */
    for (i = 1; i < o->files && !same(name, (long)strlen(name), o->file[i]); i++)
        ;
    if (i < o->files) {
        free(text);
        free(name);
        return;
    }
    more = realloc(o->file, (size_t)(i + 1) * sizeof *more);
    if (!more) {
        st->no_memory = 1;
        free(text);
        free(name);
        return;
    }
    o->file = more;
    o->file[o->files++] = name;
    st->deep++;
    process(st, text, size, name, i);
    st->deep--;
    free(text);
}

/* Is ASSEM the last statement of this line? */
static int starts_assem(const char *s, long length)
{
    long p = length - 5;

    if (p < 0 || !same(s + p, 5, "ASSEM"))
        return 0;
    while (p > 0 && is_blank((unsigned char)s[p - 1]))
        p--;
    return !p || s[p - 1] == ':' || (is_digit((unsigned char)s[p - 1]) && p < length - 5);
}

static int ends_assem(const char *s, long length)
{
    long p = skip(s, 0, length), q;

    if (p + 3 > length || !same(s + p, 3, "END"))
        return 0;
    q = skip(s, p + 3, length);
    return q > p + 3 && q + 5 <= length && same(s + q, 5, "ASSEM") &&
           (q + 5 == length || !is_name((unsigned char)s[q + 5]));
}

/* The lines up to END ASSEM: ' and { have another meaning there, and there are no names to
 * be replaced. Returns the place of END ASSEM. */
static long assem_lines(struct state *st, const char *text, long at, long length, long *number)
{
    char mark[24];
    long end;

    for (; at < length && !st->no_memory; at = end + 1) {
        for (end = at; end < length && text[end] != '\n'; end++)
            ;
        if (ends_assem(text + at, end - at))
            return at;
        ++*number;
        if (*number != st->expected) {
            sprintf(mark, "%c%ld\n", MB5_LINE_MARK, *number);
            append(st, &st->out, mark, (long)strlen(mark));
        }
        append(st, &st->out, text + at, end - at);
        append(st, &st->out, "\n", 1);
        st->expected = *number + 1;
    }
    return length;
}

/* All lines of a file. */
static void process(struct state *st, const char *text, long length,
                    const char *name, int file)
{
    struct text line = {NULL, 0, 0};
    long at = 0, end, next, p, q, number = (long)file << MB5_LINE_BITS, first;
    int active[CONDITIONS + 1], seen[CONDITIONS + 1], depth = 0, more, defined;
    const char *s;

    active[0] = 1;
    seen[0] = 0;
    while (at < length && !st->p->error && !st->no_memory) {
        line.length = 0;
        append(st, &line, "", 0);
        first = number + 1;
        do {                                     /* \ at the end: goes on */
            for (end = at; end < length && text[end] != '\n'; end++)
                ;
            next = end < length ? end + 1 : end;
            number++;
            without_comments(st, &line, text + at, end - at);
            at = next;
            more = line.length && line.s[line.length - 1] == '\\' && at < length;
            if (more)
                line.length--;
            else if (line.length && at < length && (st->comment || st->c_comment)) {
                append(st, &line, " ", 1);       /* so does one in a comment */
                more = 1;
            }
        } while (more && !st->no_memory);
        if (st->no_memory)
            break;
        s = line.s;
        p = skip(s, 0, line.length);
        if (p >= line.length)
            continue;
        q = s[p] == '#' ? skip(s, p + 1, line.length) : p;
        if (s[p] != '#' || q >= line.length || !is_start((unsigned char)s[q])) {
            if (active[depth]) {
                put_line(st, s, line.length, first);
                if (starts_assem(s, line.length))
                    at = assem_lines(st, text, at, length, &number);
            }
            continue;
        }
        for (p = q; q < line.length && is_start((unsigned char)s[q]); q++)
            ;
#define IS(word) same(s + p, q - p, word)
        end = skip(s, q, line.length);
        if (IS("IFDEF") || IS("IFNDEF")) {
            if (depth >= CONDITIONS) {
                wrong(st, first, "#ifdef nested too deep", NULL, 0);
                break;
            }
            defined = *find(st, s + end, name_end(s, end, line.length) - end) != NULL;
            depth++;
            active[depth] = active[depth - 1] && defined == !IS("IFNDEF");
            seen[depth] = 0;
        } else if (IS("ELSE")) {
            if (!depth || seen[depth]) {
                wrong(st, first, "#else without #ifdef", NULL, 0);
                break;
            }
            seen[depth] = 1;
            active[depth] = active[depth - 1] && !active[depth];
        } else if (IS("ENDIF")) {
            if (!depth) {
                wrong(st, first, "#endif without #ifdef", NULL, 0);
                break;
            }
            depth--;
        } else if (!active[depth]) {
            continue;
        } else if (IS("DEFINE")) {
            define_line(st, s, end, line.length, first);
        } else if (IS("UNDEF")) {
            struct macro **m = find(st, s + end,
                                    name_end(s, end, line.length) - end);
            if (*m)
                forget(m);
        } else if (IS("INCLUDE")) {
            include(st, s, end, line.length, first, name);
        } else {
            wrong(st, first, "unknown line for the preprocessor", s + p, q - p);
        }
#undef IS
    }
    if (depth && !st->p->error)
        wrong(st, number, "#ifdef without #endif", NULL, 0);
    free(line.s);
}

int mb5_preprocess(struct mb5_pre *p, const char *text, long length,
                   const char *name, const char *const *names,
                   const struct mb5_pre_files *files)
{
    struct state st;
    const char *value;
    int i;

    memset(p, 0, sizeof *p);
    memset(&st, 0, sizeof st);
    st.p = p;
    st.files = files;
    st.expected = 1;
    p->files = 1;
    p->file = calloc(1, sizeof *p->file);
    st.no_memory = !p->file;
    for (; names && *names && !st.no_memory; names++) {
        value = strchr(*names, '=');
        define(&st, *names, value ? value - *names : (long)strlen(*names), -1,
               value ? value + 1 : "", value ? (long)strlen(value + 1) : 0);
    }
    if (!st.no_memory)
        process(&st, text, length, name, 0);
    append(&st, &st.out, "", 0);
    for (i = 0; i < NAMES; i++)
        while (st.macro[i])
            forget(&st.macro[i]);
    p->text = st.out.s;
    p->length = st.out.length;
    if (st.no_memory && !p->error)
        p->error = "not enough memory";
    return !p->error;
}

void mb5_pre_free(struct mb5_pre *p)
{
    int i;

    for (i = 1; i < p->files; i++)
        free(p->file[i]);
    free(p->file);
    free(p->text);
    free(p->detail);
    memset(p, 0, sizeof *p);
}
