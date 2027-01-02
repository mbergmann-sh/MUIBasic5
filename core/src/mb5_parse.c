/*
 * MUIBasic5 - parser. See mb5_parse.h.
 *
 * Recursive descent. Commands with a fixed form are described in mb5_syntax.h;
 * only those with a form of their own have code here.
 */
#include <stdlib.h>
#include <string.h>
#include "mb5_parse.h"
#include "mb5_pre.h"
#include "mb5_syntax.h"

#define COUNT(a)  ((int)(sizeof(a) / sizeof(a)[0]))
#define MAX_DEPTH 100
#define SIGN(c)   (MB5_OP_SIGN + (c))

/* ------------------------------------------------------------- memory --- */

struct chunk {
    struct chunk *next;
    unsigned long used;
    double        align;      /* the data follows */
};

#define CHUNK_SIZE 8000UL

void *mb5_tree_alloc(struct mb5_tree *tree, unsigned long size)
{
    struct chunk *c = tree->memory;
    unsigned long room;
    char *p;

    size = (size + 7) & ~7UL;
    if (!c || c->used + size > CHUNK_SIZE) {
        room = size > CHUNK_SIZE ? size : CHUNK_SIZE;
        c = calloc(1, sizeof *c + room);
        if (!c)
            return NULL;
        c->next = tree->memory;
        tree->memory = c;
    }
    p = (char *)(c + 1) + c->used;
    c->used += size;
    return p;
}

void mb5_tree_free(struct mb5_tree *tree)
{
    struct chunk *c = tree->memory, *next;

    for (; c; c = next) {
        next = c->next;
        free(c);
    }
    tree->memory = NULL;
    tree->root = NULL;
}

/* -------------------------------------------------------------- state --- */

/* Everything that has to be saved to look ahead. */
struct place {
    struct mb5_lexer lx;
    struct mb5_token tok;
    const char      *line;      /* text of the line */
    long             next;      /* offset of the next line in the source */
    long             number;    /* of the line, from 1 */
    int              eof;
};

struct parser {
    struct place     at;
    const char      *source;
    long             size;
    enum mb5_dialect dialect;
    struct mb5_tree *tree;
    mb5_report       report;
    void            *ctx;
    int              failed;       /* an error in this line; skip the rest */
    int              fatal;        /* no memory */
    int              missing;      /* the last error: a value at the end */
    int              depth;
    int              single;       /* inside IF ... THEN ... on one line */
    int              next_pending; /* NEXT i,j: the NEXT for j is to come */
    int              in_typecase;  /* or in SELECT: the next CASE ends the block */
    struct mb5_node *types;        /* TYPE of MB5, the last one first */
    struct record   *records;      /* variables of such types */
    int              sub;          /* number of the SUB, 0 main program */
    int              subs;
};

/* MB5: a variable with a TYPE. The tree has only its members, as variables
 * with a point in their names: DIM bar(9) AS Place becomes bar.x(9), bar.y(9).
 * So nothing behind the parser has to know about records. */
struct record {
    struct record         *next;
    const struct mb5_node *name;
    const struct mb5_node *type;
    int                    sub, shared, array;
};

#define ACE(p) ((p)->dialect != MB5_AMIGABASIC)

static int statement_ends(const struct parser *p);

static void error_at(struct parser *p, enum mb5_error_code code, long line,
                     long column, const char *detail, long length)
{
    struct mb5_error e;

    if (p->failed)
        return;
    p->failed = 1;
    if (!p->report)
        return;                    /* only looking ahead */
    p->tree->errors++;
    p->tree->hard += mb5_error_hard(code);
    p->missing = code == MB5_E_EXPRESSION && statement_ends(p);
    e.code = code;
    e.line = line;
    e.column = column;
    e.detail = detail;
    e.length = length;
    p->report(p->ctx, &e);
}

/* Error at the current token; detail NULL means the token itself. */
static void error(struct parser *p, enum mb5_error_code code, const char *detail)
{
    const struct mb5_token *t = &p->at.tok;

    if (detail)
        error_at(p, code, p->at.number, t->start + 1, detail,
                 (long)strlen(detail));
    else
        error_at(p, code, p->at.number, t->start + 1, p->at.line + t->start,
                 t->length);
}

static void start_line(struct parser *p)
{
    struct place *a = &p->at;
    int in_comment = a->lx.in_comment;
    long end;

    while (a->next < p->size && p->source[a->next] == MB5_LINE_MARK) {
        a->number = 0;                           /* see mb5_pre.h */
        while (++a->next < p->size && p->source[a->next] != '\n')
            a->number = a->number * 10 + p->source[a->next] - '0';
        a->next++;
        a->number--;
    }
    end = a->next;

    a->line = p->source + a->next;
    while (end < p->size && p->source[end] != '\n')
        end++;
    mb5_lex_init(&a->lx, a->line, end - a->next);
    a->lx.dialect = p->dialect;
    a->lx.in_comment = in_comment;
    a->next = end + 1;
    a->number++;
}

/* Reads the next token. Comments are left out. At the end of a line the token
 * stays MB5_T_END until next_line(). */
static void advance(struct parser *p)
{
    struct place *a = &p->at;

    for (;;) {
        mb5_lex_next(&a->lx, &a->tok);
        if (a->tok.cls == MB5_T_COMMENT)
            continue;
        /* ACE: a line with ~ at its end goes on in the next one */
        if (ACE(p) && a->tok.cls == MB5_T_OPERATOR &&
            a->line[a->tok.start] == '~' && a->next < p->size) {
            start_line(p);
            continue;
        }
        /* so does one that ends inside a comment */
        if (a->tok.cls == MB5_T_END && a->lx.in_comment && a->next < p->size) {
            start_line(p);
            continue;
        }
        return;
    }
}

static int next_line(struct parser *p)
{
    if (p->at.next >= p->size) {
        p->at.eof = 1;
        p->at.tok.cls = MB5_T_END;
        p->at.tok.length = 0;
        return 0;
    }
    start_line(p);
    advance(p);
    return 1;
}

/* ------------------------------------------------------------- tokens --- */

static int at_end(const struct parser *p)
{
    return p->at.tok.cls == MB5_T_END;
}

static int is_key(const struct parser *p, int keyword)
{
    return p->at.tok.cls == MB5_T_KEYWORD && p->at.tok.keyword == keyword;
}

static int is_op(const struct parser *p, int c)
{
    return p->at.tok.cls == MB5_T_OPERATOR && p->at.tok.length == 1 &&
           p->at.line[p->at.tok.start] == c;
}

static int is_arrow(const struct parser *p)
{
    return p->at.tok.cls == MB5_T_OPERATOR && p->at.tok.length == 2;
}

static int upper(int c) { return c >= 'a' && c <= 'z' ? c - 32 : c; }

static int same_word(const char *a, const char *word, long length)
{
    long i;

    for (i = 0; i < length; i++)
        if (upper((unsigned char)a[i]) != word[i])
            return 0;
    return 1;
}

/* The current token is this word, as keyword or as name. */
static int is_word(const struct parser *p, const char *word, long length)
{
    const struct mb5_token *t = &p->at.tok;

    return (t->cls == MB5_T_KEYWORD || t->cls == MB5_T_NAME) &&
           t->length == length &&
           same_word(p->at.line + t->start, word, length);
}

static int accept_op(struct parser *p, int c)
{
    if (!is_op(p, c))
        return 0;
    advance(p);
    return 1;
}

static int accept_key(struct parser *p, int keyword)
{
    if (!is_key(p, keyword))
        return 0;
    advance(p);
    return 1;
}

static void expect_op(struct parser *p, int c)
{
    static const char all[] = "(),-=:#;+";

    if (!accept_op(p, c))
        error_at(p, MB5_E_EXPECTED, p->at.number, p->at.tok.start + 1,
                 strchr(all, c), 1);
}

static void expect_key(struct parser *p, int keyword)
{
    if (!accept_key(p, keyword))
        error(p, MB5_E_EXPECTED, mb5_keyword(keyword));
}

/* End of a statement: line, colon, or ELSE of an IF on one line. */
static int statement_ends(const struct parser *p)
{
    return at_end(p) || is_op(p, ':') || (p->single && is_key(p, MB5_K_ELSE));
}

/* A copy of the parser, one token further. Errors in it are not reported. */
static struct parser peek(const struct parser *p)
{
    struct parser q = *p;

    q.report = NULL;
    advance(&q);
    return q;
}

/* -------------------------------------------------------------- nodes --- */

static struct mb5_node dummy;      /* stands in when there is no memory */

static struct mb5_node *node(struct parser *p, int kind, int op)
{
    struct mb5_node *n = mb5_tree_alloc(p->tree, sizeof *n);

    if (!n) {
        p->failed = 0;
        error(p, MB5_E_MEMORY, NULL);
        p->failed = 1;
        p->fatal = 1;
        memset(&dummy, 0, sizeof dummy);
        return &dummy;
    }
    n->kind = (unsigned char)kind;
    n->op = (short)op;
    n->line = p->at.number;
    n->column = p->at.tok.start + 1;
    return n;
}

static void add(struct mb5_node *parent, struct mb5_node *child)
{
    struct mb5_node **q = &parent->child;

    if (child == &dummy || parent == &dummy)
        return;
    while (*q)
        q = &(*q)->next;
    *q = child;
}

static int suffix_type(int c)
{
    return c == '%' || c == '&' || c == '!' || c == '#' || c == '$' ? c : 0;
}

/* Node with the text of the current token; a type character goes to type. */
static struct mb5_node *take(struct parser *p, int kind)
{
    struct mb5_node *n = node(p, kind, -1);

    n->text = p->at.line + p->at.tok.start;
    n->length = p->at.tok.length;
    if (n->length > 1 && p->at.tok.cls == MB5_T_NAME) {
        n->suffix = (unsigned char)suffix_type(n->text[n->length - 1]);
        n->type = n->suffix;
        if (n->type)
            n->length--;
    }
    advance(p);
    return n;
}

static struct mb5_node *take_name(struct parser *p, int kind)
{
    if (p->at.tok.cls != MB5_T_NAME) {
        error(p, MB5_E_NO_NAME, NULL);
        return node(p, kind, -1);
    }
    return take(p, kind);
}

/* -------------------------------------------------------- expressions --- */

static struct mb5_node *expression(struct parser *p, int level);
static struct mb5_node *primary(struct parser *p);
static void run(struct parser *p, struct mb5_node *parent, const char *form,
                int stop);
static int starts(const struct parser *p, const char *form);

static struct mb5_node *empty(struct parser *p)
{
    return node(p, MB5_N_EMPTY, -1);
}

static struct mb5_node *value(struct parser *p, int want)
{
    struct mb5_node *n = expression(p, 0);

    n->want = (unsigned char)want;
    return n;
}

/* ------------------------------------------------- records of MB5 --- */

static int same_text(const char *a, long la, const char *b, long lb)
{
    long i;

    if (la != lb)
        return 0;
    for (i = 0; i < la; i++)
        if (upper((unsigned char)a[i]) != upper((unsigned char)b[i]))
            return 0;
    return 1;
}

static const struct mb5_node *find_type(const struct parser *p, const char *name, long length)
{
    const struct mb5_node *t = p->types;

    while (t && !same_text(t->text, t->length, name, length))
        t = t->next;
    return t;
}

/* The type of a variable, or NULL if it is no record. */
static const struct mb5_node *record_type(const struct parser *p, const struct mb5_node *n)
{
    const struct record *r, *found = NULL;
    int array = (n->flags & MB5_F_ARRAY) != 0;

    if (n->kind != MB5_N_NAME && n->kind != MB5_N_INDEX && n->kind != MB5_N_VARIABLE)
        return NULL;
    for (r = p->records; r; r = r->next)
        if (r->array == array && same_text(r->name->text, r->name->length, n->text, n->length)) {
            if (r->sub == p->sub)
                return r->type;
            if (!r->sub && r->shared)
                found = r;
        }
    return found ? found->type : NULL;
}

static void new_record(struct parser *p, const struct mb5_node *v, const struct mb5_node *type,
                       int shared)
{
    struct record *r = mb5_tree_alloc(p->tree, sizeof *r);

    if (!r) {
        p->fatal = 1;
        return;
    }
    r->name = v;
    r->type = type;
    r->array = (v->flags & MB5_F_ARRAY) != 0;
    r->shared = shared;
    r->sub = p->sub;
    r->next = p->records;
    p->records = r;
}

/* name becomes name.member */
static void join(struct parser *p, struct mb5_node *n, const struct mb5_node *member)
{
    char *s = mb5_tree_alloc(p->tree, (unsigned long)(n->length + member->length + 2));

    if (!s) {
        p->fatal = 1;
        return;
    }
    memcpy(s, n->text, (size_t)n->length);
    s[n->length] = '.';
    memcpy(s + n->length + 1, member->text, (size_t)member->length);
    n->text = s;
    n->length += member->length + 1;
}

/* The same node with the same children, but free to get more of them. */
static struct mb5_node *twin(struct parser *p, const struct mb5_node *n)
{
    struct mb5_node *t = node(p, n->kind, n->op);
    const struct mb5_node *c;
    struct mb5_node *d;

    if (t == &dummy)
        return t;
    *t = *n;
    t->child = t->next = NULL;
    for (c = n->child; c; c = c->next) {
        d = node(p, c->kind, c->op);
        if (d == &dummy)
            return t;
        *d = *c;
        d->next = NULL;
        add(t, d);
    }
    return t;
}

/* Adds all members of a record to parent; with declare they get their types. */
static void members(struct parser *p, struct mb5_node *parent, const struct mb5_node *v,
                    const struct mb5_node *type, int declare)
{
    const struct mb5_node *m, *inner;
    struct mb5_node *t, *w;

    for (m = type->child; m && !p->fatal; m = m->next) {
        t = twin(p, v);
        if (t == &dummy)
            return;
        join(p, t, m);
        t->tname = NULL;
        t->type = 0;
        if (m->type == MB5_TY_OBJECT) {
            inner = find_type(p, m->tname, m->tlength);
            if (inner)
                members(p, parent, t, inner, declare);
            continue;
        }
        if (declare) {
            t->type = m->type;
            if (m->child) {                      /* STRING * n */
                w = node(p, MB5_N_WORD, SIGN('*'));
                *w = *m->child;
                w->next = NULL;
                add(t, w);
            }
        }
        add(parent, t);
    }
}

/* LBOUND, UBOUND: all members have the same bounds. */
static struct mb5_node *first_member(struct parser *p, struct mb5_node *n)
{
    const struct mb5_node *type;
    struct mb5_node *list;

    n->flags |= MB5_F_ARRAY;
    if (!p->records || (type = record_type(p, n)) == NULL)
        return n;
    list = node(p, MB5_N_BLOCK, -1);
    members(p, list, n, type, 0);
    return list->child ? list->child : n;
}

/* An argument, or all members of a record. */
static void add_argument(struct parser *p, struct mb5_node *parent, struct mb5_node *n)
{
    const struct mb5_node *type = p->records ? record_type(p, n) : NULL;

    if (type)
        members(p, parent, n, type, 0);
    else
        add(parent, n);
}

static struct mb5_node *whole_number(struct parser *p, const char *text)
{
    struct mb5_node *n = node(p, MB5_N_NUMBER, -1);

    n->text = text;
    n->length = (long)strlen(text);
    return n;
}

/* Bytes of a record as an expression; the length of a text may be a CONST. */
static struct mb5_node *record_size(struct parser *p, const struct mb5_node *type)
{
    const struct mb5_node *m, *inner;
    struct mb5_node *sum = NULL, *n, *plus;

    for (m = type->child; m; m = m->next) {
        if (m->type == MB5_TY_OBJECT) {
            inner = find_type(p, m->tname, m->tlength);
            n = inner ? record_size(p, inner) : whole_number(p, "0");
        } else if (m->child) {
            n = twin(p, m->child->child);
        } else {
            n = whole_number(p, m->type == MB5_TY_INTEGER ? "2" : m->type == MB5_TY_DOUBLE ? "8"
                              : "4");
        }
        if (sum) {
            plus = node(p, MB5_N_BINARY, SIGN('+'));
            add(plus, sum);
            add(plus, n);
            n = plus;
        }
        sum = n;
    }
    return sum ? sum : whole_number(p, "0");
}

/* AS type behind a declared name. */
static void as_type(struct parser *p, struct mb5_node *v)
{
    static const struct { const char *name; int type; } names[] = {
        {"INTEGER", MB5_TY_INTEGER}, {"LONG", MB5_TY_LONG}, {"SINGLE", MB5_TY_SINGLE},
        {"DOUBLE", MB5_TY_DOUBLE}, {"STRING", MB5_TY_STRING}
    };
    const struct mb5_token *t = &p->at.tok;
    struct mb5_node *w;
    int i;

    if (p->dialect != MB5_MB5 || !accept_key(p, MB5_K_AS))
        return;
    for (i = 0; i < COUNT(names); i++)
        if (is_word(p, names[i].name, (long)strlen(names[i].name))) {
            v->type = (unsigned char)names[i].type;
            advance(p);
            if (v->type == MB5_TY_STRING && is_op(p, '*')) {
                w = node(p, MB5_N_WORD, SIGN('*'));
                advance(p);
                add(w, value(p, 'n'));
                add(v, w);
            }
            return;
        }
    if (t->cls != MB5_T_NAME || !find_type(p, p->at.line + t->start, t->length)) {
        error(p, MB5_E_TYPE_UNKNOWN, NULL);
        return;
    }
    v->type = MB5_TY_OBJECT;
    v->tname = p->at.line + t->start;
    v->tlength = t->length;
    advance(p);
}

/* Adds a declared variable, or all members of a record. */
static void add_variable(struct parser *p, struct mb5_node *parent, struct mb5_node *v,
                         int shared)
{
    const struct mb5_node *type;

    if (p->dialect != MB5_MB5 || v->type != MB5_TY_OBJECT || p->failed ||
        (type = find_type(p, v->tname, v->tlength)) == NULL) {
        add(parent, v);
        return;
    }
    new_record(p, v, type, shared);
    members(p, parent, v, type, 1);
}

/* (1 TO n) in DIM */
static void bounds(struct parser *p, struct mb5_node *v)
{
    struct mb5_node *n, *to;

    expect_op(p, '(');
    v->flags |= MB5_F_ARRAY;
    if (!is_op(p, ')')) {
        do {
            n = value(p, 'n');
            if (p->dialect == MB5_MB5 && is_key(p, MB5_K_TO)) {
                to = node(p, MB5_N_BINARY, MB5_K_TO);
                advance(p);
                add(to, n);
                add(to, value(p, 'n'));
                n = to;
            }
            add(v, n);
        } while (!p->failed && accept_op(p, ','));
    }
    expect_op(p, ')');
}

/* (a,b,...) behind a name; () gives no children. */
static void arguments(struct parser *p, struct mb5_node *n)
{
    expect_op(p, '(');
    n->flags |= MB5_F_ARRAY;
    if (!is_op(p, ')')) {
        do {
            add_argument(p, n, value(p, 'x'));
        } while (!p->failed && accept_op(p, ','));
    }
    expect_op(p, ')');
}

/* name, name(...), for ACE ->member, ->member(...) behind it, for MB5 .member
 * behind name(...) */
static struct mb5_node *variable(struct parser *p)
{
    struct mb5_node *n, *m;

    if (p->at.tok.cls != MB5_T_NAME)
        error(p, MB5_E_NO_VARIABLE, NULL);
    n = take_name(p, MB5_N_NAME);
    if (is_op(p, '(')) {
        n->kind = MB5_N_INDEX;
        arguments(p, n);
        if (p->dialect == MB5_MB5 && is_op(p, '.')) {
            advance(p);
            if (p->at.tok.cls != MB5_T_NAME && p->at.tok.cls != MB5_T_KEYWORD)
                error(p, MB5_E_NO_NAME, NULL);
            else
                join(p, n, take(p, MB5_N_NAME));
        }
    }
    while (ACE(p) && is_arrow(p) && !p->failed) {
        advance(p);
        if (p->at.tok.cls == MB5_T_KEYWORD)      /* members may be called so */
            m = take(p, MB5_N_MEMBER);
        else
            m = take_name(p, MB5_N_MEMBER);
        add(m, n);
        if (is_op(p, '('))
            arguments(p, m);
        n = m;
    }
    return n;
}

/* For MB5 the first entry is as good as any: a word without AmigaBASIC form
 * has only one, and where both differ the one of ACE comes first. */
static const struct syntax *find(const struct syntax *table, int count,
                                 int keyword, enum mb5_dialect dialect)
{
    int i;

    for (i = 0; i < count; i++)
        if (table[i].keyword == keyword &&
            (dialect == MB5_MB5 || (table[i].dialects & dialect)))
            return &table[i];
    return NULL;
}

int mb5_function_type(int keyword)
{
    const struct syntax *s = find(functions, COUNT(functions), keyword, MB5_MB5);

    return s ? s->type : 0;
}

/* Picks the form that fits the current token; the last one is the default. */
static const char *choose(const struct parser *p, const char *form)
{
    const char *next;

    while ((next = strchr(form, '/')) != NULL) {
        if (starts(p, form))
            break;
        form = next + 1;
    }
    return form;
}

static struct mb5_node *function(struct parser *p)
{
    int key = p->at.tok.keyword;
    const struct syntax *s = find(functions, COUNT(functions), key, p->dialect);
    struct mb5_node *n = node(p, MB5_N_FUNCTION, key);

    if (key == MB5_K_FN) {                       /* FN name(...) */
        advance(p);
        n = take_name(p, MB5_N_INDEX);
        n->flags |= MB5_F_FN;
        if (is_op(p, '('))
            arguments(p, n);
        return n;
    }
    if (ACE(p) && key == MB5_K_INVOKE) {
        advance(p);
        add(n, variable(p));
        return n;
    }
    if (ACE(p) && key == MB5_K_SIZEOF) {
        n->type = MB5_TY_LONG;
        advance(p);
        expect_op(p, '(');
        key = p->at.tok.cls == MB5_T_KEYWORD ? p->at.tok.keyword : -1;
        add(n, key >= 0 ? take(p, MB5_N_WORD) : variable(p));
        if (key >= 0 && n->child)
            n->child->op = key;
        expect_op(p, ')');
        return n;
    }
    if (!s) {
        error(p, MB5_E_EXPRESSION, NULL);
        return n;
    }
    n->type = (unsigned char)s->type;
    advance(p);
    run(p, n, choose(p, s->form), 0);
    if (key == MB5_K_POINT && n->child && !n->child->next)
        n->type = '!';                           /* POINT(n): where the last point is */
    if (p->records && !p->failed && n->child) {
        if ((key == MB5_K_LBOUND || key == MB5_K_UBOUND)) {
            struct mb5_node *next = n->child->next;

            n->child = first_member(p, n->child);
            n->child->next = next;
        } else if (key == MB5_K_LEN && record_type(p, n->child)) {
            n = record_size(p, record_type(p, n->child));
            n->flags |= MB5_F_PAREN;
        }
    }
    return n;
}

/* ACE: *%address and so on. NULL if there is none. */
static struct mb5_node *indirect(struct parser *p)
{
    struct mb5_node *n;
    long next = p->at.tok.start + 1;
    int c;

    if (!ACE(p) || !is_op(p, '*') || next >= p->at.lx.length)
        return NULL;
    c = p->at.line[next];
    if (c != '%' && c != '&' && c != '!')
        return NULL;
    n = node(p, MB5_N_INDIRECT, -1);
    n->type = (unsigned char)c;
    p->at.lx.pos = next + 1;       /* &a would be read as a number otherwise */
    advance(p);
    add(n, primary(p));
    return n;
}

static struct mb5_node *primary(struct parser *p)
{
    struct mb5_node *n;

    switch (p->at.tok.cls) {
    case MB5_T_NUMBER:
        return take(p, MB5_N_NUMBER);
    case MB5_T_STRING:
        n = take(p, MB5_N_STRING);
        n->type = MB5_TY_STRING;
        return n;
    case MB5_T_ATOM:
        n = take(p, MB5_N_ATOM);
        n->type = MB5_TY_ATOM;
        return n;
    case MB5_T_NAME:
        return variable(p);
    case MB5_T_KEYWORD:
        return function(p);
    default:
        break;
    }
    if (accept_op(p, '(')) {
        n = expression(p, 0);
        n->flags |= MB5_F_PAREN;
        expect_op(p, ')');
        return n;
    }
    if (ACE(p) && is_op(p, '@')) {
        n = node(p, MB5_N_ADDRESS, -1);
        advance(p);
        add(n, variable(p));
        n->type = MB5_TY_LONG;
        return n;
    }
    if ((n = indirect(p)) != NULL)
        return n;
    error(p, MB5_E_EXPRESSION, NULL);
    return empty(p);
}

enum { L_IMP = 1, L_EQV, L_XOR, L_OR, L_AND, L_NOT, L_COMPARE, L_ADD, L_MOD,
       L_INTDIV, L_MUL, L_SIGN, L_POWER };

/* Level of the operator at the current token, 0 if there is none. */
static int operator_level(const struct parser *p, int *op)
{
    const struct mb5_token *t = &p->at.tok;

    if (t->cls == MB5_T_KEYWORD) {
        *op = t->keyword;
        switch (t->keyword) {
        case MB5_K_IMP: return L_IMP;
        case MB5_K_EQV: return L_EQV;
        case MB5_K_XOR: return L_XOR;
        case MB5_K_OR:  return L_OR;
        case MB5_K_AND: return L_AND;
        case MB5_K_MOD: return L_MOD;
        }
        return 0;
    }
    if (t->cls != MB5_T_OPERATOR || t->length != 1)
        return 0;
    *op = SIGN(p->at.line[t->start]);
    switch (p->at.line[t->start]) {
    case '<': case '>': case '=': return L_COMPARE;
    case '+': case '-': return L_ADD;
    case '\\': return L_INTDIV;
    case '*': case '/': return L_MUL;
    case '^': return L_POWER;
    }
    return 0;
}

static struct mb5_node *expression(struct parser *p, int level)
{
    struct mb5_node *left, *n;
    int op, l;

    if (p->depth >= MAX_DEPTH) {
        error(p, MB5_E_NESTING, NULL);
        return empty(p);
    }
    p->depth++;
    if (is_key(p, MB5_K_NOT)) {
        left = node(p, MB5_N_UNARY, MB5_K_NOT);
        advance(p);
        add(left, expression(p, L_NOT));
    } else if (is_op(p, '-') || is_op(p, '+')) {
        left = node(p, MB5_N_UNARY, SIGN(is_op(p, '-') ? '-' : '+'));
        advance(p);
        add(left, expression(p, L_SIGN));
    } else {
        left = primary(p);
    }
    while (!p->failed && (l = operator_level(p, &op)) > level) {
        n = node(p, MB5_N_BINARY, op);
        advance(p);
        if (l == L_COMPARE) {                    /* <=  =<  <>  ><  >=  => */
            int first = op - MB5_OP_SIGN;
            int second = is_op(p, '=') ? '=' : is_op(p, '<') ? '<'
                       : is_op(p, '>') ? '>' : 0;
            if (second && second != first) {
                n->op = first + second == '<' + '=' ? MB5_OP_LE
                      : first + second == '>' + '=' ? MB5_OP_GE : MB5_OP_NE;
                advance(p);
            }
        }
        add(n, left);
        add(n, expression(p, l));
        left = n;
    }
    p->depth--;
    return left;
}

/* ---------------------------------------------- forms of mb5_syntax.h --- */

/* Behind the element at s, including a whole group. */
static const char *skip(const char *s)
{
    int depth = 0;

    if (*s == '<') {
        while (*s != '>')
            s++;
    } else if (*s == '[' || *s == '{') {
        do {
            if (*s == '[' || *s == '{')
                depth++;
            else if (*s == ']' || *s == '}')
                depth--;
            s++;
        } while (depth);
        return s;
    }
    return s + 1;
}

/* Length of the word of <A|B> that is the current token, 0 if none is. */
static long word_in(const struct parser *p, const char *s)
{
    const char *e;

    for (s++; ; s = e + 1) {
        for (e = s; *e != '|' && *e != '>'; e++)
            ;
        if (is_word(p, s, e - s))
            return e - s;
        if (*e == '>')
            return 0;
    }
}

static int is_expression(const struct parser *p)
{
    return !statement_ends(p) && !is_op(p, ',') && !is_op(p, ')') &&
           !is_op(p, ';');
}

/* Behind the bracket that closes the one at the current token. */
static struct parser behind_bracket(const struct parser *p)
{
    struct parser q = *p;
    int depth = 0;

    q.report = NULL;
    while (!at_end(&q)) {
        depth += is_op(&q, '(') - is_op(&q, ')');
        advance(&q);
        if (depth <= 0)
            break;
    }
    return q;
}

/* (...)-( */
static int starts_rect(const struct parser *p)
{
    struct parser q;

    if (!is_op(p, '('))
        return 0;
    q = behind_bracket(p);
    if (!is_op(&q, '-'))
        return 0;
    advance(&q);
    return is_op(&q, '(');
}

static int starts(const struct parser *p, const char *s)
{
    switch (*s) {
    case '<':
        return word_in(p, s) != 0;
    case 'p':
        return is_op(p, '(') || is_key(p, MB5_K_STEP);
    case 'q':
        return is_op(p, '(');
    case 'r':
        return starts_rect(p);
    case 'n': case 's': case 'x': case 'v': case 'a': case 'o':
    case 't':
        return is_expression(p);
    case 'f':
        return is_op(p, '#') || is_expression(p);
    case 'l':
        return p->at.tok.cls == MB5_T_NAME || p->at.tok.cls == MB5_T_NUMBER;
    case 'N': case 'S': case 'X': case 'R':
        return is_expression(p) || starts(p, s + 1);
    case '[': case '{':
        return starts(p, s + 1) || starts(p, skip(s));
    case '\0': case '/': case ']': case '}':
        return 0;
    default:
        return is_op(p, *s);
    }
}

static struct mb5_node *point(struct parser *p)
{
    struct mb5_node *n = node(p, MB5_N_POINT, -1);

    if (accept_key(p, MB5_K_STEP))
        n->op = MB5_K_STEP;
    expect_op(p, '(');
    add(n, value(p, 'n'));
    expect_op(p, ',');
    add(n, value(p, 'n'));
    expect_op(p, ')');
    return n;
}

static struct mb5_node *target(struct parser *p)
{
    if (p->at.tok.cls != MB5_T_NAME && p->at.tok.cls != MB5_T_NUMBER)
        error(p, MB5_E_NO_LABEL, NULL);
    return take(p, MB5_N_TARGET);
}

/* Follows the form and adds what it finds to parent. stop closes a group. */
static void run(struct parser *p, struct mb5_node *parent, const char *s,
                int stop)
{
    struct mb5_node *n;
    long length;

    for (; *s && *s != stop && *s != '/' && !p->failed; s = skip(s)) {
        switch (*s) {
        case '<':
            length = word_in(p, s);
            if (!length) {
                error_at(p, MB5_E_EXPECTED, p->at.number, p->at.tok.start + 1,
                         s + 1, (long)strcspn(s + 1, "|>"));
                break;
            }
            n = node(p, MB5_N_WORD, p->at.tok.keyword);
            n->text = p->at.line + p->at.tok.start;
            n->length = length;
            advance(p);
            add(parent, n);
            break;
        case 'n': case 's': case 'x':
            add(parent, value(p, *s));
            break;
        case 'N': case 'S': case 'X':
            add(parent, is_expression(p) ? value(p, *s + 32) : empty(p));
            break;
        case 'v': case 'a':
            if (*s == 'a' && p->at.tok.cls != MB5_T_NAME)
                error(p, MB5_E_NO_ARRAY, NULL);
            n = variable(p);
            n->want = 'x';
            if (*s == 'a' && !ACE(p) && n->kind == MB5_N_INDEX && !n->child)
                error_at(p, MB5_E_SYNTAX, n->line, n->column, "()", 2);
            if (*s == 'a')
                n->flags |= MB5_F_ARRAY;
            add(parent, n);
            break;
        case 'f':
            accept_op(p, '#');
            add(parent, value(p, 'n'));
            break;
        case 'o':
            if (is_key(p, MB5_K_ON) || is_key(p, MB5_K_OFF)) {
                add(parent, node(p, MB5_N_WORD, p->at.tok.keyword));
                advance(p);
            } else {
                add(parent, value(p, 'n'));
            }
            break;
        case 't':
            if (is_key(p, MB5_K_BUTTON) || is_key(p, MB5_K_STRING) ||
                is_key(p, MB5_K_LONGINT) || is_key(p, MB5_K_POTX) ||
                is_key(p, MB5_K_POTY)) {
                add(parent, node(p, MB5_N_WORD, p->at.tok.keyword));
                advance(p);
            } else {
                add(parent, value(p, 'n'));
            }
            break;
        case 'l':
            add(parent, target(p));
            break;
        case 'p': case 'q':
            add(parent, point(p));
            break;
        case 'R':
            if (!starts_rect(p)) {
                add(parent, is_expression(p) ? value(p, 'x') : empty(p));
                break;
            }
            /* fall through */
        case 'r':
            if (!ACE(p) && is_key(p, MB5_K_STEP))
                error(p, MB5_E_SYNTAX, NULL);
            n = node(p, MB5_N_RECT, -1);
            add(n, point(p));
            expect_op(p, '-');
            add(n, point(p));
            add(parent, n);
            break;
        case '[':
            if (starts(p, s + 1))
                run(p, parent, s + 1, ']');
            break;
        case '{':
            while (!p->failed && starts(p, s + 1))
                run(p, parent, s + 1, '}');
            break;
        default:
            if (*s == '#' && is_op(p, '#'))
                parent->type = '#';      /* WIDTH #1,80 is not WIDTH 1,80 */
            if (*s == '-' && s[1] != 'p' && is_op(p, '-'))    /* LIST 10- is not LIST 10 */
                add(parent, node(p, MB5_N_WORD, SIGN('-')));
            expect_op(p, *s);
        }
    }
}

/* --------------------------------------------------------- statements --- */

static struct mb5_node *block(struct parser *p);

/* What ends a block, seen from the current token; 0 if nothing does.
 * END IF is -IF and so on. */
static int ender(const struct parser *p)
{
    struct parser q;

    if (p->next_pending)
        return MB5_K_NEXT;
    if (p->at.tok.cls != MB5_T_KEYWORD)
        return 0;
    switch (p->at.tok.keyword) {
    case MB5_K_NEXT: case MB5_K_WEND: case MB5_K_ELSE: case MB5_K_ELSEIF:
    case MB5_K_UNTIL: case MB5_K_LOOP:
        return p->at.tok.keyword;
    case MB5_K_CASE:
        return p->in_typecase ? MB5_K_CASE : 0;
    case MB5_K_END:
        q = peek(p);
        if (q.at.tok.cls != MB5_T_KEYWORD)
            return 0;
        switch (q.at.tok.keyword) {
        case MB5_K_IF: case MB5_K_SUB: case MB5_K_CASE: case MB5_K_BLOCK:
        case MB5_K_METHOD: case MB5_K_TYPECASE: case MB5_K_STRUCT:
        case MB5_K_CLASS: case MB5_K_GENERIC: case MB5_K_SELECT:
        case MB5_K_TYPE: case MB5_K_FUNCTION:
            return -q.at.tok.keyword;
        }
    }
    return 0;
}

static void accept_end(struct parser *p, int end)
{
    advance(p);
    if (end < 0)
        advance(p);
}

static void no_end(struct parser *p, const struct mb5_node *start, int keyword)
{
    const char *name = mb5_keyword(keyword);

    error_at(p, MB5_E_NO_END, start->line, start->column, name,
             (long)strlen(name));
}

/* block, then the given end. start is for the message. */
static struct mb5_node *block_until(struct parser *p,
                                    const struct mb5_node *start, int end,
                                    int keyword)
{
    struct mb5_node *b = block(p);

    if (ender(p) == end)
        accept_end(p, end);
    else
        no_end(p, start, keyword);
    return b;
}

static void skip_line(struct parser *p)
{
    while (!at_end(p))
        advance(p);
}

/* An error in the head of a block must not hide the block. */
static void recover(struct parser *p)
{
    if (p->failed && !p->fatal) {
        p->tree->hard++;
        skip_line(p);
        p->failed = 0;
    }
}

/* Stands for a statement with an error, which AmigaBASIC reports when it gets
 * there and not before. */
static struct mb5_node *wrong(struct parser *p)
{
    struct mb5_node *n = node(p, MB5_N_COMMAND, MB5_K_ERROR);

    n->flags = MB5_F_WRONG;
    n->type = p->missing ? 22 : 2;
    skip_line(p);
    p->failed = 0;
    return n;
}

static struct mb5_node *jump(struct parser *p)
{
    struct mb5_node *b = node(p, MB5_N_BLOCK, -1);
    struct mb5_node *n = node(p, MB5_N_COMMAND, MB5_K_GOTO);

    add(n, target(p));
    add(b, n);
    return b;
}

/* Statements behind THEN or ELSE on the same line. */
static struct mb5_node *branch(struct parser *p)
{
    struct mb5_node *b, *n;
    int old = p->single, name;

    if (p->at.tok.cls == MB5_T_NUMBER)
        return jump(p);
    p->single = 1;
    name = p->at.tok.cls == MB5_T_NAME;
    b = block(p);
    p->single = old;
    n = b->child;
    if (name && n && !n->next && n->kind == MB5_N_CALL &&
        n->child->kind == MB5_N_NAME && !n->child->suffix)
        n->flags |= MB5_F_JUMP;
    return b;
}

static struct mb5_node *if_statement(struct parser *p)
{
    struct mb5_node *n = node(p, MB5_N_IF, -1), *last = n, *b, *m;
    int e;

    advance(p);
    add(n, value(p, 'n'));
    if (accept_key(p, MB5_K_GOTO)) {
        add(n, jump(p));
    } else {
        expect_key(p, MB5_K_THEN);
        if (at_end(p) && !p->failed && !p->single) {
            /* several lines; ELSEIF becomes an IF inside ELSE */
            add(n, block(p));
            while ((e = ender(p)) == MB5_K_ELSEIF) {
                b = node(p, MB5_N_BLOCK, -1);
                m = node(p, MB5_N_IF, -1);
                add(last, b);
                add(b, m);
                last = m;
                advance(p);
                add(m, value(p, 'n'));
                expect_key(p, MB5_K_THEN);
                recover(p);
                add(m, block(p));
                if (p->fatal)
                    return n;
            }
            if (e == MB5_K_ELSE) {
                advance(p);
                add(last, block(p));
                e = ender(p);
            }
            if (e == -MB5_K_IF)
                accept_end(p, e);
            else
                no_end(p, n, MB5_K_IF);
            return n;
        }
        if (!p->failed)
            add(n, branch(p));
    }
    /* ELSE on the same line, also as :ELSE */
    while (!p->failed && is_op(p, ':')) {
        struct parser q = peek(p);
        if (!is_op(&q, ':') && !is_key(&q, MB5_K_ELSE))
            break;
        advance(p);
    }
    if (!p->failed && accept_key(p, MB5_K_ELSE))
        add(n, branch(p));
    return n;
}

/* NEXT i% for FOR i is let through: DEFINT may have made them the same. */
static int same_name(const struct mb5_node *a, const struct mb5_node *b)
{
    long i;

    if (a->length != b->length ||
        (a->suffix && b->suffix && a->suffix != b->suffix))
        return 0;
    for (i = 0; i < a->length; i++)
        if (upper((unsigned char)a->text[i]) != upper((unsigned char)b->text[i]))
            return 0;
    return 1;
}

static struct mb5_node *for_statement(struct parser *p)
{
    struct mb5_node *n = node(p, MB5_N_FOR, -1), *name;

    advance(p);
    add(n, take_name(p, MB5_N_NAME));
    expect_op(p, '=');
    add(n, value(p, 'n'));
    expect_key(p, MB5_K_TO);
    add(n, value(p, 'n'));
    add(n, accept_key(p, MB5_K_STEP) ? value(p, 'n') : empty(p));
    recover(p);
    add(n, block(p));
    if (ender(p) != MB5_K_NEXT) {
        no_end(p, n, MB5_K_FOR);
        return n;
    }
    if (p->next_pending)
        p->next_pending = 0;
    else
        advance(p);
    if (!statement_ends(p)) {
        name = take_name(p, MB5_N_NAME);
        if (!p->failed && !p->fatal && n->child->length &&
            !same_name(name, n->child))
            error_at(p, MB5_E_EXPECTED, name->line, name->column,
                     n->child->text, n->child->length);
        if (accept_op(p, ','))
            p->next_pending = 1;
    }
    return n;
}

static struct mb5_node *loop_statement(struct parser *p)
{
    struct mb5_node *n = node(p, MB5_N_LOOP, p->at.tok.keyword), *b;

    advance(p);
    if (n->op == MB5_K_WHILE) {
        add(n, value(p, 'n'));
        recover(p);
        add(n, block_until(p, n, MB5_K_WEND, MB5_K_WHILE));
    } else {
        b = block_until(p, n, MB5_K_UNTIL, MB5_K_REPEAT);
        if (!p->failed)
            add(n, value(p, 'n'));
        add(n, b);
    }
    return n;
}

/* [WHILE|UNTIL condition] of a DO loop; UNTIL x becomes x = 0. */
static struct mb5_node *loop_condition(struct parser *p)
{
    struct mb5_node *n, *zero;
    int until = is_key(p, MB5_K_UNTIL);

    if (!until && !is_key(p, MB5_K_WHILE))
        return empty(p);
    advance(p);
    if (!until)
        return value(p, 'n');
    n = node(p, MB5_N_BINARY, SIGN('='));
    zero = node(p, MB5_N_NUMBER, -1);
    zero->text = "0";
    zero->length = 1;
    add(n, value(p, 'n'));
    add(n, zero);
    return n;
}

/* MB5: DO ... LOOP as in QBasic */
static struct mb5_node *do_statement(struct parser *p)
{
    struct mb5_node *n = node(p, MB5_N_LOOP, MB5_K_DO), *b;

    advance(p);
    add(n, loop_condition(p));
    if (!p->failed && !statement_ends(p))
        error(p, MB5_E_SYNTAX, NULL);
    recover(p);
    b = block_until(p, n, MB5_K_LOOP, MB5_K_DO);
    add(n, p->failed ? empty(p) : loop_condition(p));
    add(n, b);
    return n;
}

/* One entry behind CASE: value, value TO value, IS < value */
static struct mb5_node *select_entry(struct parser *p)
{
    struct mb5_node *n, *w;
    int first, second;

    if (is_word(p, "IS", 2) && p->at.tok.cls == MB5_T_NAME) {
        struct parser q = peek(p);
        first = is_op(&q, '<') ? '<' : is_op(&q, '>') ? '>' : is_op(&q, '=') ? '=' : 0;
        if (first) {
            advance(p);
            advance(p);
            second = is_op(p, '<') ? '<' : is_op(p, '>') ? '>' : is_op(p, '=') ? '=' : 0;
            n = node(p, MB5_N_WORD, SIGN(first));
            if (second && second != first) {
                n->op = first + second == '<' + '=' ? MB5_OP_LE
                      : first + second == '>' + '=' ? MB5_OP_GE : MB5_OP_NE;
                advance(p);
            }
            add(n, value(p, 'x'));
            return n;
        }
    }
    n = value(p, 'x');
    if (!accept_key(p, MB5_K_TO))
        return n;
    w = node(p, MB5_N_WORD, MB5_K_TO);
    add(w, n);
    add(w, value(p, 'x'));
    return w;
}

/* MB5: SELECT CASE as in QBasic */
static struct mb5_node *select_statement(struct parser *p)
{
    struct mb5_node *n = node(p, MB5_N_CASE, MB5_K_SELECT), *w;
    int old = p->in_typecase, single = p->single;

    advance(p);
    expect_key(p, MB5_K_CASE);
    add(n, value(p, 'x'));
    recover(p);
    p->single = 0;
    while (!p->failed && !p->fatal) {
        if (accept_op(p, ':'))
            continue;
        if (at_end(p)) {
            if (!next_line(p))
                break;
            continue;
        }
        if (ender(p) == -MB5_K_SELECT) {
            accept_end(p, -MB5_K_SELECT);
            p->single = single;
            return n;
        }
        w = node(p, MB5_N_WORD, MB5_K_CASE);
        expect_key(p, MB5_K_CASE);
        if (!accept_key(p, MB5_K_ELSE))
            do {
                add(w, select_entry(p));
            } while (!p->failed && accept_op(p, ','));
        if (!p->failed && !statement_ends(p))
            error(p, MB5_E_SYNTAX, NULL);
        recover(p);
        add(n, w);
        p->in_typecase = 1;
        add(n, block(p));
        p->in_typecase = old;
    }
    p->single = single;
    no_end(p, n, MB5_K_SELECT);
    return n;
}

/* ACE. CASE: every line is "condition : statements".
 * TYPECASE: blocks that start with CASE and the name of a class. */
static struct mb5_node *case_statement(struct parser *p)
{
    struct mb5_node *n = node(p, MB5_N_CASE, p->at.tok.keyword);
    int typecase = n->op == MB5_K_TYPECASE, old;

    advance(p);
    if (typecase)
        add(n, variable(p));
    while (!p->failed) {
        if (accept_op(p, ':'))
            continue;
        if (at_end(p)) {
            if (!next_line(p))
                break;
            continue;
        }
        if (ender(p) == -n->op) {
            accept_end(p, -n->op);
            return n;
        }
        if (typecase) {
            expect_key(p, MB5_K_CASE);
            if (accept_key(p, MB5_K_ELSE))
                add(n, empty(p));
            else
                add(n, take_name(p, MB5_N_NAME));
            old = p->in_typecase;
            p->in_typecase = 1;
            add(n, block(p));
            p->in_typecase = old;
        } else {
            add(n, value(p, 'n'));
            expect_op(p, ':');
            old = p->single;
            p->single = 1;
            if (!p->failed)
                add(n, block(p));
            p->single = old;
        }
    }
    no_end(p, n, n->op);
    return n;
}

/* ------------------------------------------------------ declarations --- */

static int type_of_keyword(int keyword)
{
    switch (keyword) {
    case MB5_K_ADDRESS: case MB5_K_LONGINT: return MB5_TY_LONG;
    case MB5_K_SHORTINT: return MB5_TY_INTEGER;
    case MB5_K_SINGLE:   return MB5_TY_SINGLE;
    case MB5_K_STRING:   return MB5_TY_STRING;
    case MB5_K_ATOM:     return MB5_TY_ATOM;
    case MB5_K_BYTE:     return MB5_TY_BYTE;
    }
    return 0;
}

/* LONGINT and so on in front of a name. 0 if there is none. */
static int accept_type(struct parser *p)
{
    int type = 0;

    if (ACE(p) && p->at.tok.cls == MB5_T_KEYWORD)
        type = type_of_keyword(p->at.tok.keyword);
    if (type)
        advance(p);
    return type;
}

/* SIZE n, ADDRESS n behind a variable */
static void attribute(struct parser *p, struct mb5_node *v)
{
    struct mb5_node *w = node(p, MB5_N_WORD, p->at.tok.keyword);

    advance(p);
    add(w, value(p, 'n'));
    add(v, w);
}

/* [type] name; type may be the name of a STRUCT or CLASS, or an atom */
static struct mb5_node *typed_name(struct parser *p)
{
    int type = accept_type(p), pointer = 0;
    const char *tname = NULL;
    long tlength = 0;
    struct mb5_node *n;

    if (ACE(p) && type)
        pointer = accept_op(p, '*');
    if (!type && ACE(p) && (p->at.tok.cls == MB5_T_NAME ||
                            p->at.tok.cls == MB5_T_ATOM)) {
        struct parser q = peek(p);
        pointer = is_op(&q, '*');
        if (pointer || q.at.tok.cls == MB5_T_NAME) {
            tname = p->at.line + p->at.tok.start;
            tlength = p->at.tok.length;
            type = p->at.tok.cls == MB5_T_ATOM ? MB5_TY_ATOM : MB5_TY_OBJECT;
            advance(p);
            if (pointer)
                advance(p);
        }
    }
    n = take_name(p, MB5_N_VARIABLE);
    if (type)
        n->type = (unsigned char)type;
    if (pointer)
        n->flags |= MB5_F_POINTER;
    n->tname = tname;
    n->tlength = tlength;
    return n;
}

/* declared: of a DECLARE */
static struct mb5_node *parameters(struct parser *p, int declared)
{
    struct mb5_node *list = node(p, MB5_N_PARAMS, -1), *v;
    struct parser q;

    if (!accept_op(p, '('))
        return list;
    if (!is_op(p, ')')) {
        do {
            v = typed_name(p);
            if (is_op(p, '('))                   /* array: a(1) or a() */
                arguments(p, v);
            if (declared && p->dialect == MB5_MB5 && is_key(p, MB5_K_AS)) {
                q = peek(p);                     /* AS ANY: nobody checks it here */
                if (is_word(&q, "ANY", 3)) {
                    advance(p);
                    advance(p);
                }
            }
            as_type(p, v);
            add_variable(p, list, v, 0);
        } while (!p->failed && accept_op(p, ','));
    }
    expect_op(p, ')');
    return list;
}

/* DIM, SHARED, STATIC, COMMON, GLOBAL, LONGINT a, STRING b$ SIZE 10 ... */
static struct mb5_node *variables(struct parser *p)
{
    struct mb5_node *n = node(p, MB5_N_DIM, p->at.tok.keyword), *v, *w;
    int type = type_of_keyword(n->op);

    advance(p);
    if ((n->op == MB5_K_DIM || n->op == MB5_K_REDIM || (n->op == MB5_K_COMMON && p->dialect == MB5_MB5)) &&
        accept_key(p, MB5_K_SHARED))
        n->flags |= MB5_F_SHARED;
    /* These every SUB knows without SHARED. */
    if (n->op == MB5_K_GLOBAL || (n->op == MB5_K_COMMON && p->dialect == MB5_ACE))
        n->flags |= MB5_F_SHARED;
    if (n->op == MB5_K_EXTERNAL) {
        n->flags |= MB5_F_SHARED;
        if (accept_key(p, MB5_K_FUNCTION))
            n->flags |= MB5_F_FN;
    }
    if (!type)
        type = accept_type(p);
    do {
        v = take_name(p, MB5_N_VARIABLE);
        if (type)
            v->type = (unsigned char)type;
        if (is_op(p, '('))
            bounds(p, v);
        as_type(p, v);
        if (n->op == MB5_K_SHARED && !v->type && p->records && p->sub) {
            const struct mb5_node *t;
            int sub = p->sub;

            p->sub = 0;                          /* SHARED rec without AS */
            t = record_type(p, v);
            p->sub = sub;
            if (t) {
                v->type = MB5_TY_OBJECT;
                v->tname = t->text;
                v->tlength = t->length;
            }
        }
        while (ACE(p) && !p->failed &&
               (is_key(p, MB5_K_SIZE) || is_key(p, MB5_K_ADDRESS)))
            attribute(p, v);
        if (ACE(p) && is_op(p, '=')) {
            w = node(p, MB5_N_WORD, SIGN('='));
            advance(p);
            add(w, value(p, 'x'));
            add(v, w);
        }
        add_variable(p, n, v, n->flags & MB5_F_SHARED);
    } while (!p->failed && accept_op(p, ','));
    return n;
}

static struct mb5_node *const_statement(struct parser *p)
{
    struct mb5_node *n = node(p, MB5_N_DIM, MB5_K_CONST), *v;

    advance(p);
    do {
        v = take_name(p, MB5_N_VARIABLE);
        expect_op(p, '=');
        add(v, value(p, 'x'));
        add(n, v);
    } while (!p->failed && accept_op(p, ','));
    return n;
}

/* DEFINT a-c,x: the second letter of a range has MB5_F_ARRAY */
static struct mb5_node *deftype_statement(struct parser *p)
{
    struct mb5_node *n = node(p, MB5_N_COMMAND, p->at.tok.keyword), *a;
    int second = 0;

    advance(p);
    do {
        /* ACE takes the first letter of a longer name */
        if (p->at.tok.cls != MB5_T_NAME || (!ACE(p) && p->at.tok.length != 1)) {
            error(p, MB5_E_NO_LETTER, NULL);
            break;
        }
        a = take(p, MB5_N_WORD);
        if (second)
            a->flags = MB5_F_ARRAY;
        add(n, a);
        second = !second && is_op(p, '-');
    } while (accept_op(p, second ? '-' : ','));
    return n;
}

static struct mb5_node *sub_statement(struct parser *p)
{
    struct mb5_node *n = node(p, MB5_N_SUB, p->at.tok.keyword), *name;
    int type, key = n->op;

    advance(p);
    type = accept_type(p);
    name = take_name(p, MB5_N_NAME);
    n->text = name->text;
    n->length = name->length;
    n->suffix = name->suffix;
    n->type = (unsigned char)(type ? type : name->type);
    p->sub = ++p->subs;
    add(n, parameters(p, 0));
    while (!p->failed &&
           (is_key(p, MB5_K_STATIC) ||
            (ACE(p) && (is_key(p, MB5_K_EXTERNAL) || is_key(p, MB5_K_CALLBACK) ||
                        is_key(p, MB5_K_INVOKABLE) ||
                        is_key(p, MB5_K_TASKPROC))))) {
        add(n, node(p, MB5_N_WORD, p->at.tok.keyword));
        advance(p);
    }
    if (!p->failed && !statement_ends(p))
        error(p, MB5_E_SYNTAX, NULL);
    recover(p);
    add(n, block_until(p, n, -key, key));
    p->sub = 0;
    return n;
}

static struct mb5_node *def_statement(struct parser *p)
{
    struct mb5_node *n = node(p, MB5_N_DEFFN, -1), *name;

    advance(p);
    if (accept_key(p, MB5_K_FN))
        n->flags |= MB5_F_FN;
    name = take_name(p, MB5_N_NAME);
    n->text = name->text;
    n->length = name->length;
    n->type = name->type;
    n->suffix = name->suffix;
    add(n, parameters(p, 0));
    expect_op(p, '=');
    add(n, value(p, 'x'));
    return n;
}

/* MB5: TYPE name, lines with "member AS type", END TYPE */
static struct mb5_node *record_statement(struct parser *p)
{
    struct mb5_node *n = node(p, MB5_N_TYPE, MB5_K_TYPE), *m, *type;

    advance(p);
    m = take_name(p, MB5_N_NAME);
    n->text = m->text;
    n->length = m->length;
    while (!p->failed) {
        if (at_end(p)) {
            if (!next_line(p))
                break;
            continue;
        }
        if (accept_op(p, ':'))
            continue;
        if (ender(p) == -MB5_K_TYPE) {
            accept_end(p, -MB5_K_TYPE);
            /* the tree may not share the node with our list */
            type = twin(p, n);
            type->next = p->types;
            p->types = type;
            return n;
        }
        m = p->at.tok.cls == MB5_T_KEYWORD ? take(p, MB5_N_VARIABLE)
                                           : take_name(p, MB5_N_VARIABLE);
        if (!is_key(p, MB5_K_AS))
            expect_key(p, MB5_K_AS);
        as_type(p, m);
        add(n, m);
        if (!p->failed && !statement_ends(p))
            error(p, MB5_E_SYNTAX, NULL);
    }
    no_end(p, n, MB5_K_TYPE);
    return n;
}

/* STRUCT, CLASS */
static struct mb5_node *type_statement(struct parser *p)
{
    struct mb5_node *n = node(p, MB5_N_TYPE, p->at.tok.keyword), *m;
    int key = n->op;

    advance(p);
    m = take_name(p, MB5_N_NAME);
    n->text = m->text;
    n->length = m->length;
    if (key == MB5_K_CLASS && accept_key(p, MB5_K_EXTENDS)) {
        m = take_name(p, MB5_N_NAME);
        n->tname = m->text;
        n->tlength = m->length;
    }
    while (!p->failed) {
        if (at_end(p)) {
            if (!next_line(p))
                break;
            continue;
        }
        if (accept_op(p, ':'))
            continue;
        if (ender(p) == -key) {
            accept_end(p, -key);
            return n;
        }
        m = typed_name(p);
        if (!m->type)
            error(p, MB5_E_SYNTAX, NULL);
        if (is_key(p, MB5_K_SIZE)) {
            attribute(p, m);
            m->flags |= MB5_F_ARRAY;
        }
        add(n, m);
        if (!p->failed && !statement_ends(p))
            error(p, MB5_E_SYNTAX, NULL);
    }
    no_end(p, n, key);
    return n;
}

/* GENERIC [type] METHOD name(CLASS, ATOM, LONGINT x, ...) */
static struct mb5_node *generic_head(struct parser *p, int kind)
{
    struct mb5_node *n = node(p, kind, MB5_K_GENERIC), *m, *list;
    int type;

    advance(p);
    type = accept_type(p);
    expect_key(p, MB5_K_METHOD);
    m = take_name(p, MB5_N_NAME);
    n->text = m->text;
    n->length = m->length;
    n->suffix = m->suffix;
    n->type = (unsigned char)(type ? type : m->type);
    list = node(p, MB5_N_PARAMS, -1);
    add(n, list);
    expect_op(p, '(');
    while (!p->failed && !is_op(p, ')')) {
        if (!is_key(p, MB5_K_CLASS) && (p->at.tok.cls != MB5_T_KEYWORD ||
                                        !type_of_keyword(p->at.tok.keyword))) {
            error(p, MB5_E_SYNTAX, NULL);
            break;
        }
        add(list, node(p, MB5_N_WORD, p->at.tok.keyword));
        advance(p);
        if (p->at.tok.cls == MB5_T_NAME)
            advance(p);
        if (!accept_op(p, ','))
            break;
    }
    expect_op(p, ')');
    return n;
}

static struct mb5_node *generic_statement(struct parser *p)
{
    struct mb5_node *n = generic_head(p, MB5_N_GENERIC), *c;

    while (!p->failed) {
        if (at_end(p)) {
            if (!next_line(p))
                break;
            continue;
        }
        if (ender(p) == -MB5_K_GENERIC) {
            accept_end(p, -MB5_K_GENERIC);
            return n;
        }
        c = node(p, MB5_N_ON, MB5_K_CLASS);
        expect_key(p, MB5_K_ON);
        do {
            if (p->at.tok.cls == MB5_T_ATOM)
                add(c, take(p, MB5_N_ATOM));
            else
                add(c, take_name(p, MB5_N_NAME));
        } while (!p->failed && accept_op(p, ','));
        add(n, c);
    }
    no_end(p, n, MB5_K_GENERIC);
    return n;
}

/* DECLARE STRUCT|CLASS Type a, *b */
static void declare_objects(struct parser *p, struct mb5_node *n)
{
    struct mb5_node *m;
    int pointer;

    n->op = (short)p->at.tok.keyword;
    advance(p);
    m = take_name(p, MB5_N_NAME);
    n->tname = m->text;
    n->tlength = m->length;
    do {
        pointer = accept_op(p, '*');
        m = take_name(p, MB5_N_VARIABLE);
        m->type = MB5_TY_OBJECT;
        m->tname = n->tname;
        m->tlength = n->tlength;
        if (pointer)
            m->flags |= MB5_F_POINTER;
        if (is_op(p, '('))
            arguments(p, m);
        if (is_key(p, MB5_K_SIZE) || is_key(p, MB5_K_ADDRESS))
            attribute(p, m);
        add(n, m);
    } while (!p->failed && accept_op(p, ','));
}

static struct mb5_node *declare_statement(struct parser *p)
{
    struct mb5_node *n = node(p, MB5_N_DECLARE, -1), *m, *w;
    int type;

    advance(p);
    if (ACE(p) && is_key(p, MB5_K_GENERIC))
        return generic_head(p, MB5_N_DECLARE);
    if (ACE(p) && (is_key(p, MB5_K_STRUCT) || is_key(p, MB5_K_CLASS))) {
        declare_objects(p, n);
        return n;
    }
    if (!is_key(p, MB5_K_FUNCTION) && !(ACE(p) && is_key(p, MB5_K_SUB))) {
        error(p, MB5_E_EXPECTED, "FUNCTION");
        return n;
    }
    n->op = (short)p->at.tok.keyword;
    do {
        advance(p);
        type = accept_type(p);
        m = take_name(p, MB5_N_VARIABLE);
        if (type)
            m->type = (unsigned char)type;
        add(m, parameters(p, 1));
        while (ACE(p) && !p->failed &&
               (is_key(p, MB5_K_EXTERNAL) || is_key(p, MB5_K_CALLBACK) ||
                is_key(p, MB5_K_INVOKABLE) || is_key(p, MB5_K_TASKPROC))) {
            add(m, node(p, MB5_N_WORD, p->at.tok.keyword));
            advance(p);
        }
        if (is_key(p, MB5_K_LIBRARY)) {
            w = node(p, MB5_N_WORD, MB5_K_LIBRARY);
            advance(p);
            if (!statement_ends(p) && !is_op(p, ','))
                add(w, value(p, 'x'));
            add(m, w);
        }
        add(n, m);
    } while (!p->failed && is_op(p, ','));
    return n;
}

/* ------------------------------------------------- input and output --- */

static struct mb5_node *channel(struct parser *p)
{
    struct mb5_node *w = node(p, MB5_N_WORD, SIGN('#'));

    advance(p);
    add(w, value(p, 'n'));
    return w;
}

static struct mb5_node *print_statement(struct parser *p, int keyword)
{
    struct mb5_node *n = node(p, MB5_N_COMMAND, keyword), *w;

    advance(p);
    if (is_op(p, '#') && keyword != MB5_K_LPRINT && keyword != MB5_K_PRINTS) {
        add(n, channel(p));
        if (!ACE(p) || !statement_ends(p))
            expect_op(p, ',');
    }
    while (!p->failed && !statement_ends(p)) {
        if (is_op(p, ';') || is_op(p, ',')) {
            add(n, node(p, MB5_N_WORD, SIGN(is_op(p, ';') ? ';' : ',')));
            advance(p);
        } else if (keyword != MB5_K_WRITE && is_key(p, MB5_K_USING)) {
            w = node(p, MB5_N_WORD, MB5_K_USING);
            advance(p);
            add(w, value(p, 's'));
            add(n, w);
            expect_op(p, ';');
            if (!ACE(p))
                add(n, value(p, 'x'));
        } else {
            add(n, value(p, 'x'));
            /* WRITE "a""b" is an error, PRINT "a""b" is not */
            if (keyword == MB5_K_WRITE && !ACE(p) && !p->failed &&
                !statement_ends(p) && !is_op(p, ';') && !is_op(p, ','))
                error(p, MB5_E_SYNTAX, NULL);
        }
    }
    return n;
}

/* INPUT, and LINE INPUT as MB5_K_LINE */
static struct mb5_node *input_statement(struct parser *p, int keyword)
{
    struct mb5_node *n = node(p, MB5_N_COMMAND, keyword), *v;

    advance(p);
    if (is_op(p, '#')) {
        add(n, channel(p));
        expect_op(p, ',');
    } else {
        if (is_op(p, ';')) {
            add(n, node(p, MB5_N_WORD, SIGN(';')));
            advance(p);
        }
        if (p->at.tok.cls == MB5_T_STRING) {
            add(n, take(p, MB5_N_STRING));
            add(n, node(p, MB5_N_WORD, SIGN(is_op(p, ',') ? ',' : ';')));
            if (!accept_op(p, ','))
                expect_op(p, ';');
        }
    }
    do {
        v = variable(p);
        v->want = keyword == MB5_K_LINE ? 's' : 'x';
        add(n, v);
    } while (!p->failed && accept_op(p, ','));
    return n;
}

static struct mb5_node *open_statement(struct parser *p)
{
    struct mb5_node *n = node(p, MB5_N_COMMAND, MB5_K_OPEN);

    advance(p);
    add(n, value(p, 's'));
    if (is_key(p, MB5_K_FOR))
        run(p, n, "<FOR><INPUT|OUTPUT|APPEND><AS>f[<LEN>=n]", 0);
    else if (is_key(p, MB5_K_AS))
        run(p, n, "<AS>f[<LEN>=n]", 0);
    else
        run(p, n, ",f,s[,n]", 0);
    return n;
}

/* The values are plain text, so they are not read as tokens. */
static struct mb5_node *data_statement(struct parser *p)
{
    struct mb5_node *n = node(p, MB5_N_DATA, -1), *v;
    const char *s = p->at.line;
    long end = p->at.lx.length, i, from, to;
    int quoted = 0, comma;

    i = from = p->at.tok.start + p->at.tok.length;
    do {
        for (; i < end; i++) {
            if (s[i] == '"')
                quoted = !quoted;
            if (!quoted && (s[i] == ',' || s[i] == ':' ||
                            (s[i] == '\'' && ACE(p))))
                break;
        }
        comma = i < end && s[i] == ',';
        for (to = i; to > from && (unsigned char)s[to - 1] <= ' '; to--)
            ;
        while (from < to && (unsigned char)s[from] <= ' ')
            from++;
        v = node(p, MB5_N_WORD, -1);
        v->text = s + from;
        v->length = to - from;
        v->column = from + 1;
        add(n, v);
        from = ++i;
    } while (comma);
    p->at.lx.pos = i - 1;
    p->at.lx.in_data = 0;
    advance(p);
    return n;
}

static struct mb5_node *on_statement(struct parser *p)
{
    struct mb5_node *n = node(p, MB5_N_ON, -1), *e;
    int key, event = 0;

    advance(p);
    key = p->at.tok.cls == MB5_T_KEYWORD ? p->at.tok.keyword : -1;
    switch (key) {
    case MB5_K_TIMER:
        event = 1;
        break;
    case MB5_K_ERROR: case MB5_K_BREAK: case MB5_K_COLLISION: case MB5_K_MENU:
    case MB5_K_MOUSE: case MB5_K_WINDOW: case MB5_K_GADGET: {
        /* ON MENU(0) GOTO uses the function of that name */
        struct parser q = peek(p);
        event = !is_op(&q, '(');
    }
    }
    if (event) {
        e = node(p, MB5_N_WORD, key);
        advance(p);
        if (key == MB5_K_TIMER && accept_op(p, '(')) {
            add(e, value(p, 'n'));
            expect_op(p, ')');
        } else if (key == MB5_K_TIMER && !ACE(p)) {
            expect_op(p, '(');
        }
        add(n, e);
        if (!ACE(p) && !is_key(p, key == MB5_K_ERROR ? MB5_K_GOTO
                                                     : MB5_K_GOSUB))
            error(p, MB5_E_EXPECTED, key == MB5_K_ERROR ? "GOTO" : "GOSUB");
    } else {
        add(n, value(p, 'n'));
    }
    if (!is_key(p, MB5_K_GOTO) && !is_key(p, MB5_K_GOSUB) &&
        !(ACE(p) && is_key(p, MB5_K_CALL))) {
        error(p, MB5_E_EXPECTED, "GOSUB");
        return n;
    }
    n->op = (short)p->at.tok.keyword;
    advance(p);
    do {
        add(n, n->op == MB5_K_CALL ? take_name(p, MB5_N_NAME) : target(p));
    } while (!p->failed && accept_op(p, ','));
    return n;
}

static struct mb5_node *option_statement(struct parser *p)
{
    struct mb5_node *n = node(p, MB5_N_COMMAND, MB5_K_OPTION);

    advance(p);
    if (is_word(p, "DIALECT", 7)) {
        run(p, n, "<DIALECT><AMIGABASIC|ACE|MB5>", 0);
    } else if (is_key(p, MB5_K_BASE) || !ACE(p)) {
        run(p, n, "<BASE>", 0);
        if (!ACE(p) && p->at.tok.cls == MB5_T_NUMBER &&
            (p->at.tok.length != 1 ||
             (p->at.line[p->at.tok.start] != '0' &&
              p->at.line[p->at.tok.start] != '1')))
            error(p, MB5_E_EXPECTED, "0 or 1");
        add(n, value(p, 'n'));
    } else {                                     /* ACE: OPTION O+,t- */
        do {
            if (p->at.tok.cls != MB5_T_NAME && p->at.tok.cls != MB5_T_NUMBER)
                error(p, MB5_E_SYNTAX, NULL);
            add(n, take(p, MB5_N_WORD));
            if (!is_op(p, '+') && !is_op(p, '-'))
                error(p, MB5_E_SYNTAX, NULL);
            add(n, node(p, MB5_N_WORD, SIGN(is_op(p, '+') ? '+' : '-')));
            advance(p);
        } while (!p->failed && accept_op(p, ','));
    }
    return n;
}

/* ACE: assembler up to END ASSEM, kept as one piece of text */
static struct mb5_node *assem_statement(struct parser *p)
{
    struct mb5_node *n = node(p, MB5_N_COMMAND, MB5_K_ASSEM);
    const char *s;
    long i, length;

    n->text = p->source + (p->at.next < p->size ? p->at.next : p->size);
    while (p->at.next < p->size) {
        n->length = p->at.next - (n->text - p->source);
        start_line(p);
        s = p->at.line;
        length = p->at.lx.length;
        for (i = 0; i < length && (s[i] == ' ' || s[i] == '\t'); i++)
            ;
        if (length - i < 9 || !same_word(s + i, "END", 3))
            continue;
        for (i += 3; i < length && (s[i] == ' ' || s[i] == '\t'); i++)
            ;
        if (length - i >= 5 && same_word(s + i, "ASSEM", 5)) {
            p->at.lx.pos = i + 5;
            advance(p);
            return n;
        }
    }
    p->at.tok.cls = MB5_T_END;
    no_end(p, n, MB5_K_ASSEM);
    return n;
}

/* Takes a statement apart that works with whole records a and b. */
static struct mb5_node *with_records(struct parser *p, struct mb5_node *n,
                                     const struct mb5_node *a, const struct mb5_node *b)
{
    const struct mb5_node *type = record_type(p, a);
    struct mb5_node *left, *right, *x, *y, *one, *all;

    if (!type && !record_type(p, b))
        return n;
    if (type != record_type(p, b)) {
        error_at(p, MB5_E_RECORDS, b->line, b->column, b->text, b->length);
        return n;
    }
    left = node(p, MB5_N_BLOCK, -1);
    right = node(p, MB5_N_BLOCK, -1);
    all = node(p, MB5_N_BLOCK, -1);
    members(p, left, a, type, 0);
    members(p, right, b, type, 0);
    for (x = left->child, y = right->child; x && y && !p->fatal; x = left->child, y = right->child) {
        left->child = x->next;
        right->child = y->next;
        x->next = y->next = NULL;
        one = node(p, n->kind, n->op);
        one->line = n->line;
        one->column = n->column;
        add(one, x);
        add(one, y);
        add(all, one);
    }
    return all;
}

/* A statement that starts with a name: assignment or call. */
static struct mb5_node *name_statement(struct parser *p)
{
    struct mb5_node *n = node(p, MB5_N_ASSIGN, -1), *v;
    struct parser q = peek(p);

    /* AmigaBASIC: "name (1)=2" is an assignment, "name (1),2" a call */
    if (ACE(p))
        v = variable(p);
    else if (is_op(&q, '(') && (q = behind_bracket(&q), is_op(&q, '=')))
        v = variable(p);
    else
        v = take(p, MB5_N_NAME);
    if (accept_op(p, '=')) {
        add(n, v);
        add(n, value(p, 'x'));
        if (p->records && !p->failed)
            n = with_records(p, n, v, v->next);
        if (p->dialect == MB5_ACE && is_op(p, ';')) {
            q = peek(p);                 /* ACE 3.0.1 takes "x=x*2;", measured */
            if (statement_ends(&q))
                advance(p);
        }
        return n;
    }
    n->kind = MB5_N_CALL;
    n->flags = MB5_F_IMPLICIT;
    add(n, v);
    if (p->dialect != MB5_ACE && v->kind == MB5_N_NAME && !statement_ends(p)) {
        v->kind = MB5_N_INDEX;
        v->flags |= MB5_F_ARRAY;
        do {
            add_argument(p, v, value(p, 'x'));
        } while (!p->failed && accept_op(p, ','));
    }
    return n;
}

/* ACE: *%x := 1, ++x, --x, and the lines of the preprocessor */
static struct mb5_node *sign_statement(struct parser *p)
{
    struct mb5_node *n = node(p, MB5_N_ASSIGN, -1), *v;
    int c = is_op(p, '+') ? '+' : '-';

    if ((v = indirect(p)) != NULL) {
        accept_op(p, ':');
        expect_op(p, '=');
        add(n, v);
        add(n, value(p, 'n'));
        return n;
    }
    if (accept_op(p, c) && accept_op(p, c)) {
        n->op = (short)SIGN(c);
        add(n, variable(p));
        return n;
    }
    error(p, MB5_E_SYNTAX, NULL);
    return n;
}

static struct mb5_node *directive(struct parser *p)
{
    struct mb5_node *n = node(p, MB5_N_DIRECTIVE, -1);

    n->text = p->at.line + p->at.tok.start;
    n->length = p->at.lx.length - p->at.tok.start;
    while (n->length && (unsigned char)n->text[n->length - 1] <= ' ')
        n->length--;
    p->at.lx.pos = p->at.lx.length;
    advance(p);
    return n;
}

static struct mb5_node *simple(struct parser *p, int keyword, const char *form)
{
    struct mb5_node *n = node(p, MB5_N_COMMAND, keyword);

    advance(p);
    form = choose(p, form);
    if ((*form == 'N' || *form == 'X') && statement_ends(p))
        error(p, MB5_E_EXPRESSION, NULL);    /* not all may be left out */
    run(p, n, form, 0);
    if (keyword == MB5_K_ERASE && p->records) {
        struct mb5_node *v = n->child, *next;

        for (n->child = NULL; v; v = next) {
            next = v->next;
            v->next = NULL;
            v->flags |= MB5_F_ARRAY;
            add_argument(p, n, v);
        }
    }
    if (keyword == MB5_K_SWAP && p->records && !p->failed)
        return with_records(p, n, n->child, n->child->next);
    return n;
}

static struct mb5_node *statement(struct parser *p)
{
    const struct syntax *s;
    struct mb5_node *n;
    struct parser q;
    int key, old;

    if (p->at.tok.cls == MB5_T_NAME)
        return name_statement(p);
    if (is_op(p, '?'))
        return print_statement(p, MB5_K_PRINT);
    if (p->at.tok.cls != MB5_T_KEYWORD) {
        if (ACE(p))
            return sign_statement(p);
        error(p, MB5_E_SYNTAX, NULL);
        return NULL;
    }
    key = p->at.tok.keyword;
    switch (key) {
    case MB5_K_LET:
        advance(p);
        if (p->at.tok.cls != MB5_T_NAME)
            break;
        n = name_statement(p);
        if (n->kind != MB5_N_ASSIGN)
            error(p, MB5_E_EXPECTED, "=");
        return n;
    case MB5_K_IF:
        return if_statement(p);
    case MB5_K_FOR:
        return for_statement(p);
    case MB5_K_WHILE: case MB5_K_REPEAT:
        return loop_statement(p);
    case MB5_K_DO:
        return do_statement(p);
    case MB5_K_SELECT:
        return select_statement(p);
    case MB5_K_CASE: case MB5_K_TYPECASE:
        return case_statement(p);
    case MB5_K_BLOCK:
        n = node(p, MB5_N_BLOCK, MB5_K_BLOCK);
        advance(p);
        old = p->single;
        p->single = 0;
        add(n, block_until(p, n, -MB5_K_BLOCK, MB5_K_BLOCK));
        p->single = old;
        return n;
    case MB5_K_FUNCTION:
        if (p->dialect != MB5_MB5)
            break;
        /* fall through */
    case MB5_K_SUB: case MB5_K_METHOD:
        return sub_statement(p);
    case MB5_K_DEF:
        return def_statement(p);
    case MB5_K_DEFINT: case MB5_K_DEFLNG: case MB5_K_DEFSNG: case MB5_K_DEFDBL:
    case MB5_K_DEFSTR:
        return deftype_statement(p);
    case MB5_K_DIM: case MB5_K_SHARED: case MB5_K_STATIC: case MB5_K_COMMON:
    case MB5_K_GLOBAL: case MB5_K_EXTERNAL: case MB5_K_LONGINT:
    case MB5_K_SHORTINT: case MB5_K_SINGLE: case MB5_K_STRING:
    case MB5_K_ADDRESS: case MB5_K_ATOM: case MB5_K_BYTE: case MB5_K_REDIM:
        return variables(p);
    case MB5_K_CONST:
        return const_statement(p);
    case MB5_K_TYPE:
        return record_statement(p);
    case MB5_K_STRUCT: case MB5_K_CLASS:
        return type_statement(p);
    case MB5_K_GENERIC:
        return generic_statement(p);
    case MB5_K_DECLARE:
        return declare_statement(p);
    case MB5_K_PRINT: case MB5_K_LPRINT: case MB5_K_PRINTS: case MB5_K_WRITE:
        return print_statement(p, key);
    case MB5_K_INPUT:
        return input_statement(p, MB5_K_INPUT);
    case MB5_K_LINE:
        q = peek(p);
        if (!is_key(&q, MB5_K_INPUT))
            break;
        advance(p);
        return input_statement(p, MB5_K_LINE);
    case MB5_K_OPEN:
        return open_statement(p);
    case MB5_K_DATA:
        return data_statement(p);
    case MB5_K_ON:
        return on_statement(p);
    case MB5_K_OPTION:
        return option_statement(p);
    case MB5_K_ASSEM:
        return assem_statement(p);
    case MB5_K_CALL:
        n = node(p, MB5_N_CALL, -1);
        advance(p);
        add(n, variable(p));
        return n;
    case MB5_K_INVOKE:
        n = node(p, MB5_N_CALL, MB5_K_INVOKE);
        add(n, function(p));
        return n;
    case MB5_K_GOTO: case MB5_K_GOSUB:
        return simple(p, key, "l");
    case MB5_K_END:
        return simple(p, key, "");
    }
    s = find(commands, COUNT(commands), key, p->dialect);
    if (!s) {
        error(p, MB5_E_SYNTAX, NULL);
        return NULL;
    }
    return simple(p, key, s->form);
}

/* A label or a line number at the start of a line. */
static void line_start(struct parser *p, struct mb5_node *b)
{
    struct parser q;

    if (ACE(p) && is_op(p, '#'))
        add(b, directive(p));
    if (p->at.tok.cls == MB5_T_NUMBER)
        add(b, take(p, MB5_N_LABEL));
    if (p->at.tok.cls == MB5_T_NAME) {
        q = peek(p);
        if (is_op(&q, ':')) {
            add(b, take(p, MB5_N_LABEL));
            advance(p);
        }
    }
}

/* Statements up to something that ends a block. In an IF on one line the end
 * of the line ends it too. */
static struct mb5_node *block(struct parser *p)
{
    struct mb5_node *b = node(p, MB5_N_BLOCK, -1), *n, **tail = &b->child;
    int depth = p->depth, typecase = p->in_typecase;

    if (depth >= MAX_DEPTH) {
        error(p, MB5_E_NESTING, NULL);
        return b;
    }
    while (!p->fatal) {
        if (p->next_pending)
            break;
        if (at_end(p)) {
            if (p->single || !next_line(p))
                break;
            line_start(p, b);
            while (*tail)
                tail = &(*tail)->next;
            continue;
        }
        if (accept_op(p, ':'))
            continue;
        if (ender(p))
            break;
        p->depth = depth + 1;
        p->in_typecase = 0;
        n = statement(p);
        p->depth = depth;
        p->in_typecase = typecase;
        if (!p->failed && !statement_ends(p) && !p->next_pending)
            error(p, MB5_E_SYNTAX, NULL);
        if (p->failed && !p->fatal)
            n = wrong(p);
        if (n && n != &dummy) {
            *tail = n;
            tail = &n->next;
        }
    }
    b->length = p->at.number;
    return b;
}

static void no_report(void *ctx, const struct mb5_error *e)
{
    (void)ctx;
    (void)e;
}

void mb5_parse(struct mb5_tree *tree, const char *source, long length,
               enum mb5_dialect dialect, mb5_report report, void *ctx)
{
    struct parser p;
    int e;

    memset(tree, 0, sizeof *tree);
    tree->dialect = dialect;
    memset(&p, 0, sizeof p);
    p.source = source;
    p.size = length;
    p.dialect = dialect;
    p.tree = tree;
    p.report = report ? report : no_report;
    p.ctx = ctx;
    p.at.line = source;
    p.at.tok.cls = MB5_T_END;

    tree->root = node(&p, MB5_N_BLOCK, -1);
    while (!p.fatal) {
        add(tree->root, block(&p));
        if (p.at.eof || p.fatal)
            break;
        /* the end of a block that never started */
        e = ender(&p);
        p.next_pending = 0;
        error(&p, MB5_E_NO_START, mb5_keyword(e < 0 ? -e : e));
        recover(&p);
    }
    if (p.fatal)
        mb5_tree_free(tree);
}

int mb5_error_hard(enum mb5_error_code code)
{
    switch (code) {
    case MB5_E_SYNTAX: case MB5_E_EXPRESSION: case MB5_E_EXPECTED:
    case MB5_E_TYPE: case MB5_E_LABEL_UNKNOWN: case MB5_E_NAME_UNKNOWN:
    case MB5_E_ARGUMENTS: case MB5_E_COMBINATION:
        return 0;
    default:
        return 1;
    }
}

const char *mb5_error_text(enum mb5_error_code code)
{
    static const char *const text[] = {
        "no error", "out of memory", "syntax error at", "expression expected at",
        "expected:", "block without end:", "end without block:",
        "nested too deep", "type mismatch:", "label not found:",
        "label defined twice:", "unknown name:", "name defined twice:",
        "wrong number of arguments:", "cannot be called from BASIC:",
        "unknown type:", "not a class:", "arguments do not go together:",
        "name expected at", "variable expected at", "array expected at",
        "label expected at", "letter expected at", "records of different types:",
        "machine code:"
    };

    return (int)code >= 0 && code < MB5_E_COUNT ? text[code] : "unknown error";
}

const char *mb5_error_detail(const struct mb5_error *e, long *length)
{
    static const char line_end[] = "the end of the line";

    *length = e->length;
    if (!e->detail || e->length)
        return e->detail;
    *length = sizeof line_end - 1;
    return line_end;
}
