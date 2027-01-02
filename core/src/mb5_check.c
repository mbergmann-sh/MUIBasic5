/*
 * MUIBasic5 - checks of a finished syntax tree: labels, names, types.
 *
 * Only what is certain is reported. A program with #include lines uses names
 * that are not in the tree, so unknown names are no error there.
 */
#include <string.h>
#include "mb5_parse.h"
#include "mb5_num.h"

enum entry_kind { E_LABEL, E_SUB, E_FN, E_TYPE, E_VARIABLE, E_CONST, E_KINDS };

/* Classes of values */
enum { V_UNKNOWN, V_NUMBER, V_STRING };

struct entry {
    struct entry          *next;
    const struct mb5_node *node;
    const struct mb5_node *scope;    /* the SUB, NULL for the main program */
    unsigned char          kind;
};

#define BUCKETS 256

struct checker {
    struct mb5_tree       *tree;
    mb5_report             report;
    void                  *ctx;
    long                   errors;
    long                   hard;
    const struct mb5_node *scope;
    struct entry          *table[BUCKETS];
    unsigned char          letters[26];   /* class by DEFSTR and others */
    int                    deftypes;      /* there is a DEFINT or the like */
    int                    open;          /* names may come from elsewhere */
    int                    old_gadgets, new_gadgets;
    int                    no_memory;
};

static int upper(int c) { return c >= 'a' && c <= 'z' ? c - 32 : c; }

static int same(const char *a, long la, const char *b, long lb)
{
    long i;

    if (la != lb)
        return 0;
    for (i = 0; i < la; i++)
        if (upper((unsigned char)a[i]) != upper((unsigned char)b[i]))
            return 0;
    return 1;
}

static void error(struct checker *c, enum mb5_error_code code,
                  const struct mb5_node *n, const char *detail, long length)
{
    struct mb5_error e;

    c->errors++;
    c->hard += mb5_error_hard(code);
    if (!c->report)
        return;
    e.code = code;
    e.line = n->line;
    e.column = n->column;
    e.detail = detail;
    e.length = length;
    c->report(c->ctx, &e);
}

static void error_name(struct checker *c, enum mb5_error_code code,
                       const struct mb5_node *n)
{
    error(c, code, n, n->text, n->length);
}

/* ------------------------------------------------------------- names --- */

static unsigned hash(const char *s, long length)
{
    unsigned h = 0;

    while (length-- > 0)
        h = h * 31 + (unsigned)upper((unsigned char)*s++);
    return h % BUCKETS;
}

static void enter(struct checker *c, int kind, const struct mb5_node *n)
{
    struct entry *e = mb5_tree_alloc(c->tree, sizeof *e), **q;

    if (!e) {
        c->no_memory = 1;
        return;
    }
    e->kind = (unsigned char)kind;
    e->node = n;
    e->scope = c->scope;
    /* at the end, so that the first one is found first */
    for (q = &c->table[hash(n->text, n->length)]; *q; q = &(*q)->next)
        ;
    *q = e;
}

/* a$ and a% are two names; the type character does not matter for others. */
static const struct entry *find(const struct checker *c, int kind,
                                const char *name, long length, int suffix,
                                const struct mb5_node *scope)
{
    const struct entry *e = c->table[hash(name, length)];

    for (; e; e = e->next)
        if (e->kind == kind && e->scope == scope &&
            same(e->node->text, e->node->length, name, length) &&
            ((kind != E_VARIABLE && kind != E_SUB && kind != E_FN) || e->node->suffix == suffix))
            return e;
    return NULL;
}

static const struct entry *find_global(const struct checker *c, int kind,
                                       const struct mb5_node *n)
{
    return find(c, kind, n->text, n->length, n->suffix, NULL);
}

static const struct mb5_node *child(const struct mb5_node *n, int i)
{
    for (n = n->child; n && i; i--)
        n = n->next;
    return n;
}

static int has_word(const struct mb5_node *n, int keyword)
{
    for (n = n->child; n; n = n->next)
        if (n->kind == MB5_N_WORD && n->op == keyword)
            return 1;
    return 0;
}

static void letters(struct checker *c, const struct mb5_node *n, int class)
{
    int first = 0, l;

    for (n = n->child; n; n = n->next) {
        l = upper((unsigned char)n->text[0]) - 'A';
        if (l < 0 || l > 25)
            continue;
        if (!(n->flags & MB5_F_ARRAY))
            first = l;
        for (; first <= l; first++)
            c->letters[first] = (unsigned char)class;
        first = l;
    }
}

/* First pass: everything that may be used before it is defined. */
static void collect(struct checker *c, const struct mb5_node *n)
{
    const struct mb5_node *v, *old;
    const struct entry *e;

    for (; n; n = n->next) {
        switch (n->kind) {
        case MB5_N_DIRECTIVE:
            c->open = 1;
            break;
        case MB5_N_LABEL:
            if (find(c, E_LABEL, n->text, n->length, 0, c->scope))
                error_name(c, MB5_E_LABEL_TWICE, n);
            else
                enter(c, E_LABEL, n);
            break;
        case MB5_N_COMMAND:
            if (n->op == MB5_K_LIBRARY || n->op == MB5_K_CHAIN ||
                n->op == MB5_K_MERGE)
                c->open = 1;
            else if (n->op == MB5_K_DEFSTR) {
                c->deftypes = 1;
                letters(c, n, V_STRING);
            }
            else if (n->op == MB5_K_DEFINT || n->op == MB5_K_DEFLNG ||
                     n->op == MB5_K_DEFSNG || n->op == MB5_K_DEFDBL) {
                c->deftypes = 1;
                letters(c, n, V_NUMBER);
            }
            break;
        case MB5_N_TYPE:
            if (find_global(c, E_TYPE, n))
                error_name(c, MB5_E_NAME_TWICE, n);
            enter(c, E_TYPE, n);
            continue;
        case MB5_N_DEFFN:
            enter(c, n->flags & MB5_F_FN ? E_FN : E_SUB, n);
            continue;
        case MB5_N_GENERIC:
            enter(c, E_SUB, n);
            continue;
        case MB5_N_DECLARE:
            if (n->op == MB5_K_GENERIC)
                enter(c, E_SUB, n);
            else
                for (v = n->child; v; v = v->next) {
                    c->open |= has_word(v, MB5_K_LIBRARY);
                    enter(c, n->op == MB5_K_SUB || n->op == MB5_K_FUNCTION
                             ? E_SUB : E_VARIABLE, v);
                }
            continue;
        case MB5_N_DIM:
            for (v = n->child; v; v = v->next) {
                if (n->op == MB5_K_CONST) {
                    if (find(c, E_CONST, v->text, v->length, 0, c->scope))
                        error_name(c, MB5_E_NAME_TWICE, v);
                    enter(c, E_CONST, v);
                } else if (n->op != MB5_K_SHARED) {
                    enter(c, E_VARIABLE, v);
                }
            }
            break;
        case MB5_N_ASSIGN:
            v = n->child;
            if (v && v->kind == MB5_N_NAME &&
                !find(c, E_VARIABLE, v->text, v->length, v->suffix, c->scope))
                enter(c, E_VARIABLE, v);
            continue;
        case MB5_N_SUB:
            e = find_global(c, E_SUB, n);
            old = e ? e->node : NULL;
            if (n->op != MB5_K_METHOD && old && old->kind == MB5_N_SUB &&
                old->op != MB5_K_METHOD)
                error_name(c, MB5_E_NAME_TWICE, n);
            enter(c, E_SUB, n);
            c->scope = n;
            if (n->child) {
                for (v = n->child->child; v; v = v->next)
                    enter(c, E_VARIABLE, v);
                collect(c, n->child->next);
            }
            c->scope = NULL;
            continue;
        }
        collect(c, n->child);
    }
}

/* ------------------------------------------------------------- types --- */

static int class_of_type(int type)
{
    return type == MB5_TY_STRING ? V_STRING
         : type == MB5_TY_ATOM || type == MB5_TY_OBJECT || !type ? V_UNKNOWN
         : V_NUMBER;
}

static int class_of(const struct checker *c, const struct mb5_node *n);

/* CONST may name other constants, also in a circle. */
static int class_of_constant(const struct mb5_node *n)
{
    while (n && n->kind == MB5_N_BINARY && n->op == MB5_OP_SIGN + '+')
        n = n->child;
    return !n || n->kind == MB5_N_NAME ? V_UNKNOWN
         : n->kind == MB5_N_STRING ? V_STRING : V_NUMBER;
}

static int class_of_name(const struct checker *c, const struct mb5_node *n)
{
    const struct mb5_node *scope = c->scope;
    const struct entry *e;
    int l;

    if (n->suffix) {
        /* ACE: SUB SHORTINT name$ returns a number */
        if (!(n->flags & MB5_F_FN) && (e = find_global(c, E_SUB, n)) != NULL)
            return class_of_type(e->node->type);
        if (c->open && n->kind == MB5_N_INDEX &&
            c->tree->dialect != MB5_AMIGABASIC)
            return V_UNKNOWN;
        return class_of_type(n->suffix);
    }
    while (!(n->flags & MB5_F_FN)) {
        for (e = c->table[hash(n->text, n->length)]; e; e = e->next) {
            if (e->kind == E_SUB && e->scope == scope && e->node->kind == MB5_N_SUB &&
                e->node->op == MB5_K_FUNCTION && e->node->type &&
                same(e->node->text, e->node->length, n->text, n->length))
                return class_of_type(e->node->type);     /* FUNCTION a$, a */
            if (e->scope != scope || e->node->suffix ||
                !same(e->node->text, e->node->length, n->text, n->length))
                continue;
            if (e->kind == E_CONST)
                return class_of_constant(e->node->child);
            if ((e->kind == E_VARIABLE || e->kind == E_SUB) && e->node->type) {
                l = class_of_type(e->node->type);
                /* in MB5 a SUB may have its own variable with this name */
                return e->kind == E_VARIABLE && !scope && c->scope &&
                       c->tree->dialect == MB5_MB5 ? V_UNKNOWN : l;
            }
        }
        if (!scope)
            break;
        scope = NULL;
    }
    if (c->open && c->tree->dialect != MB5_AMIGABASIC)
        return V_UNKNOWN;
    l = upper((unsigned char)n->text[0]) - 'A';
    return l >= 0 && l < 26 ? c->letters[l] : V_NUMBER;
}

static int class_of(const struct checker *c, const struct mb5_node *n)
{
    switch (n->kind) {
    case MB5_N_NUMBER: case MB5_N_ADDRESS: case MB5_N_UNARY:
    case MB5_N_INDIRECT:
        return V_NUMBER;
    case MB5_N_STRING:
        return V_STRING;
    case MB5_N_BINARY:
        if (n->op == MB5_OP_SIGN + '+')
            return class_of(c, n->child);
        return n->op >= MB5_OP_SIGN && n->op < MB5_OP_LE &&
               !strchr("<>=", n->op - MB5_OP_SIGN) &&
               class_of(c, n->child) == V_STRING ? V_UNKNOWN : V_NUMBER;
    case MB5_N_NAME: case MB5_N_INDEX:
        return class_of_name(c, n);
    case MB5_N_FUNCTION:
        if (n->op == MB5_K_INVOKE)
            return V_UNKNOWN;
        return mb5_function_type(n->op) == '$' ? V_STRING : V_NUMBER;
    }
    return V_UNKNOWN;
}

static void want(struct checker *c, const struct mb5_node *n, int class)
{
    int is = class_of(c, n);

    if (is && class && is != class)
        error(c, MB5_E_TYPE, n, class == V_STRING ? "text expected"
                                                  : "number expected",
              class == V_STRING ? 13 : 15);
}

/* ------------------------------------------------------------- calls --- */

/* The exact type of a value where it is certain without further knowledge,
 * otherwise 0. */
static int exact_type(const struct checker *c, const struct mb5_node *n)
{
    struct mb5_constant k;

    switch (n->kind) {
    case MB5_N_NUMBER:
        return mb5_num_constant(n->text, n->length, &k) > 0 ? k.type : 0;
    case MB5_N_STRING:
        return '$';
    case MB5_N_NAME: case MB5_N_VARIABLE:
        if (n->flags & (MB5_F_ARRAY | MB5_F_FN))
            return 0;
        return n->suffix ? n->suffix : c->deftypes ? 0 : '!';
    }
    return 0;
}

/* AmigaBASIC does not convert the arguments of a SUB: s1 1 for SUB s1(x) is
 * a type mismatch, s1 1! is not (measured). */
static void check_types(struct checker *c, const struct mb5_node *have,
                        const struct mb5_node *need)
{
    int a, b;

    for (; have && need; have = have->next, need = need->next) {
        a = exact_type(c, have);
        b = exact_type(c, need);
        if (a && b && a != b) {
            const char *s = b == '%' ? "INTEGER expected"
                          : b == '&' ? "LONG expected"
                          : b == '!' ? "SINGLE expected"
                          : b == '#' ? "DOUBLE expected" : "text expected";
            error(c, MB5_E_TYPE, have, s, (long)strlen(s));
        }
    }
}

/* DEF FN of this name; outside AmigaBASIC also DEF FNa for FN a. */
static const struct entry *find_fn(const struct checker *c, const struct mb5_node *n)
{
    const struct entry *e = find_global(c, E_FN, n);
    char name[66];

    if (e || c->tree->dialect == MB5_AMIGABASIC || n->length > 64)
        return e;
    memcpy(name, "FN", 2);
    memcpy(name + 2, n->text, (size_t)n->length);
    return find(c, E_SUB, name, n->length + 2, 0, NULL);
}

static void check_call(struct checker *c, const struct mb5_node *n, int call)
{
    const struct entry *e = find_global(c, E_SUB, n);
    const struct mb5_node *s, *v;
    int fn = n->flags & MB5_F_FN;
    long have = 0, need = 0;

    if (fn) {
        if (!(e = find_fn(c, n))) {
            error_name(c, MB5_E_NAME_UNKNOWN, n);
            return;
        }
    }
    if (!e) {
        /* CALL address(...): the name is a variable */
        if (call && !c->open &&
            !find(c, E_VARIABLE, n->text, n->length, n->suffix, c->scope) &&
            !find(c, E_VARIABLE, n->text, n->length, n->suffix, NULL))
            error_name(c, MB5_E_NAME_UNKNOWN, n);
        return;
    }
    s = e->node;
    if (!fn && (s->kind != MB5_N_SUB || (s->op != MB5_K_SUB && s->op != MB5_K_FUNCTION)))
        return;
    if (!fn && !call && n->kind != MB5_N_INDEX)
        return;
    if (has_word(s, MB5_K_CALLBACK) || has_word(s, MB5_K_TASKPROC)) {
        error_name(c, MB5_E_NOT_CALLABLE, n);
        return;
    }
    for (v = n->child; v; v = v->next)
        have++;
    for (v = s->child->child; v; v = v->next)
        need++;
    if (have != need)
        error_name(c, MB5_E_ARGUMENTS, n);
    else if (!fn && c->tree->dialect == MB5_AMIGABASIC)
        check_types(c, n->child, s->child->child);
}

/* A label anywhere in the program. */
static int is_label(const struct checker *c, const struct mb5_node *n)
{
    const struct entry *e = c->table[hash(n->text, n->length)];

    for (; e; e = e->next)
        if (e->kind == E_LABEL &&
            same(e->node->text, e->node->length, n->text, n->length))
            return 1;
    return 0;
}

static void check_target(struct checker *c, const struct mb5_node *n)
{
    if (n->length == 1 && n->text[0] == '0')       /* ON ERROR GOTO 0 */
        return;
    if (!is_label(c, n) &&
        (!c->open || c->tree->dialect == MB5_AMIGABASIC))
        error_name(c, MB5_E_LABEL_UNKNOWN, n);
}

/* ---------------------------------------------------------- the rest --- */

static int is_gadget_tag(const struct mb5_node *n)
{
    /* the names ACE knows; those of libraries/gadtools.h of AmigaOS */
    static const char *const tags[] = {
        "GTBB_RECESSED", "GTCB_CHECKED", "GTCY_ACTIVE", "GTCY_LABELS",
        "GTIN_MAXCHARS", "GTIN_NUMBER", "GTLV_LABELS", "GTLV_READONLY",
        "GTLV_SCROLLWIDTH", "GTLV_SELECTED", "GTLV_SHOWSELECTED", "GTLV_TOP",
        "GTMX_ACTIVE", "GTMX_LABELS", "GTMX_SPACING", "GTNM_BORDER",
        "GTNM_NUMBER", "GTPA_COLOR", "GTPA_COLOROFFSET", "GTPA_DEPTH",
        "GTPA_INDICATORHEIGHT", "GTPA_INDICATORWIDTH", "GTPA_NUMCOLORS",
        "GTSC_ARROWS", "GTSC_OVERLAP", "GTSC_TOP", "GTSC_TOTAL",
        "GTSC_VISIBLE", "GTSL_DISPFUNC", "GTSL_LEVEL", "GTSL_LEVELFORMAT",
        "GTSL_LEVELPLACE", "GTSL_MAX", "GTSL_MAXLEVELLEN", "GTSL_MIN",
        "GTST_MAXCHARS", "GTST_STRING", "GTTX_BORDER", "GTTX_COPYTEXT",
        "GTTX_TEXT"
    };
    unsigned i;

    for (i = 0; i < sizeof tags / sizeof *tags; i++)
        if (same(n->text, n->length, tags[i], (long)strlen(tags[i])))
            return 1;
    return 0;
}

/* GADGET id,state,value,rectangle,type,tag=value,... */
static void check_gadget(struct checker *c, const struct mb5_node *n)
{
    const struct mb5_node *first = n->child, *type, *tag;
    int is_new;

    if (!first || first->kind == MB5_N_WORD || !(type = child(n, 4)))
        return;
    is_new = type->kind != MB5_N_WORD;
    *(is_new ? &c->new_gadgets : &c->old_gadgets) = 1;
    if (c->old_gadgets && c->new_gadgets)
        error(c, MB5_E_COMBINATION, n, "GADGET", 6);
    if (is_new)
        for (tag = type->next; tag; tag = tag->next)
            if (tag->kind == MB5_N_BINARY && tag->op == MB5_OP_SIGN + '=' &&
                tag->child->kind == MB5_N_NAME && !is_gadget_tag(tag->child))
                error_name(c, MB5_E_NAME_UNKNOWN, tag->child);
}

/* CIRCLE with the F of ACE: no arc */
static void check_circle(struct checker *c, const struct mb5_node *n)
{
    const struct mb5_node *v;
    int i = 0, arc = 0, fill = 0;

    for (v = n->child; v; v = v->next, i++) {
        fill |= v->kind == MB5_N_WORD;
        arc |= (i == 3 || i == 4) && v->kind != MB5_N_EMPTY &&
               v->kind != MB5_N_WORD;
    }
    if (arc && fill)
        error(c, MB5_E_COMBINATION, n, "CIRCLE", 6);
}

static int is_class(const struct checker *c, const char *name, long length)
{
    const struct entry *e = find(c, E_TYPE, name, length, 0, NULL);

    return e && e->node->op == MB5_K_CLASS;
}

static void check_variable_type(struct checker *c, const struct mb5_node *n)
{
    if (n->tname && n->type == MB5_TY_OBJECT && !c->open &&
        !find(c, E_TYPE, n->tname, n->tlength, 0, NULL))
        error(c, MB5_E_TYPE_UNKNOWN, n, n->tname, n->tlength);
}

static void check_method(struct checker *c, const struct mb5_node *n)
{
    const struct mb5_node *v;

    for (v = n->child->child; v; v = v->next)
        if (v->tname && (c->open || v->type == MB5_TY_ATOM ||
                         is_class(c, v->tname, v->tlength)))
            return;
    error_name(c, MB5_E_NOT_A_CLASS, n);
}

static void check_generic(struct checker *c, const struct mb5_node *n)
{
    const struct mb5_node *v, *on;
    int classes = 0, have;

    for (v = n->child->child; v; v = v->next)
        classes += v->op == MB5_K_CLASS || v->op == MB5_K_ATOM;
    for (on = n->child->next; on; on = on->next) {
        have = 0;
        for (v = on->child; v; v = v->next)
            have++;
        if (have != classes)
            error_name(c, MB5_E_ARGUMENTS, n);
    }
}

static void check_typecase(struct checker *c, const struct mb5_node *n)
{
    const struct mb5_node *v = n->child;
    const struct entry *e;

    if (c->open)
        return;
    e = find(c, E_VARIABLE, v->text, v->length, v->suffix, c->scope);
    if (!e)
        e = find(c, E_VARIABLE, v->text, v->length, v->suffix, NULL);
    if (!e || !e->node->tname || !is_class(c, e->node->tname, e->node->tlength))
        error_name(c, MB5_E_NOT_A_CLASS, v);
}

static void check_binary(struct checker *c, const struct mb5_node *n)
{
    int left = class_of(c, n->child);

    /* text can only be added and compared */
    if (left == V_STRING && n->op != MB5_OP_SIGN + '+' &&
        n->op != MB5_OP_SIGN + '=' && n->op != MB5_OP_SIGN + '<' &&
        n->op != MB5_OP_SIGN + '>' && n->op < MB5_OP_LE)
        want(c, n->child, V_NUMBER);
    else if (left)
        want(c, n->child->next, left);
    else if (n->op >= 0 && n->op < MB5_OP_SIGN)
        want(c, n->child->next, V_NUMBER);
}

static void walk(struct checker *c, struct mb5_node *n)
{
    struct mb5_node *v;

    for (; n; n = n->next) {
        if (n->want == 'n')
            want(c, n, V_NUMBER);
        else if (n->want == 's')
            want(c, n, V_STRING);
        switch (n->kind) {
        case MB5_N_UNARY:
            want(c, n->child, V_NUMBER);
            break;
        case MB5_N_BINARY:
            check_binary(c, n);
            break;
        case MB5_N_INDEX:
            check_call(c, n, 0);
            break;
        case MB5_N_ASSIGN:
            if (n->child->next)
                want(c, n->child->next, class_of(c, n->child));
            break;
        case MB5_N_CALL:
            /* for AmigaBASIC a name behind THEN is always a label */
            if ((n->flags & MB5_F_JUMP) &&
                (c->tree->dialect == MB5_AMIGABASIC ||
                 (is_label(c, n->child) &&
                  !find_global(c, E_SUB, n->child)))) {
                n->kind = MB5_N_COMMAND;
                n->op = MB5_K_GOTO;
                n->flags = 0;
                n->child->kind = MB5_N_TARGET;
                check_target(c, n->child);
                continue;
            }
            if (n->child->kind == MB5_N_NAME || n->child->kind == MB5_N_INDEX) {
                check_call(c, n->child, 1);
                walk(c, n->child->child);
                continue;
            }
            break;
        case MB5_N_TARGET:
            check_target(c, n);
            break;
        case MB5_N_DIM:
            /* the original refuses this before it starts the program */
            if (!c->scope && c->tree->dialect == MB5_AMIGABASIC &&
                (n->op == MB5_K_SHARED || n->op == MB5_K_STATIC))
                error(c, MB5_E_SYNTAX, n, mb5_keyword(n->op), 6);
            break;
        case MB5_N_VARIABLE:
            check_variable_type(c, n);
            break;
        case MB5_N_COMMAND:
            if (n->op == MB5_K_GADGET) {
                check_gadget(c, n);
                for (v = n->child; v; v = v->next)     /* tag=value */
                    walk(c, v->kind == MB5_N_BINARY ? v->child->next : v->child);
                continue;
            }
            if (n->op == MB5_K_CIRCLE)
                check_circle(c, n);
            else if (n->op == MB5_K_LIST || n->op == MB5_K_LLIST ||
                     n->op == MB5_K_DELETE)
                continue;
            break;
        case MB5_N_CASE:
            if (n->op == MB5_K_TYPECASE)
                check_typecase(c, n);
            break;
        case MB5_N_TYPE:
            if (n->tname && !c->open && !is_class(c, n->tname, n->tlength))
                error(c, MB5_E_NOT_A_CLASS, n, n->tname, n->tlength);
            break;
        case MB5_N_GENERIC:
            check_generic(c, n);
            break;
        case MB5_N_SUB:
            if (n->op == MB5_K_METHOD)
                check_method(c, n);
            else if (has_word(n, MB5_K_TASKPROC) && n->child->child)
                error_name(c, MB5_E_ARGUMENTS, n);
            else if (has_word(n, MB5_K_CALLBACK)) {      /* three numbers, as LONG */
                int count = 0;

                for (v = n->child->child; v; v = v->next)
                    count++;
                if (count != 3)
                    error_name(c, MB5_E_ARGUMENTS, n);
            }
            c->scope = n;
            walk(c, n->child);
            c->scope = NULL;
            continue;
        }
        walk(c, n->child);
    }
}

long mb5_check(struct mb5_tree *tree, mb5_report report, void *ctx)
{
    struct checker c;

    memset(&c, 0, sizeof c);
    memset(c.letters, V_NUMBER, sizeof c.letters);
    c.tree = tree;
    c.report = report;
    c.ctx = ctx;
    collect(&c, tree->root);
    if (c.no_memory)
        error(&c, MB5_E_MEMORY, tree->root, NULL, 0);
    else
        walk(&c, tree->root);
    tree->errors += c.errors;
    tree->hard += c.hard;
    return c.errors;
}
