/*
 * MUIBasic5 - syntax tree to intermediate code. See mb5_code.h.
 */
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include "mb5_asm.h"
#include "mb5_code.h"
#include "mb5_pre.h"
#include "mb5_num.h"

enum { T_CODE, T_VAR, T_SUB, T_DATA, T_TEXT, T_NUMBER };

struct label {
    const struct mb5_node *node;
    int  scope;
    long pc;
    int  data;
};

struct fixup {                     /* a jump to a label not seen yet */
    const struct mb5_node *node;
    int  scope;
    long at;
    int  data;                     /* wants the DATA position */
};

struct alias {                     /* SHARED in a SUB */
    int scope, var;
};

struct typed {                     /* SHORTINT a: the name alone has this type */
    const struct mb5_node *node;
    const struct mb5_node *object; /* names its STRUCT, or NULL */
    const struct mb5_node *narrow; /* in a CASE of TYPECASE: the class it is */
    int  scope, type, shared;
    const struct mb5_node *size;   /* STRING * size, or NULL */
};

/* A string variable of ACE that is more than a text: SIZE cuts it, and with ADDRESS, or
 * because the program wants its address, it is bytes in memory up to a zero. */
struct spot {
    const struct mb5_node *node;
    int  scope, array;
    enum { CUT, OWN, VIEW, MACHINE } kind;
    long size;                     /* with the zero */
    int  var;                      /* has the address, or -1; MACHINE: the variable itself */
    /* MACHINE: a variable that machine code knows by its name lives there */
    int  type;
    long at;
    int  pointer;                  /* there is only the address of the text */
};

/* EXTERNAL FUNCTION, DECLARE SUB ... EXTERNAL */
struct native {
    const struct mb5_node *node;
    int                    type, sub;
    long                   at;     /* or -1 */
};

/* GLOBAL, COMMON and EXTERNAL variables */
struct place {
    const struct mb5_node *node;
    int                    op, var;
    long                   at;     /* of the address of an array, or -1 */
};

/* A variable in the frame ASSEM sees, as in ACE */
struct slot_place {
    const struct mb5_node *node;
    int                    scope, type, array, shared;
    long                   offset;
};

/* What a statement changes here goes to its place when the statement is done. */
struct back {
    const struct mb5_node *node;
    int  var;
};

struct loop {                      /* the loops around a statement */
    int          op;               /* FOR, WHILE, REPEAT, DO */
    long         leave;            /* last EXIT; its place names the one before */
    struct loop *up;
};

#define MB5_DECLARED 200

struct gen {
    const struct mb5_node *declared[MB5_DECLARED];   /* functions of libraries */
    char                   declared_type[MB5_DECLARED];
    int                    declares;
    struct mb5_program    *p;
    const struct mb5_tree *tree;
    mb5_report             report;
    void                  *ctx;
    char                   letter[26];
    int                    scope;
    int                    fn_scope;     /* inside DEF FN: where its parameters are */
    int                    next_sub;
    struct typed          *typed;
    int                    typeds;
    long                   typed_room;
    struct named {                       /* CONST */
        const struct mb5_node *node;
        int                    scope;
    }                     *constant;
    int                    constants;
    long                   constant_room;
    struct record {                      /* STRUCT and CLASS */
        const struct mb5_node *node;
        int                    var;      /* CLASS: has the address of the descriptor, or -1 */
    }                     *record;
    int                    records;
    long                   record_room;
    struct method {                      /* METHOD, or GENERIC with sub -1 */
        const struct mb5_node *node;
        int                    sub;
    }                     *method;
    int                    methods;
    long                   method_room;
    struct spot           *spot;
    int                    spots;
    long                   spot_room;
    struct native         *native;
    int                    natives;
    long                   native_room;
    struct place          *place;
    int                    places;
    long                   place_room;
    struct assem {
        const struct mb5_node *node;
        long                   at;
    }                     *assem;
    int                    assems;
    long                   assem_room;
    struct slot_place     *frame;
    int                    frames;
    long                   frame_room;
    struct back            back[32];
    int                    backs;
    int                   *handle;       /* @name: variable with the address, or -1 */
    int                    depth;        /* constants that name constants */
    struct loop           *loop;
    struct label          *label;
    struct fixup          *fixup;
    struct alias          *alias;
    int                    labels, fixups, aliases;
    long                   label_room, fixup_room, alias_room;
    int                    keep;         /* SUB ... STATIC as in QBasic */
    int                    fresh;        /* new variables are new in every call */
    int                    direct;       /* in the direct line */
    int                    notes;        /* errors as in ACE, see NOTED in mb5_ops.def */
    int                    failed;
};

static int upper(int c) { return c >= 'a' && c <= 'z' ? c - 32 : c; }

static void error(struct gen *g, enum mb5_error_code code,
                  const struct mb5_node *n, const char *detail, long length)
{
    struct mb5_error e;

    if (g->failed)
        return;
    g->failed = 1;
    e.code = code;
    e.line = n ? n->line : 0;
    e.column = n ? n->column : 0;
    e.detail = detail;
    e.length = length;
    if (g->report)
        g->report(g->ctx, &e);
}

/* Makes room for one more entry. Returns 0 without memory. */
static int grow(struct gen *g, void *table, long used, long *room, size_t size)
{
    void *bigger;
    long want;

    if (used < *room)
        return 1;
    want = *room ? *room * 2 : 32;
    bigger = realloc(*(void **)table, (size_t)want * size);
    if (!bigger) {
        error(g, MB5_E_MEMORY, NULL, NULL, 0);
        return 0;
    }
    *(void **)table = bigger;
    *room = want;
    return 1;
}

static void emit(struct gen *g, int32_t word)
{
    if (grow(g, &g->p->code, g->p->size, &g->p->room[T_CODE], sizeof word))
        g->p->code[g->p->size++] = word;
}

static void emit1(struct gen *g, int op, int32_t a)
{
    emit(g, op);
    emit(g, a);
}

static void emit2(struct gen *g, int op, int32_t a, int32_t b)
{
    emit1(g, op, a);
    emit(g, b);
}

/* Jump with a target to be filled in; returns where. */
static long hole(struct gen *g, int op)
{
    emit1(g, op, -1);
    return g->p->size - 1;
}

static void patch(struct gen *g, long at)
{
    if (!g->failed)
        g->p->code[at] = (int32_t)g->p->size;
}

/* Start of a statement; returns the hole for the code behind it. */
static long start_line(struct gen *g, long line)
{
    emit2(g, MB5_C_STMT, (int32_t)line, -1);
    return g->p->size - 1;
}

static long start(struct gen *g, const struct mb5_node *n)
{
    return start_line(g, n->line);
}

static char *copy(struct gen *g, const char *s, long length, int capitals)
{
    char *t = malloc((size_t)length + 1);
    long i;

    if (!t) {
        error(g, MB5_E_MEMORY, NULL, NULL, 0);
        return NULL;
    }
    for (i = 0; i < length; i++)
        t[i] = (char)(capitals ? upper((unsigned char)s[i]) : s[i]);
    t[length] = '\0';
    return t;
}

static int same(const char *name, const struct mb5_node *n)
{
    long i;

    for (i = 0; i < n->length; i++)
        if (name[i] != upper((unsigned char)n->text[i]))
            return 0;
    return !name[i];
}

/* ------------------------------------------------------------- names --- */

static int is_array(const struct mb5_node *n)
{
    /* words: SIZE, ADDRESS, = */
    return (n->child && n->child->kind != MB5_N_WORD) || (n->flags & MB5_F_ARRAY);
}

/* The declaration of a name that has a type of its own, or NULL. */
static const struct typed *find_typed(const struct gen *g, const struct mb5_node *n, int scope)
{
    const struct typed *t = g->typed;
    long k;
    int i;

    for (i = 0; i < g->typeds; i++, t++) {
        if ((t->scope != scope && !t->shared) || t->node->length != n->length ||
            is_array(t->node) != is_array(n))
            continue;
        for (k = 0; k < n->length && upper((unsigned char)n->text[k]) ==
                                     upper((unsigned char)t->node->text[k]); k++)
            ;
        if (k == n->length)
            return t;
    }
    return NULL;
}

static int declared_type(const struct gen *g, const struct mb5_node *n, int scope)
{
    const struct typed *t = find_typed(g, n, scope);

    return t ? t->type : 0;
}

/* A pointer and a structure are an address in a variable, and so is an atom. */
static int plain_type(const struct mb5_node *n, int type)
{
    return type == MB5_TY_OBJECT || type == MB5_TY_ATOM || (n->flags & MB5_F_POINTER) ? '&'
                                                                                 : type;
}

static void new_type(struct gen *g, const struct mb5_node *n, int type, int scope, int shared)
{
    struct typed *t;

    if (type)
        type = plain_type(n, type);
    if (!type || n->suffix ||
        !grow(g, &g->typed, g->typeds, &g->typed_room, sizeof *t))
        return;
    t = &g->typed[g->typeds++];
    t->node = n;
    t->object = n->type == MB5_TY_OBJECT ? n : NULL;
    t->narrow = NULL;
    t->type = type;
    t->scope = scope;
    t->shared = shared;
    for (t->size = n->child; t->size && (t->size->kind != MB5_N_WORD ||
                                         t->size->op != MB5_OP_SIGN + '*'); )
        t->size = t->size->next;
}

static int member_type(const struct gen *g, const struct mb5_node *n);

static int type_of(const struct gen *g, const struct mb5_node *n)
{
    int l;

    if (n->kind == MB5_N_MEMBER)
        return member_type(g, n);
    if (n->type)
        return plain_type(n, n->type);
    if (g->typeds && (l = declared_type(g, n, g->scope)) != 0)
        return l;
    l = n->length ? upper((unsigned char)n->text[0]) - 'A' : -1;
    return l >= 0 && l < 26 ? g->letter[l] : MB5_TY_SINGLE;
}

static void set_letters(struct gen *g, const struct mb5_node *n)
{
    int type = n->op == MB5_K_DEFINT ? '%' : n->op == MB5_K_DEFLNG ? '&'
             : n->op == MB5_K_DEFSNG ? '!' : n->op == MB5_K_DEFDBL ? '#' : '$';
    int first = 0, l;

    for (n = n->child; n; n = n->next) {
        l = upper((unsigned char)n->text[0]) - 'A';
        if (l < 0 || l > 25)
            continue;
        if (!(n->flags & MB5_F_ARRAY))
            first = l;
        for (; first <= l; first++)
            g->letter[first] = (char)type;
        first = l;
    }
}

static int find_var(const struct gen *g, const struct mb5_node *n, int type,
                    int array, int scope)
{
    const struct mb5_var *v = g->p->var;
    int i;

    for (i = 0; i < g->p->vars; i++, v++)
        if (v->scope == scope && v->array == array && v->type == type &&
            v->name && same(v->name, n))
            return i;
    return -1;
}

/* n may be NULL for a hidden variable. */
static int new_var(struct gen *g, const struct mb5_node *n, int type,
                   int array, int scope)
{
    struct mb5_var *v;

    if (!grow(g, &g->p->var, g->p->vars, &g->p->room[T_VAR], sizeof *v))
        return 0;
    v = &g->p->var[g->p->vars];
    memset(v, 0, sizeof *v);
    v->type = (char)type;
    v->array = (char)array;
    v->scope = scope;
    if (scope && g->fresh && g->p->sub[scope - 1].again)
        v->local = ++g->p->sub[scope - 1].locals;
    if (n && !(v->name = copy(g, n->text, n->length, 1)))
        return 0;
    return g->p->vars++;
}

static int variable(struct gen *g, const struct mb5_node *n, int array)
{
    int type = type_of(g, n), i, k;

    if (type == MB5_TY_OBJECT || type == MB5_TY_ATOM || type == MB5_TY_BYTE) {
        error(g, MB5_E_TYPE_UNKNOWN, n, n->text, n->length);
        return 0;
    }
    if (g->fn_scope && (i = find_var(g, n, type, array, g->fn_scope)) >= 0)
        return i;
    if ((i = find_var(g, n, type, array, g->scope)) >= 0)
        return i;
    if (g->scope) {
        i = find_var(g, n, type, array, 0);
        if (i >= 0 && g->p->var[i].shared)
            return i;
        for (k = 0; i >= 0 && k < g->aliases; k++)
            if (g->alias[k].scope == g->scope && g->alias[k].var == i)
                return i;
    }
    return new_var(g, n, type, array, g->scope);
}

/* The constant a name means, or NULL. A parameter with this name hides it. */
static const struct mb5_node *constant(const struct gen *g, const struct mb5_node *n)
{
    const struct mb5_node *c, *found = NULL;
    long k;
    int i;

    if (n->kind != MB5_N_NAME || (n->flags & MB5_F_FN))
        return NULL;
    for (i = 0; i < g->constants; i++) {
        c = g->constant[i].node;
        if ((n->suffix && n->suffix != c->suffix) ||
            (g->constant[i].scope && g->constant[i].scope != g->scope &&
             g->tree->dialect == MB5_MB5))
            continue;
        for (k = 0; c->length == n->length && k < n->length &&
                    upper((unsigned char)c->text[k]) == upper((unsigned char)n->text[k]); k++)
            ;
        if (c->length != n->length || k < n->length)
            continue;
        if ((g->scope && find_var(g, n, type_of(g, n), 0, g->scope) >= 0) ||
            (g->fn_scope && find_var(g, n, type_of(g, n), 0, g->fn_scope) >= 0))
            return NULL;
        if (!found || g->constant[i].scope)
            found = c;
    }
    return found;
}

static void share(struct gen *g, const struct mb5_node *list)
{
    const struct mb5_node *n;
    int type, i;

    for (n = list->child; n; n = n->next) {
        const struct typed *t = find_typed(g, n, 0);

        type = n->type ? n->type : t ? t->type : 0;
        i = g->typeds;
        new_type(g, n, type, g->scope, 0);
        if (g->typeds > i && (t = find_typed(g, n, 0)) != NULL) {
            g->typed[i].size = t->size;
            g->typed[i].object = t->object;
            g->typed[i].narrow = NULL;
        }
        if (!type)
            type = type_of(g, n);
        i = find_var(g, n, type, is_array(n), 0);
        if (i < 0 && !is_array(n) && g->tree->dialect != MB5_AMIGABASIC)
            i = find_var(g, n, type, 1, 0);      /* ACE: SHARED a for DIM a(9) */
        if (i < 0)
            i = new_var(g, n, type, is_array(n), 0);
        if (!grow(g, &g->alias, g->aliases, &g->alias_room, sizeof *g->alias))
            return;
        g->alias[g->aliases].scope = g->scope;
        g->alias[g->aliases++].var = i;
    }
}

static int find_sub(const struct gen *g, const struct mb5_node *n, int fn)
{
    const struct mb5_sub *s = g->p->sub;
    int i, found = -1;

    /* a function may be defined again; the last one before this place counts
     * at run time, here the name is enough */
    for (i = 0; i < g->p->subs; i++, s++)
        if (s->fn == fn && s->suffix == (char)n->suffix && same(s->name, n))
            found = found < 0 || i < g->next_sub ? i : found;
    return found;
}

/* The same for an expression. In ACE and MB5 FNa is one name, so that a variable
 * may be called fname$; it is the function if there is a DEF FNa or a DEF FN a. */
static int find_fn(const struct gen *g, const struct mb5_node *n)
{
    struct mb5_node m = *n;
    char name[66];
    int found = find_sub(g, n, 1);

    if (found >= 0 || g->tree->dialect == MB5_AMIGABASIC)
        return found;
    if (n->flags & MB5_F_FN) {                   /* FN a, and the other way round */
        if (n->length > 64)
            return -1;
        memcpy(name, "FN", 2);
        memcpy(name + 2, n->text, (size_t)n->length);
        m.text = name;
        m.length += 2;
    } else if (n->length > 2 && upper((unsigned char)n->text[0]) == 'F' &&
               upper((unsigned char)n->text[1]) == 'N') {
        m.text += 2;
        m.length -= 2;
    } else {
        return -1;
    }
    return find_sub(g, &m, 1);
}

/* A name without FN that is one all the same. */
static int is_fn(const struct gen *g, const struct mb5_node *n)
{
    if (n->flags & MB5_F_FN)
        return 1;
    return g->tree->dialect != MB5_AMIGABASIC && find_fn(g, n) >= 0 &&
           !(g->fn_scope && n->kind == MB5_N_NAME &&
             find_var(g, n, type_of(g, n), 0, g->fn_scope) >= 0);
}

/* The SUB a name in an expression calls, or -1: a FUNCTION of MB5, with or
 * without its type character, and every SUB of ACE. */
static int find_function(const struct gen *g, const struct mb5_node *n)
{
    const struct mb5_sub *s = g->p->sub;
    int i, found = -1;

    if (g->tree->dialect == MB5_AMIGABASIC || (n->flags & MB5_F_FN) ||
        (n->kind != MB5_N_NAME && n->kind != MB5_N_INDEX))
        return -1;
    for (i = 0; i < g->p->subs; i++, s++)
        if (!s->fn && s->result >= 0 && same(s->name, n) &&
            (!n->suffix || n->suffix == (unsigned char)s->type)) {
            found = i;
            if (s->suffix == (char)n->suffix)
                break;
        }
    return found;
}

/* The name of the METHOD or SUB we are in, as its value */
static int own_result(const struct gen *g, const struct mb5_node *n)
{
    const struct mb5_sub *s = g->scope ? &g->p->sub[g->scope - 1] : NULL;

    return s && !g->failed && s->fn != 1 && s->result >= 0 && n->kind == MB5_N_NAME &&
           g->tree->dialect != MB5_AMIGABASIC && same(s->name, n) &&
           (!n->suffix || n->suffix == (unsigned char)s->type) ? s->result : -1;
}

static int same_text(const char *a, long length, const struct mb5_node *b)
{
    long i;

    for (i = 0; length == b->length && i < length; i++)
        if (upper((unsigned char)a[i]) != upper((unsigned char)b->text[i]))
            return 0;
    return length == b->length;
}

/* GENERIC METHOD of this name, or NULL */
static const struct mb5_node *find_generic(const struct gen *g, const struct mb5_node *n)
{
    int i;

    if (n->kind == MB5_N_NAME || n->kind == MB5_N_INDEX)
        for (i = 0; i < g->methods; i++)
            if (g->method[i].sub < 0 && same_text(n->text, n->length, g->method[i].node))
                return g->method[i].node;
    return NULL;
}

static long whole_constant(struct gen *g, const struct mb5_node *n);

static const struct mb5_node *word_of(const struct mb5_node *n, int op)
{
    for (n = n->child; n && (n->kind != MB5_N_WORD || n->op != op); n = n->next)
        ;
    return n;
}

static struct spot *new_spot(struct gen *g, const struct mb5_node *n, int array, int scope)
{
    struct spot *s;
    int i;

    for (i = 0; i < g->spots; i++)
        if (g->spot[i].scope == scope && g->spot[i].array == array &&
            same_text(n->text, n->length, g->spot[i].node))
            return &g->spot[i];
    if (!grow(g, &g->spot, g->spots, &g->spot_room, sizeof *s))
        return NULL;
    s = &g->spot[g->spots++];
    s->node = n;
    s->scope = scope;
    s->array = array;
    s->kind = CUT;
    s->size = 0;
    s->var = -1;
    return s;
}

/* STRING a SIZE n, STRING a ADDRESS x and the same with DIM */
static void declare_spot(struct gen *g, const struct mb5_node *v, int scope)
{
    const struct mb5_node *size = word_of(v, MB5_K_SIZE), *at = word_of(v, MB5_K_ADDRESS);
    struct spot *s;

    if ((!size && !at) || type_of(g, v) != '$' || !(s = new_spot(g, v, is_array(v), scope)))
        return;
    if (at)
        s->kind = VIEW;
    s->size = size ? whole_constant(g, size->child) : 32767;
    if (s->size < 1 || s->size > 32767)
        error(g, MB5_E_TYPE, v, v->text, v->length);
}

/* The string variable n if it is such a one, or NULL. */
static struct spot *find_spot(struct gen *g, const struct mb5_node *n, int array)
{
    const struct mb5_var *v;
    struct spot *s;
    int i;

    for (i = 0, s = g->spot; i < g->spots; i++, s++)
        if (s->kind == MACHINE && n->kind == MB5_N_NAME && !(n->flags & MB5_F_FN) &&
            same_text(n->text, n->length, s->node) && type_of(g, n) == s->type &&
            !constant(g, n) && variable(g, n, 0) == s->var)
            return s;
    if (!g->spots || (n->kind != MB5_N_NAME && n->kind != MB5_N_INDEX) ||
        (n->kind == MB5_N_INDEX) != array || type_of(g, n) != '$' || constant(g, n))
        return NULL;
    i = variable(g, n, array);
    if (g->failed)
        return NULL;
    v = &g->p->var[i];
    for (i = 0, s = g->spot; i < g->spots; i++, s++)
        if (s->kind != MACHINE && s->scope == v->scope && s->array == array && v->name && same(v->name, s->node)) {
            if (s->var < 0 && s->kind != CUT)
                s->var = new_var(g, NULL, '&', 0, s->kind == OWN ? 0 : s->scope);
            return s;
        }
    return NULL;
}

/* The same if it is in memory */
static struct spot *memory_spot(struct gen *g, const struct mb5_node *n)
{
    struct spot *s = find_spot(g, n, n->kind == MB5_N_INDEX);

    return s && s->kind != CUT ? s : NULL;
}

/* ------------------------------------------------------ first pass --- */

static int is_word(const struct mb5_node *n, int op);

static void new_sub(struct gen *g, const struct mb5_node *n, int fn)
{
    const struct mb5_node *v;
    struct mb5_sub *s;
    int scope;

    if (!grow(g, &g->p->sub, g->p->subs, &g->p->room[T_SUB], sizeof *s))
        return;
    s = &g->p->sub[g->p->subs];
    memset(s, 0, sizeof *s);
    s->name = copy(g, n->text, n->length, 1);
    s->type = (char)type_of(g, n);
    s->suffix = (char)n->suffix;
    s->fn = (char)fn;
    for (v = n->child; v; v = v->next)
        if (is_word(v, MB5_K_CALLBACK) || is_word(v, MB5_K_TASKPROC))
            s->entry = v->op;
    if (s->entry)
        s->type = '&';                           /* the value is for d0 */
    s->first = g->p->vars;
    s->result = -1;
    s->again = fn != 1 && g->tree->dialect != MB5_AMIGABASIC;
    scope = ++g->p->subs;
    g->fresh = 1;
    for (v = n->child->child; v; v = v->next, s->params++) {
        new_type(g, v, v->type, scope, 0);
        new_var(g, v, type_of(g, v), is_array(v), scope);
    }
    if (s->again && (n->op == MB5_K_FUNCTION || n->type || g->tree->dialect == MB5_ACE))
        s->result = new_var(g, n, s->type, 0, scope);
    g->fresh = 0;
}

static void new_method(struct gen *g, const struct mb5_node *n, int sub)
{
    if (!grow(g, &g->method, g->methods, &g->method_room, sizeof *g->method))
        return;
    g->method[g->methods].node = n;
    g->method[g->methods++].sub = sub;
}

static void new_native(struct gen *g, const struct mb5_node *n, int sub)
{
    struct native *f;

    if (!grow(g, &g->native, g->natives, &g->native_room, sizeof *f))
        return;
    f = &g->native[g->natives++];
    f->node = n;
    f->type = type_of(g, n);
    f->sub = sub;
    f->at = -1;
}

/* The function outside of BASIC that n calls, or NULL. The underscore in front may be
 * missing (ACE). */
static const struct native *find_native(const struct gen *g, const struct mb5_node *n)
{
    struct mb5_node m;
    int i, a = n->length > 1 && n->text[0] == '_', b;

    if (!g->natives || (n->kind != MB5_N_NAME && n->kind != MB5_N_INDEX) || (n->flags & MB5_F_FN))
        return NULL;
    for (i = 0; i < g->natives; i++) {
        m = *g->native[i].node;
        b = m.length > 1 && m.text[0] == '_';
        m.text += b;
        m.length -= b;
        if (same_text(n->text + a, n->length - a, &m) &&
            !(g->native[i].sub && find_sub(g, n, 0) >= 0))       /* it is in this program */
            return &g->native[i];
    }
    return NULL;
}

/* SUBs, functions and DIM SHARED may be used in front of their definition. */
static void collect(struct gen *g, const struct mb5_node *n)
{
    const struct mb5_node *v;
    int i;

    for (; n && !g->failed; n = n->next) {
        switch (n->kind) {
        case MB5_N_SUB:
            new_sub(g, n, n->op == MB5_K_METHOD ? 2 : 0);
            if (n->op == MB5_K_METHOD)
                new_method(g, n, g->p->subs - 1);
            i = g->scope;
            g->scope = g->p->subs;
            collect(g, n->child->next);
            g->scope = i;
            break;
        case MB5_N_DECLARE:
            for (v = n->child; v && (n->op == MB5_K_STRUCT || n->op == MB5_K_CLASS);
                 v = v->next)
                new_type(g, v, v->type, g->scope, 0);
            for (v = n->child; v && (n->op == MB5_K_FUNCTION || n->op == MB5_K_SUB); v = v->next) {
                const struct mb5_node *w = v->child;

                if (word_of(v, MB5_K_EXTERNAL)) {
                    new_native(g, v, n->op == MB5_K_SUB);
                    continue;
                }
                if (n->op == MB5_K_SUB)
                    continue;
                while (w && (w->kind != MB5_N_WORD || w->op != MB5_K_LIBRARY))
                    w = w->next;
                if (!w)
                    continue;
                if (g->declares == MB5_DECLARED) {
                    error(g, MB5_E_SYNTAX, v, v->text, v->length);
                    return;
                }
                g->declared[g->declares] = v;
                g->declared_type[g->declares++] = (char)type_of(g, v);
            }
            break;
        case MB5_N_DEFFN:
            if (!g->direct)
                new_sub(g, n, 1);
            break;
        case MB5_N_TYPE:
            if ((n->op == MB5_K_STRUCT || n->op == MB5_K_CLASS) &&
                grow(g, &g->record, g->records, &g->record_room, sizeof *g->record)) {
                g->record[g->records].node = n;
                g->record[g->records++].var = -1;
            }
            break;
        case MB5_N_GENERIC:
            new_method(g, n, -1);
            break;
        case MB5_N_DIM:
            for (v = n->op == MB5_K_CONST ? n->child : NULL; v; v = v->next)
                if (grow(g, &g->constant, g->constants, &g->constant_room,
                         sizeof *g->constant))
                {
                    g->constant[g->constants].node = v;
                    g->constant[g->constants++].scope = g->scope;
                }
            if (n->op == MB5_K_EXTERNAL && (n->flags & MB5_F_FN)) {
                for (v = n->child; v; v = v->next)
                    new_native(g, v, 0);
                break;
            }
            for (v = n->op == MB5_K_CONST ? NULL : n->child; v; v = v->next)
                new_type(g, v, v->type, g->scope, n->flags & MB5_F_SHARED);
            for (v = n->op == MB5_K_CONST || n->op == MB5_K_SHARED ? NULL : n->child; v;
                 v = v->next)
                declare_spot(g, v, n->flags & MB5_F_SHARED ? 0 : g->scope);
            if (n->flags & MB5_F_SHARED)
                for (v = n->child; v; v = v->next) {
                    i = find_var(g, v, type_of(g, v), is_array(v), 0);
                    if (i < 0)
                        i = new_var(g, v, type_of(g, v), is_array(v), 0);
                    if (!g->failed)
                        g->p->var[i].shared = 1;
                    if (n->op != MB5_K_DIM && n->op != MB5_K_REDIM &&
                        grow(g, &g->place, g->places, &g->place_room, sizeof *g->place)) {
                        g->place[g->places].node = v;
                        g->place[g->places].op = n->op;
                        g->place[g->places].at = -1;
                        g->place[g->places++].var = i;
                    }
                }
            break;
        case MB5_N_COMMAND:
            if (n->op == MB5_K_DEFINT || n->op == MB5_K_DEFLNG ||
                n->op == MB5_K_DEFSNG || n->op == MB5_K_DEFDBL ||
                n->op == MB5_K_DEFSTR)
                set_letters(g, n);
            break;
        case MB5_N_BLOCK: case MB5_N_IF: case MB5_N_FOR: case MB5_N_LOOP:
        case MB5_N_CASE:
            collect(g, n->child);
            break;
        }
    }
}

/* ------------------------------------------------------------ labels --- */

static long number_of(const struct mb5_node *n)
{
    long i, v = 0;

    for (i = 0; i < n->length; i++) {
        if (n->text[i] < '0' || n->text[i] > '9' || v > 100000000L)
            return -1;
        v = v * 10 + n->text[i] - '0';
    }
    return n->length ? v : -1;
}

static void label(struct gen *g, const struct mb5_node *n)
{
    struct label *l;
    long number = number_of(n);

    if (!grow(g, &g->label, g->labels, &g->label_room, sizeof *l))
        return;
    l = &g->label[g->labels++];
    l->node = n;
    l->scope = g->scope;
    l->pc = g->p->size;
    l->data = g->p->datas;
    if (number >= 0 && grow(g, &g->p->number, g->p->numbers,
                            &g->p->room[T_NUMBER], sizeof *g->p->number)) {
        g->p->number[g->p->numbers].number = number;
        g->p->number[g->p->numbers++].pc = g->p->size;
    }
}

/* Emits the place of a label, to be filled in at the end. */
static void target(struct gen *g, const struct mb5_node *n, int data)
{
    struct fixup *f;

    if (grow(g, &g->fixup, g->fixups, &g->fixup_room, sizeof *f)) {
        f = &g->fixup[g->fixups++];
        f->node = n;
        f->scope = g->scope;
        f->at = g->p->size;
        f->data = data;
    }
    emit(g, -1);
}

static int same_label(const struct mb5_node *a, const struct mb5_node *b)
{
    long i, na = number_of(a);

    if (na >= 0)
        return na == number_of(b);
    if (a->length != b->length)
        return 0;
    for (i = 0; i < a->length; i++)
        if (upper((unsigned char)a->text[i]) != upper((unsigned char)b->text[i]))
            return 0;
    return 1;
}

static void resolve(struct gen *g)
{
    const struct label *l, *found;
    const struct fixup *f;
    int i, k;

    for (i = 0; i < g->fixups && !g->failed; i++) {
        f = &g->fixup[i];
        found = NULL;
        for (k = 0; k < g->labels; k++) {
            l = &g->label[k];
            if ((l->scope == f->scope || (!l->scope && !found)) &&
                same_label(l->node, f->node)) {
                found = l;
                if (l->scope == f->scope)
                    break;
            }
        }
        if (!found)
            g->p->code[f->at] = MB5_NOWHERE;
        else
            g->p->code[f->at] = (int32_t)(f->data ? found->data : found->pc);
    }
}

/* ------------------------------------------------------- constants --- */

/* A whole number that is known now; 0 and an error if it is not. */
static long whole_constant(struct gen *g, const struct mb5_node *n)
{
    const struct mb5_node *c;
    long a, b;

    if (n->kind == MB5_N_NUMBER && number_of(n) >= 0)
        return number_of(n);
    if (g->depth < 20) {
        if ((c = constant(g, n)) != NULL) {
            g->depth++;
            a = whole_constant(g, c->child);
            g->depth--;
            return a;
        }
        if (n->kind == MB5_N_BINARY) {
            a = whole_constant(g, n->child);
            b = whole_constant(g, n->child->next);
            if (n->op == MB5_OP_SIGN + '+')
                return a + b;
            if (n->op == MB5_OP_SIGN + '-')
                return a - b;
            if (n->op == MB5_OP_SIGN + '*')
                return a * b;
        }
    }
    error(g, MB5_E_EXPECTED, n, "constant", 8);
    return 0;
}

/* Length of a variable AS STRING * n, or -1. */
static long fixed_size(struct gen *g, const struct mb5_node *n)
{
    const struct typed *t;
    long size;

    if (!g->typeds || n->suffix || (n->kind != MB5_N_NAME && n->kind != MB5_N_INDEX) ||
        (t = find_typed(g, n, g->scope)) == NULL || !t->size)
        return -1;
    size = whole_constant(g, t->size->child);
    if (size < 1 || size > 32767)
        error(g, MB5_E_TYPE, t->size, "STRING", 6);
    return size;
}

/* ------------------------------------------------------ structures --- */

struct member {
    int                    type;      /* b % & ! # $, or o: a structure in this one */
    int                    pointer;
    const struct mb5_node *record;    /* of o and of a pointer to a structure */
    long                   offset, size, count;   /* size of one element;
                                                     count 0: SIZE is missing */
};

static const struct mb5_node *find_record(const struct gen *g, const char *name, long length)
{
    int i;

    for (i = 0; name && i < g->records; i++)
        if (same_text(name, length, g->record[i].node))
            return g->record[i].node;
    return NULL;
}

/* Finds a member; name NULL: only the size of all is wanted. Returns that size, or
 * -1: an error, or -2: there is no such member. As in ACE there are no gaps between
 * the members. A CLASS starts with the members of the one it extends, or with the
 * address of its descriptor. */
static long layout(struct gen *g, const struct mb5_node *record,
                   const struct mb5_node *name, struct member *m, int depth)
{
    const struct mb5_node *n;
    struct member a;
    long offset = 0, inner;

    if (depth > 20) {
        error(g, MB5_E_NESTING, record, record->text, record->length);
        return -1;
    }
    if (record->op == MB5_K_CLASS && !record->tname) {
        offset = 4;
    } else if (record->op == MB5_K_CLASS) {
        if (!(n = find_record(g, record->tname, record->tlength))) {
            error(g, MB5_E_TYPE_UNKNOWN, record, record->tname, record->tlength);
            return -1;
        }
        if (name && (offset = layout(g, n, name, m, depth + 1)) != -2)
            return offset;
        if ((offset = layout(g, n, NULL, NULL, depth + 1)) < 0)
            return -1;
    }
    for (n = record->child; n && !g->failed; n = n->next) {
        memset(&a, 0, sizeof a);
        a.offset = offset;
        a.type = n->type;
        a.pointer = (n->flags & MB5_F_POINTER) != 0;
        if (n->type == MB5_TY_OBJECT && !(a.record = find_record(g, n->tname, n->tlength))) {
            error(g, MB5_E_TYPE_UNKNOWN, n, n->tname, n->tlength);
            return -1;
        }
        if (a.pointer || n->type == MB5_TY_ATOM)
            a.type = '&';
        if (n->child)
            a.count = whole_constant(g, n->child->child);
        if (a.type == '$') {
            a.size = n->child ? a.count : 1024;
            a.count = 0;
        } else if (a.type == MB5_TY_OBJECT) {
            if ((a.size = layout(g, a.record, NULL, NULL, depth + 1)) < 0)
                return -1;
        } else {
            a.size = a.type == MB5_TY_BYTE ? 1 : a.type == '%' ? 2 : a.type == '#' ? 8 : 4;
        }
        inner = n->child && a.type != '$' ? a.count : 1;
        if (inner < 1 || a.size < 1 || inner > 0x1000000L / a.size) {
            error(g, MB5_E_TYPE, n, n->text, n->length);
            return -1;
        }
        if (name && same_text(n->text, n->length, name)) {
            *m = a;
            return 0;
        }
        offset += inner * a.size;
    }
    return g->failed ? -1 : name ? -2 : offset;
}

/* The STRUCT of a variable, or NULL. */
static const struct mb5_node *record_of(const struct gen *g, const struct mb5_node *n)
{
    const struct typed *t = n->kind == MB5_N_NAME ? find_typed(g, n, g->scope) : NULL;

    return t && t->narrow ? t->narrow
         : t && t->object ? find_record(g, t->object->tname, t->object->tlength) : NULL;
}

/* What a->b->c is. Returns 0 after an error. */
static int find_member(struct gen *g, const struct mb5_node *n, struct member *m)
{
    const struct mb5_node *record = NULL;
    struct member base;
    long at;

    if (n->child->kind != MB5_N_MEMBER)
        record = record_of(g, n->child);
    else if (!find_member(g, n->child, &base))
        return 0;
    else
        record = base.record;
    if (!record) {
        error(g, MB5_E_TYPE, n->child, "STRUCT", 6);
        return 0;
    }
    at = layout(g, record, n, m, 0);
    if (at == -2)
        error(g, MB5_E_NAME_UNKNOWN, n, n->text, n->length);
    return at >= 0;
}

/* For the whole value: a member without its index is an address. */
static int member_type(const struct gen *g, const struct mb5_node *n)
{
    struct gen quiet = *g;
    struct member m;

    quiet.report = NULL;
    if (!find_member(&quiet, n, &m))
        return '&';
    return (m.count && !n->child->next) || m.type == MB5_TY_OBJECT ? '&'
         : m.type == MB5_TY_BYTE ? '%' : m.type;
}

/* ------------------------------------------------------- expressions --- */

static void expression(struct gen *g, const struct mb5_node *n);

/* Puts the address of the structure on the stack; the member is at m->offset from
 * there. Returns 0 after an error. */
static int member_place(struct gen *g, const struct mb5_node *n, struct member *m)
{
    struct member base;
    const struct mb5_node *index = n->child->next;
    long before = 0;

    if (!find_member(g, n, m))
        return 0;
    if (n->child->kind != MB5_N_MEMBER) {
        expression(g, n->child);
    } else {
        if (!member_place(g, n->child, &base))
            return 0;
        if (base.pointer) {
            emit2(g, MB5_C_FETCH, '&', (int32_t)base.offset);
            emit(g, 4);
        } else {
            before = base.offset;
        }
    }
    m->offset += before;
    if (index) {
        if (index->next || !m->count) {
            error(g, MB5_E_TYPE, n, n->text, n->length);
            return 0;
        }
        expression(g, index);
        emit2(g, MB5_C_PLACE, (int32_t)m->offset, (int32_t)m->size);
        /* "SIZE 1" at the end often stands for any number */
        emit(g, m->count > 1 ? (int32_t)m->count : 0);
        m->offset = 0;
        m->count = 0;
    }
    return 1;
}

static void fetch(struct gen *g, int type, const struct member *m)
{
    emit2(g, MB5_C_FETCH, type, (int32_t)m->offset);
    emit(g, (int32_t)m->size);
}

/* The statement a->b = ...: value on the stack or NULL for the one there */
static void store_member(struct gen *g, const struct mb5_node *n, const struct mb5_node *value,
                         int add)
{
    struct member m;
    int type;

    if (!member_place(g, n, &m))
        return;
    if (m.count || m.type == MB5_TY_OBJECT) {
        error(g, MB5_E_TYPE, n, n->text, n->length);
        return;
    }
    if (value) {
        expression(g, value);
    } else {
        expression(g, n);
        emit1(g, MB5_C_INTEGER, add);
        emit(g, MB5_C_ADD);
    }
    type = m.type;
    if (type != '$')
        emit1(g, MB5_C_CONVERT, type == MB5_TY_BYTE ? '%' : type);
    emit2(g, MB5_C_PUTAT, type, (int32_t)m.offset);
    emit(g, (int32_t)m.size);
}

static int text_constant(struct gen *g, const char *s, long length)
{
    struct mb5_string *t;

    if (!grow(g, &g->p->text, g->p->texts, &g->p->room[T_TEXT], sizeof *t))
        return 0;
    t = &g->p->text[g->p->texts];
    t->refs = 1;
    t->length = length;
    t->s = copy(g, s, length, 0);
    return g->p->texts++;
}

static void string(struct gen *g, const struct mb5_node *n)
{
    long length = n->length - 1;

    if (length && n->text[length] == '"')
        length--;
    emit1(g, MB5_C_TEXT, text_constant(g, n->text + 1, length));
}

/* ACE and MB5: &H with more than four digits, or with & behind it in MB5, is a
 * LONG. Returns 0 if n is no such number. */
static int long_hex(const struct gen *g, const struct mb5_node *n, uint32_t *value)
{
    long i, digits = n->length - 2;
    int c, marked = n->length > 3 && n->text[n->length - 1] == '&';

    if (g->tree->dialect == MB5_AMIGABASIC || n->length < 3 || n->text[0] != '&' ||
        upper((unsigned char)n->text[1]) != 'H')
        return 0;
    digits -= marked;
    if (digits < 5 && !marked)
        return 0;
    for (*value = 0, i = 2; i < digits + 2; i++) {
        c = upper((unsigned char)n->text[i]);
        if (*value >> 28)
            return 0;
        *value = *value << 4 | (uint32_t)(c <= '9' ? c - '0' : c - 'A' + 10);
    }
    return 1;
}

static void number(struct gen *g, const struct mb5_node *n)
{
    struct mb5_constant c;
    uint32_t value;

    if (long_hex(g, n, &value)) {
        emit1(g, MB5_C_LONG, (int32_t)value);
        return;
    }
    if (mb5_num_constant(n->text, n->length, &c) < 0) {
        error(g, MB5_E_SYNTAX, n, n->text, n->length);
        return;
    }
    if (c.type == '%')             /* &HFFFF is -1 */
        emit1(g, MB5_C_INTEGER, (int32_t)(c.bits & 0x8000
                                 ? (int32_t)(c.bits & 0xFFFF) - 65536
                                 : (int32_t)c.bits));
    else if (c.type == '&')
        emit1(g, MB5_C_LONG, (int32_t)(uint32_t)c.bits);
    else if (c.type == '!')
        emit1(g, MB5_C_SINGLE, (int32_t)(uint32_t)c.bits);
    else
        emit2(g, MB5_C_DOUBLE, (int32_t)(uint32_t)(c.bits >> 32),
              (int32_t)(uint32_t)c.bits);
}

static void call_arguments(struct gen *g, const struct mb5_node *name, int sub, int op);
static int is_word(const struct mb5_node *n, int op);

/* Returns how many there are. */
static int arguments(struct gen *g, const struct mb5_node *n)
{
    int count = 0;

    for (; n; n = n->next, count++)
        expression(g, n);
    return count;
}

/* A function of a library: DECLARE FUNCTION name LIBRARY. In ACE the type need not
 * be written again. */
static int declared(const struct gen *g, const struct mb5_node *n)
{
    int i;
    long k;

    for (i = 0; i < g->declares; i++) {
        if (g->declared[i]->length != n->length ||
            (type_of(g, n) != g->declared_type[i] &&
             (g->tree->dialect == MB5_AMIGABASIC || n->suffix)))
            continue;
        for (k = 0; k < n->length &&
                    upper((unsigned char)n->text[k]) ==
                    upper((unsigned char)g->declared[i]->text[k]); k++)
            ;
        if (k == n->length)
            return g->declared_type[i];
    }
    return 0;
}

static void outside(struct gen *g, const struct mb5_node *n, int type)
{
    int count = arguments(g, n->child), variables = -1;

    if (!type)                                   /* a& may be an address */
        variables = variable(g, n, 0);
    emit2(g, MB5_C_OUTSIDE, text_constant(g, n->text, n->length), variables);
    emit(g, (type ? MB5_OUT_FUNCTION | type << 8 : 0) |
            (g->tree->dialect == MB5_AMIGABASIC ? 0 : MB5_OUT_ACE));
    emit(g, count);
}

static void unsupported(struct gen *g, int keyword)
{
    emit1(g, MB5_C_UNSUPPORTED, keyword);
}

/* Indexes of an element. ACE keeps the last one next to each other, we the first. */
static int indexes(struct gen *g, const struct mb5_node *n)
{
    int count;

    if (g->tree->dialect != MB5_ACE || !n)
        return arguments(g, n);
    count = indexes(g, n->next);
    expression(g, n);
    return count + 1;
}

static void fetch(struct gen *g, int type, const struct member *m);

static void spot_address(struct gen *g, const struct spot *s, const struct mb5_node *n)
{
    if (s->kind == MACHINE) {
        emit1(g, MB5_C_MACHINE, (int32_t)s->at);
        if (s->pointer) {
            emit2(g, MB5_C_FETCH, '&', 0);
            emit(g, 4);
        }
        return;
    }
    emit1(g, MB5_C_LOAD, s->var);
    if (n->kind != MB5_N_INDEX || !n->child)
        return;
    if (n->child->next) {
        unsupported(g, MB5_K_ADDRESS);
        return;
    }
    expression(g, n->child);
    emit2(g, MB5_C_PLACE, 0, (int32_t)s->size);
    emit(g, 0);
}

static void spot_op(struct gen *g, int op, const struct spot *s)
{
    emit2(g, op, s->kind == MACHINE ? s->type : '$', 0);
    emit(g, (int32_t)s->size);
}

static void nobody(struct gen *g, const struct mb5_node *n, int sub)
{
    char text[100];

    sprintf(text, "nobody has this name: %s", sub ? "_SUB_" : n->text[0] == '_' ? "" : "_");
    strncat(text, n->text, n->length < 60 ? (size_t)n->length : 60);
    error(g, MB5_E_MACHINE, n, text, (long)strlen(text));
}

/* Call of a function outside of BASIC; value: its result is needed */
static void call_native(struct gen *g, const struct mb5_node *n, const struct native *f, int value)
{
    const struct mb5_node *v, *to = f->node->child;
    int count = 0, type;

    to = to && to->kind == MB5_N_PARAMS ? to->child : NULL;
    if (f->at < 0) {
        nobody(g, n, f->sub);
        return;
    }
    for (v = n->child; v; v = v->next, count++) {
        expression(g, v);
        if (to) {
            type = type_of(g, to);
            if (type != '$')
                emit1(g, MB5_C_CONVERT, type);
            to = to->next;
        }
    }
    if (count > MB5_OUTSIDE)
        error(g, MB5_E_ARGUMENTS, n, n->text, n->length);
    emit2(g, MB5_C_NATIVE, (int32_t)f->at, f->sub | (value ? f->type << 8 : 0));
    emit(g, count);
}

/* Cuts the text on the stack to what fits. */
static void cut(struct gen *g, const struct spot *s)
{
    emit1(g, MB5_C_INTEGER, (int32_t)s->size - 1);
    emit2(g, MB5_C_FUNCTION, MB5_K_LEFT_S, 2);
}

/* A variable with the value of a place in memory; write_back() puts it there again. */
static void borrow(struct gen *g, const struct mb5_node *n, int type)
{
    int var;

    if (g->backs == (int)(sizeof g->back / sizeof *g->back)) {
        error(g, MB5_E_NESTING, n, n->text, n->length);
        return;
    }
    expression(g, n);
    var = new_var(g, NULL, type, 0, g->scope);
    emit1(g, MB5_C_STORE, var);
    emit1(g, MB5_C_REF, var);
    g->back[g->backs].node = n;
    g->back[g->backs++].var = var;
}

static void write_back(struct gen *g)
{
    const struct spot *s;
    struct member m;
    int i;

    for (i = 0; i < g->backs && !g->failed; i++) {
        const struct mb5_node *n = g->back[i].node;

        if ((s = memory_spot(g, n)) != NULL) {
            spot_address(g, s, n);
            emit1(g, MB5_C_LOAD, g->back[i].var);
            spot_op(g, MB5_C_PUTAT, s);
        } else if (member_place(g, n, &m)) {
            emit1(g, MB5_C_LOAD, g->back[i].var);
            emit2(g, MB5_C_PUTAT, m.type, (int32_t)m.offset);
            emit(g, (int32_t)m.size);
        }
    }
    g->backs = 0;
}

/* Memory for the strings whose address this SUB or the main program wants */
static void own_memory(struct gen *g, int scope, int keep)
{
    const struct mb5_sub *sub = scope ? &g->p->sub[scope - 1] : NULL;
    struct spot *s;
    int i, k;

    for (i = 0; i < g->spots && !g->failed; i++) {
        s = &g->spot[i];
        if (s->kind != OWN || s->scope != scope)
            continue;
        if (s->var < 0)
            s->var = new_var(g, NULL, '&', 0, 0);
        emit1(g, MB5_C_LOAD, s->var);
        emit1(g, MB5_C_OBJECT, (int32_t)s->size);
        emit1(g, MB5_C_STORE, s->var);
        k = scope ? find_var(g, s->node, '$', 0, scope) : -1;
        if (k >= 0 && (k < sub->first || k >= sub->first + sub->params))
            k = -1;
        if (keep && k < 0)
            continue;
        emit1(g, MB5_C_LOAD, s->var);
        emit1(g, k >= 0 ? MB5_C_LOAD : MB5_C_TEXT, k >= 0 ? k : text_constant(g, "", 0));
        spot_op(g, MB5_C_PUTAT, s);
    }
}

static void reference(struct gen *g, const struct mb5_node *n)
{
    struct member m;
    int count;

    if (memory_spot(g, n)) {
        borrow(g, n, type_of(g, n));
        return;
    }
    if (n->kind == MB5_N_MEMBER) {
        count = member_type(g, n);
        if (!find_member(g, n, &m))
            return;
        if ((m.count && !n->child->next) || m.type == MB5_TY_OBJECT)
            error(g, MB5_E_TYPE, n, n->text, n->length);
        else
            borrow(g, n, count);
        return;
    }

    if (n->kind == MB5_N_NAME) {
        emit1(g, MB5_C_REF, variable(g, n, 0));
    } else if (n->kind == MB5_N_INDEX && n->child) {
        count = indexes(g, n->child);
        emit2(g, MB5_C_REFELEMENT, variable(g, n, 1), count);
    } else if (n->kind == MB5_N_INDEX) {
        emit1(g, MB5_C_REFARRAY, variable(g, n, 1));
    } else {
        unsupported(g, -1);
    }
}

/* SIZEOF; -1 for what has no fixed size. ACE gives every string 1024 bytes. */
static long size_of(struct gen *g, const struct mb5_node *n)
{
    const struct mb5_node *record;
    struct member m;
    int type = 0;

    if (n->kind == MB5_N_MEMBER)
        return find_member(g, n, &m) ? m.size * (m.count && !n->child->next ? m.count : 1) : 0;
    if (n->kind == MB5_N_NAME &&
        ((record = find_record(g, n->text, n->length)) != NULL ||
         (record = record_of(g, n)) != NULL))
        return layout(g, record, NULL, NULL, 0);
    if (n->kind == MB5_N_WORD)
        switch (n->op) {
        case MB5_K_BYTE:     return 1;
        case MB5_K_SHORTINT: return 2;
        case MB5_K_LONGINT: case MB5_K_ADDRESS: case MB5_K_SINGLE: return 4;
        case MB5_K_STRING:   return 1024;
        }
    else if (n->kind == MB5_N_NAME)
        type = type_of(g, n);
    return type == '%' ? 2 : type == '&' || type == '!' ? 4 : type == '#' ? 8
         : type == '$' ? 1024 : -1;
}

static void address(struct gen *g, const struct mb5_node *n);

/* INVOKE a(...): a has what @name or BIND returned */
static void invoke(struct gen *g, const struct mb5_node *n, int value)
{
    struct mb5_node to = *n;
    const struct mb5_node *list = n->kind == MB5_N_INDEX ? n->child
                                : n->kind == MB5_N_MEMBER ? n->child->next : NULL;
    struct mb5_node base;
    int count;

    if (n->kind == MB5_N_MEMBER) {
        base = *n->child;
        base.next = NULL;
        to.child = &base;
    } else {
        to.kind = MB5_N_NAME;
        to.child = NULL;
        to.flags &= (unsigned char)~MB5_F_ARRAY;
    }
    expression(g, &to);
    emit1(g, MB5_C_CONVERT, '&');
    count = arguments(g, list);
    emit2(g, MB5_C_INVOKE, count, value);
}

/* ACE: an atom and the name of a class are known by the FNV-1a hash of their name
 * in capitals. */
static int32_t hash(const char *s, long length)
{
    uint32_t h = 2166136261UL;

    if (length > 2 && s[0] == '#' && s[1] == ':') {
        s += 2;
        length -= 2;
    }
    for (; length-- > 0; s++)
        h = ((h ^ (uint32_t)upper((unsigned char)*s)) * 16777619UL) & 0xFFFFFFFFUL;
    return (int32_t)h;
}

/* Does this METHOD take what an ON of GENERIC lists? */
static int fits(const struct mb5_node *method, const struct mb5_node *generic,
                const struct mb5_node *on)
{
    const struct mb5_node *have = method->child->child, *want = generic->child->child;

    for (on = on->child; have && want; have = have->next, want = want->next) {
        if (want->op != MB5_K_CLASS && want->op != MB5_K_ATOM)
            continue;
        if (!on || !have->tname || !same_text(have->tname, have->tlength, on))
            return 0;
        on = on->next;
    }
    return !have && !want && !on;
}

/* A call of a GENERIC METHOD */
static void dispatch(struct gen *g, const struct mb5_node *call,
                     const struct mb5_node *generic, int value)
{
    const struct mb5_node *v, *want = generic->child->child, *on, *tag;
    int count = 0, places = 0, i, type, words;
    long size;

    for (v = call->child; v && want; v = v->next, want = want->next, count++) {
        expression(g, v);
        type = want->op == MB5_K_SHORTINT ? '%' : want->op == MB5_K_SINGLE ? '!'
             : want->op == MB5_K_STRING ? '$' : '&';
        emit1(g, MB5_C_CONVERT, type);
        places += want->op == MB5_K_CLASS || want->op == MB5_K_ATOM;
    }
    if (v || want || places < 1 || places > 8) {
        error(g, MB5_E_ARGUMENTS, call, call->text, call->length);
        return;
    }
    emit(g, MB5_C_DISPATCH);
    size = g->p->size;
    emit(g, 0);
    emit(g, value);
    emit(g, count);
    emit(g, places);
    for (want = generic->child->child, i = 0; want; want = want->next, i++)
        if (want->op == MB5_K_CLASS || want->op == MB5_K_ATOM)
            emit(g, i | (want->op == MB5_K_CLASS ? 256 : 0));
    for (on = generic->child->next; on && !g->failed; on = on->next) {
        for (i = 0; i < g->methods; i++)
            if (g->method[i].sub >= 0 &&
                same_text(generic->text, generic->length, g->method[i].node) &&
                fits(g->method[i].node, generic, on))
                break;
        if (i == g->methods) {
            error(g, MB5_E_NAME_UNKNOWN, on, generic->text, generic->length);
            return;
        }
        emit(g, g->method[i].sub);
        for (tag = on->child, words = 0; tag; tag = tag->next, words++)
            emit(g, hash(tag->text, tag->length));
        if (words != places)
            error(g, MB5_E_ARGUMENTS, on, generic->text, generic->length);
    }
    if (!g->failed)
        g->p->code[size] = (int32_t)(g->p->size - size - 1);
}

static void function(struct gen *g, const struct mb5_node *n)
{
    int count;
    long size;

    switch (n->op) {
    case MB5_K_LBOUND: case MB5_K_UBOUND:
        count = arguments(g, n->child->next);
        emit2(g, MB5_C_BOUND, (n->op == MB5_K_UBOUND) | (g->tree->dialect == MB5_ACE) << 1,
              variable(g, n->child, 1));
        emit(g, count);
        return;
    case MB5_K_INVOKE:
        invoke(g, n->child, 1);
        return;
    case MB5_K_GADGET:
        if (is_word(n->child, MB5_K_GETATTR)) {
            const struct mb5_node *tag = n->child->next->next;
            int number = tag->kind == MB5_N_NAME ? mb5_gadget_tag(tag->text, tag->length) : -1;

            expression(g, n->child->next);
            if (number < 0)
                expression(g, tag);
            else
                emit1(g, MB5_C_INTEGER, number);
            emit2(g, MB5_C_FUNCTION, n->op, 2);
            return;
        }
        emit2(g, MB5_C_FUNCTION, n->op, arguments(g, n->child));
        return;
    case MB5_K_SIZEOF:
        size = size_of(g, n->child);
        if (size < 0)
            unsupported(g, n->op);
        emit1(g, MB5_C_LONG, size < 0 ? 0 : (int32_t)size);
        return;
    case MB5_K_VARPTR:
        if (g->tree->dialect == MB5_ACE || n->child->kind == MB5_N_MEMBER ||
            memory_spot(g, n->child)) {
            address(g, n->child);
            return;
        }
        reference(g, n->child);
        emit2(g, MB5_C_FUNCTION, n->op, 1);
        return;
    default:
        if (mb5_gadget_kind(n)) {
            emit1(g, MB5_C_INTEGER, mb5_gadget_kind(n));
            return;
        }
        if (n->op == MB5_K_SADD && memory_spot(g, n->child)) {
            address(g, n->child);
            return;
        }
        if (n->op == MB5_K_LEN && (size = fixed_size(g, n->child)) >= 0) {
            emit1(g, MB5_C_INTEGER, (int32_t)size);
            return;
        }
        count = arguments(g, n->child);
        if (n->op == MB5_K_FRE && g->tree->dialect == MB5_AMIGABASIC) {
            emit1(g, MB5_C_INTEGER, 0);          /* no more than the original has */
            count++;
        }
        emit2(g, MB5_C_FUNCTION, n->op, count);
    }
}

static int binary_op(int op)
{
    switch (op) {
    case MB5_OP_LE:          return MB5_C_LE;
    case MB5_OP_GE:          return MB5_C_GE;
    case MB5_OP_NE:          return MB5_C_NE;
    case MB5_OP_SIGN + '=':  return MB5_C_EQ;
    case MB5_OP_SIGN + '<':  return MB5_C_LT;
    case MB5_OP_SIGN + '>':  return MB5_C_GT;
    case MB5_OP_SIGN + '+':  return MB5_C_ADD;
    case MB5_OP_SIGN + '-':  return MB5_C_SUB;
    case MB5_OP_SIGN + '*':  return MB5_C_MUL;
    case MB5_OP_SIGN + '/':  return MB5_C_DIV;
    case MB5_OP_SIGN + '\\': return MB5_C_INTDIV;
    case MB5_OP_SIGN + '^':  return MB5_C_POWER;
    case MB5_K_MOD:          return MB5_C_MOD;
    case MB5_K_AND:          return MB5_C_AND;
    case MB5_K_OR:           return MB5_C_OR;
    case MB5_K_XOR:          return MB5_C_XOR;
    case MB5_K_EQV:          return MB5_C_EQV;
    }
    return MB5_C_IMP;
}

/* @a, for ACE also VARPTR(a): of a text the place of its first character */
static void address(struct gen *g, const struct mb5_node *n)
{
    const struct native *f;
    const struct spot *s;
    struct mb5_node whole;
    struct member m;
    int sub;
    long over, code;

    if (n->kind == MB5_N_MEMBER) {
        if (member_place(g, n, &m))
            fetch(g, MB5_TY_OBJECT, &m);
        return;
    }
    if ((f = find_native(g, n)) != NULL && f->at >= 0) {
        emit1(g, MB5_C_MACHINE, (int32_t)f->at);
        return;
    }
    if ((s = memory_spot(g, n)) != NULL) {
        spot_address(g, s, n);
        return;
    }
    if (n->kind == MB5_N_NAME && g->spots && type_of(g, n) == '$') {
        whole = *n;                              /* @a$ for DIM a$(9) ADDRESS x */
        whole.kind = MB5_N_INDEX;
        whole.flags |= MB5_F_ARRAY;
        if (find_var(g, n, '$', 1, g->scope) >= 0 && (s = memory_spot(g, &whole)) != NULL) {
            spot_address(g, s, &whole);
            return;
        }
    }
    if (n->kind == MB5_N_NAME && find_var(g, n, type_of(g, n), 0, g->scope) < 0 &&
        g->handle && (sub = find_sub(g, n, 0)) >= 0) {
        if (g->handle[sub] < 0)
            g->handle[sub] = new_var(g, NULL, '&', 0, 0);
        if (g->p->sub[sub].entry) {
            over = hole(g, MB5_C_JUMP);
            code = g->p->size;
            if (g->p->sub[sub].entry == MB5_K_CALLBACK)
                emit2(g, MB5_C_CALLF, sub, g->p->sub[sub].params);
            else
                emit2(g, MB5_C_CALL, sub, 0);
            emit(g, MB5_C_LEAVE);
            patch(g, over);
            emit1(g, MB5_C_LOAD, g->handle[sub]);
            emit2(g, MB5_C_HOOK, (int32_t)code, g->p->sub[sub].entry == MB5_K_TASKPROC);
        } else {
            emit1(g, MB5_C_LOAD, g->handle[sub]);
            emit1(g, MB5_C_HANDLE, sub);
        }
        emit1(g, MB5_C_STORE, g->handle[sub]);
        emit1(g, MB5_C_LOAD, g->handle[sub]);
        return;
    }
    if (type_of(g, n) == '$' && !(n->kind == MB5_N_INDEX && !n->child)) {
        expression(g, n);
        emit2(g, MB5_C_FUNCTION, MB5_K_SADD, 1);
        return;
    }
    if (n->kind == MB5_N_NAME && find_var(g, n, type_of(g, n), 0, g->scope) < 0 &&
        find_var(g, n, type_of(g, n), 1, g->scope) >= 0)
        emit1(g, MB5_C_REFARRAY, variable(g, n, 1));      /* @a for DIM a(9) */
    else
        reference(g, n);
    emit2(g, MB5_C_FUNCTION, MB5_K_ADDRESS, 1);
}

static void expression(struct gen *g, const struct mb5_node *n)
{
    const struct native *f;
    const struct mb5_node *c;
    const struct spot *s;
    struct member m;
    int count, sub;

    if (g->failed)
        return;
    if ((f = find_native(g, n)) != NULL) {
        call_native(g, n, f, 1);
        return;
    }
    switch (n->kind) {
    case MB5_N_EMPTY:
        emit(g, MB5_C_NONE);
        break;
    case MB5_N_NUMBER:
        number(g, n);
        break;
    case MB5_N_STRING:
        string(g, n);
        break;
    case MB5_N_NAME:
        if (is_fn(g, n)) {
            sub = find_fn(g, n);
            emit2(g, MB5_C_FN, sub, 0);
        } else if ((sub = declared(g, n)) != 0) {
            outside(g, n, sub);
        } else if ((sub = find_function(g, n)) >= 0) {
            call_arguments(g, n, sub, MB5_C_CALLF);
        } else if (find_generic(g, n)) {
            dispatch(g, n, find_generic(g, n), 1);
        } else if ((c = constant(g, n)) != NULL) {
            if (g->depth > 20) {                 /* CONST a = a */
                error(g, MB5_E_NESTING, n, n->text, n->length);
                return;
            }
            g->depth++;
            expression(g, c->child);
            g->depth--;
            if (c->suffix && c->suffix != '$')
                emit1(g, MB5_C_CONVERT, c->suffix);
        } else if ((s = memory_spot(g, n)) != NULL) {
            spot_address(g, s, n);
            spot_op(g, MB5_C_FETCH, s);
        } else {
            emit1(g, MB5_C_LOAD, variable(g, n, 0));
        }
        break;
    case MB5_N_INDEX:
        if (is_fn(g, n)) {
            count = arguments(g, n->child);
            emit2(g, MB5_C_FN, find_fn(g, n), count);
            break;
        }
        if ((sub = declared(g, n)) != 0) {
            outside(g, n, sub);
            break;
        }
        if ((sub = find_function(g, n)) >= 0) {
            call_arguments(g, n, sub, MB5_C_CALLF);
            break;
        }
        if (find_generic(g, n)) {
            dispatch(g, n, find_generic(g, n), 1);
            break;
        }
        if ((s = memory_spot(g, n)) != NULL) {
            spot_address(g, s, n);
            spot_op(g, MB5_C_FETCH, s);
            break;
        }
        count = indexes(g, n->child);
        emit2(g, MB5_C_ELEMENT, variable(g, n, 1), count);
        break;
    case MB5_N_UNARY:
        expression(g, n->child);
        if (n->op == MB5_K_NOT)
            emit(g, g->tree->dialect == MB5_AMIGABASIC ? MB5_C_NOT : MB5_C_WIDENOT);
        else if (n->op == MB5_OP_SIGN + '-')
            emit(g, MB5_C_NEG);
        break;
    case MB5_N_BINARY:
        expression(g, n->child);
        expression(g, n->child->next);
        emit(g, n->op == MB5_K_MOD && g->tree->dialect != MB5_AMIGABASIC
                    ? MB5_C_WIDEMOD : binary_op(n->op));
        break;
    case MB5_N_FUNCTION:
        function(g, n);
        break;
    case MB5_N_MEMBER:
        if (member_place(g, n, &m))
            fetch(g, m.count ? MB5_TY_OBJECT : m.type, &m);
        break;
    case MB5_N_ADDRESS:
        address(g, n->child);
        break;
    case MB5_N_ATOM:
        emit1(g, MB5_C_LONG, hash(n->text, n->length));
        break;
    case MB5_N_INDIRECT:                         /* *%a, *&a, *!a */
        expression(g, n->child);
        emit2(g, MB5_C_FETCH, n->type, 0);
        emit(g, -1);
        break;
    default:
        unsupported(g, -1);
    }
}

/* -------------------------------------------------------- statements --- */

static void block(struct gen *g, const struct mb5_node *n);

static int is_word(const struct mb5_node *n, int op)
{
    return n && n->kind == MB5_N_WORD && n->op == op;
}

static void channel(struct gen *g, const struct mb5_node *n)
{
    expression(g, n->child);
    emit(g, MB5_C_CHANNEL);
}

/* Gives a variable AS STRING * n its length again after something else than an
 * assignment has changed it. */
static void fix(struct gen *g, const struct mb5_node *n)
{
    long size = fixed_size(g, n);
    const struct spot *s = size < 0 ? find_spot(g, n, n->kind == MB5_N_INDEX) : NULL;

    if (s && s->kind == CUT) {
        if (n->kind != MB5_N_NAME)
            reference(g, n);
        expression(g, n);
        cut(g, s);
        if (n->kind != MB5_N_NAME)
            emit(g, MB5_C_ASSIGN);
        else
            emit1(g, MB5_C_STORE, variable(g, n, 0));
    }
    if (size < 0)
        return;
    if (n->kind == MB5_N_NAME) {
        expression(g, n);
        emit1(g, MB5_C_FIXED, (int32_t)size);
        emit1(g, MB5_C_STORE, variable(g, n, 0));
    } else {
        reference(g, n);
        expression(g, n);
        emit1(g, MB5_C_FIXED, (int32_t)size);
        emit(g, MB5_C_ASSIGN);
    }
}

static long hole(struct gen *g, int op);
static void patch(struct gen *g, long at);

/* ASSERT condition, message */
static void assert_statement(struct gen *g, const struct mb5_node *v)
{
    long wrong, good;

    expression(g, v);
    wrong = hole(g, MB5_C_JFALSE);
    good = hole(g, MB5_C_JUMP);
    patch(g, wrong);
    emit1(g, MB5_C_TEXT, v->next ? text_constant(g, "ASSERT FAILED: ", 15)
                                 : text_constant(g, "ASSERT FAILED", 13));
    emit(g, MB5_C_PRINT);
    if (v->next) {
        expression(g, v->next);
        emit(g, MB5_C_PRINT);
    }
    emit(g, MB5_C_NEWLINE);
    emit(g, MB5_C_END);
    patch(g, good);
}

static void print_statement(struct gen *g, const struct mb5_node *n)
{
    const struct mb5_node *v = n->child;
    int newline = 1, using = 0;

    if (is_word(v, MB5_OP_SIGN + '#')) {
        channel(g, v);
        v = v->next;
    } else if (n->op == MB5_K_LPRINT) {
        emit1(g, MB5_C_INTEGER, -1);             /* the printer */
        emit(g, MB5_C_CHANNEL);
    }
    for (; v; v = v->next) {
        newline = 1;
        if (is_word(v, MB5_K_USING)) {
            expression(g, v->child);
            emit(g, MB5_C_USING);
            using = 1;
        } else if (is_word(v, MB5_OP_SIGN + ';')) {
            newline = 0;
        } else if (is_word(v, MB5_OP_SIGN + ',')) {
            newline = 0;
            if (!using)
                emit(g, MB5_C_COMMA);
        } else if (v->kind == MB5_N_FUNCTION &&
                   (v->op == MB5_K_TAB || v->op == MB5_K_SPC)) {
            expression(g, v->child);
            emit(g, v->op == MB5_K_TAB ? MB5_C_TAB : MB5_C_SPC);
            newline = g->tree->dialect == MB5_ACE;       /* measured: tab1.bas */
        } else if (v->kind == MB5_N_FUNCTION && v->op == MB5_K_PTAB && !using) {
            expression(g, v->child);
            emit2(g, MB5_C_GRAPHIC, MB5_K_PTAB, 0);
            emit(g, 1);
            newline = 0;                         /* measured */
        } else {
            expression(g, v);
            emit(g, using ? MB5_C_PRINTUSING : MB5_C_PRINT);
        }
    }
    if (using)
        emit(g, MB5_C_ENDUSING);
    if (newline)
        emit(g, MB5_C_NEWLINE);
}

static void write_statement(struct gen *g, const struct mb5_node *n)
{
    const struct mb5_node *v = n->child;
    int first = 1;

    if (is_word(v, MB5_OP_SIGN + '#')) {
        channel(g, v);
        v = v->next;
    }
    for (; v; v = v->next)
        if (v->kind != MB5_N_WORD) {
            expression(g, v);
            emit1(g, MB5_C_WRITE, !first);
            first = 0;
        }
    emit(g, MB5_C_NEWLINE);
}

static void input_statement(struct gen *g, const struct mb5_node *n)
{
    const struct mb5_node *v = n->child, *w;
    int whole = n->op == MB5_K_LINE, flags = whole ? 0 : 1;
    long at;

    if (is_word(v, MB5_OP_SIGN + '#')) {
        channel(g, v);
        for (v = v->next; v; v = v->next) {
            reference(g, v);
            emit1(g, MB5_C_FILEITEM, whole);
            fix(g, v);
        }
        return;
    }
    if (is_word(v, MB5_OP_SIGN + ';')) {
        flags |= 2;
        v = v->next;
    }
    at = g->p->size;
    if (v->kind == MB5_N_STRING) {
        string(g, v);
        v = v->next;
        flags |= 4;
        if (is_word(v, MB5_OP_SIGN + ','))
            flags &= ~1;
        v = v->next;
    }
    emit2(g, MB5_C_INPUT, flags, whole);
    for (w = v; v; v = v->next) {
        reference(g, v);
        emit2(g, MB5_C_ITEM, !v->next, (int32_t)at);
    }
    for (; w; w = w->next)
        fix(g, w);
}

static void open_statement(struct gen *g, const struct mb5_node *n)
{
    const struct mb5_node *a = n->child, *v = a->next;
    int mode = 'R', record = 0;

    if (v->kind != MB5_N_WORD) {                 /* OPEN mode,channel,name */
        record = arguments(g, a) == 4;
        emit1(g, MB5_C_OPENMODE, record);
        return;
    }
    if (v->op == MB5_K_FOR) {
        v = v->next;
        mode = v->op == MB5_K_INPUT ? 'I' : v->op == MB5_K_OUTPUT ? 'O' : 'A';
        v = v->next;
    }
    v = v->next;                                 /* behind AS */
    expression(g, a);
    expression(g, v);
    if (v->next && v->next->next) {
        expression(g, v->next->next);
        record = 1;
    }
    emit2(g, MB5_C_OPEN, mode, record);
}

static void field_statement(struct gen *g, const struct mb5_node *n)
{
    const struct mb5_node *v = n->child;
    int first = 1;

    expression(g, v);
    emit(g, MB5_C_CHANNEL);
    for (v = v->next; v; v = v->next->next->next) {
        expression(g, v);
        if (memory_spot(g, v->next->next)) {
            unsupported(g, MB5_K_FIELD);
            return;
        }
        reference(g, v->next->next);
        emit1(g, MB5_C_FIELD, first);
        first = 0;
    }
}

static int is_event(int keyword)
{
    return keyword == MB5_K_BREAK || keyword == MB5_K_TIMER || keyword == MB5_K_MENU ||
           keyword == MB5_K_MOUSE || keyword == MB5_K_COLLISION || keyword == MB5_K_WINDOW ||
           keyword == MB5_K_GADGET || keyword == MB5_K_ERROR;
}

/* ACE: also without quotes. */
static void library_name(struct gen *g, const struct mb5_node *n)
{
    if (n->kind == MB5_N_NAME && g->tree->dialect != MB5_AMIGABASIC && type_of(g, n) != '$')
        emit1(g, MB5_C_TEXT, text_constant(g, n->text, n->length));
    else
        expression(g, n);
}

static void on_statement(struct gen *g, const struct mb5_node *n)
{
    const struct mb5_node *v = n->child, *t;
    int count = 0;
    long over, sub;

    if (v->kind == MB5_N_WORD) {
        if (v->op != MB5_K_ERROR || g->notes) {
            if (!is_event(v->op) || (v->op == MB5_K_TIMER && !v->child)) {
                unsupported(g, v->op);
                return;
            }
            if (n->op == MB5_K_CALL) {           /* a routine that only calls the SUB */
                over = hole(g, MB5_C_JUMP);
                sub = g->p->size;
                if (find_sub(g, v->next, 0) < 0)
                    unsupported(g, MB5_K_CALL);
                else
                    call_arguments(g, v->next, find_sub(g, v->next, 0), MB5_C_CALL);
                emit1(g, MB5_C_RETURN, -1);
                patch(g, over);
                if (v->child)
                    expression(g, v->child);
                emit2(g, MB5_C_ONEVENT, v->op, (int32_t)sub);
                return;
            }
            if (v->child)
                expression(g, v->child);
            emit1(g, MB5_C_ONEVENT, v->op | (n->op == MB5_K_GOTO ? MB5_BY_GOTO : 0));
            if (number_of(v->next) == 0)
                emit(g, -1);
            else
                target(g, v->next, 0);
        } else if (number_of(v->next) == 0) {
            emit1(g, MB5_C_ONERROR, -1);
        } else {
            emit(g, MB5_C_ONERROR);
            target(g, v->next, 0);
        }
        return;
    }
    if (n->op == MB5_K_CALL) {
        unsupported(g, n->op);
        return;
    }
    expression(g, v);
    for (t = v->next; t; t = t->next)
        count++;
    emit1(g, n->op == MB5_K_GOSUB ? MB5_C_ONGOSUB : MB5_C_ONGOTO, count);
    for (t = v->next; t; t = t->next)
        target(g, t, 0);
}

/* Type of a parameter that is no array, 0 if there is none. */
static int parameter(const struct gen *g, int sub, int number)
{
    const struct mb5_sub *s = &g->p->sub[sub];
    const struct mb5_var *v;

    if (g->failed || number >= s->params)
        return 0;
    v = &g->p->var[s->first + number];
    return v->array ? 0 : v->type;
}

/* ACE converts a number to the type of the parameter; AmigaBASIC does not
 * (error 13). A variable of another type is passed as a value then. */
static int other_type(const struct gen *g, int sub, int number, const struct mb5_node *v)
{
    int type = parameter(g, sub, number), own = type_of(g, v);

    return g->tree->dialect != MB5_AMIGABASIC && type && type != '$' && own != '$' &&
           own != type && (v->kind == MB5_N_NAME || v->child) ? type : 0;
}

/* In ACE a SUB cannot change the variables it is called with, but arrays. */
static int by_value(const struct gen *g, const struct mb5_node *v)
{
    return g->tree->dialect == MB5_ACE && (v->kind == MB5_N_NAME || v->child);
}

static void call_arguments(struct gen *g, const struct mb5_node *name, int sub, int op)
{
    const struct mb5_node *v;
    int count = 0, type;

    for (v = name->child; v; v = v->next, count++)
        if ((v->kind == MB5_N_NAME || v->kind == MB5_N_INDEX) &&
            !(v->flags & (MB5_F_PAREN | MB5_F_FN)) && !constant(g, v) &&
            find_function(g, v) < 0 && !find_generic(g, v) && !find_native(g, v) &&
            !by_value(g, v) && !(type = other_type(g, sub, count, v)) &&
            (op == MB5_C_CALL || !memory_spot(g, v))) {
            reference(g, v);
        } else {
            expression(g, v);
            if (g->tree->dialect != MB5_AMIGABASIC && (type = parameter(g, sub, count)) &&
                type != '$')
                emit1(g, MB5_C_CONVERT, type);
        }
    emit2(g, op, sub, count);
}

static void call_statement(struct gen *g, const struct mb5_node *n)
{
    const struct mb5_node *name = n->child;
    int sub;

    if (n->op == MB5_K_INVOKE) {
        invoke(g, name->child, 0);
        return;
    }
    if (n->op < 0 && find_native(g, name)) {
        call_native(g, name, find_native(g, name), 0);
        return;
    }
    if (n->op < 0 && find_generic(g, name)) {
        dispatch(g, name, find_generic(g, name), 0);
        return;
    }
    if (n->op >= 0 || (name->kind != MB5_N_NAME && name->kind != MB5_N_INDEX)) {
        unsupported(g, MB5_K_CALL);
        return;
    }
    sub = find_sub(g, name, 0);
    if (sub < 0) {
        if (declared(g, name) && g->tree->dialect == MB5_AMIGABASIC) {
            emit1(g, MB5_C_INTEGER, 5);          /* measured */
            emit(g, MB5_C_ERROR);
        } else {
            outside(g, name, 0);
        }
        return;
    }
    call_arguments(g, name, sub, MB5_C_CALL);
}

/* Makes the descriptor of a class and those it extends, if they are not there, and
 * puts its address on the stack. */
static void descriptor(struct gen *g, const struct mb5_node *record)
{
    const struct mb5_node *up = find_record(g, record->tname, record->tlength);
    int i = 0, var;

    while (i < g->records && g->record[i].node != record)
        i++;
    if (i == g->records || g->failed)
        return;
    if (g->record[i].var < 0)
        g->record[i].var = new_var(g, NULL, '&', 0, 0);
    var = g->record[i].var;
    emit1(g, MB5_C_LOAD, var);
    emit1(g, MB5_C_OBJECT, 8);
    emit1(g, MB5_C_STORE, var);
    emit1(g, MB5_C_LOAD, var);
    emit1(g, MB5_C_LONG, hash(record->text, record->length));
    emit2(g, MB5_C_PUTAT, '&', 0);
    emit(g, 4);
    if (up) {
        emit1(g, MB5_C_LOAD, var);
        descriptor(g, up);
        emit2(g, MB5_C_PUTAT, '&', 4);
        emit(g, 4);
    }
    emit1(g, MB5_C_LOAD, var);
}

/* Tells an object and those in it of what class they are. */
static void identify(struct gen *g, int var, long offset, const struct mb5_node *record)
{
    const struct mb5_node *n, *r;
    struct member m;

    if (record->op == MB5_K_CLASS) {
        emit1(g, MB5_C_LOAD, var);
        descriptor(g, record);
        emit2(g, MB5_C_PUTAT, '&', (int32_t)offset);
        emit(g, 4);
    }
    for (r = record; r && !g->failed; r = find_record(g, r->tname, r->tlength))
        for (n = r->child; n && !g->failed; n = n->next)
            if (n->type == MB5_TY_OBJECT && !(n->flags & MB5_F_POINTER) && !n->child &&
                layout(g, record, n, &m, 0) >= 0)
                identify(g, var, offset + m.offset, m.record);
}

/* Only the names count, and collect() has them. */
static void declare_statement(struct gen *g, const struct mb5_node *n)
{
    const struct mb5_node *v, *w;
    long size;
    int i;

    if (n->op == MB5_K_GENERIC) {                /* of another module */
        if (!find_generic(g, n))
            unsupported(g, n->op);
        return;
    }
    if (n->op == MB5_K_STRUCT || n->op == MB5_K_CLASS) {
        for (v = n->child; v && !g->failed; v = v->next) {
            if (v->child) {
                unsupported(g, MB5_K_DECLARE);
                continue;
            }
            if (!(w = find_record(g, v->tname, v->tlength))) {
                error(g, MB5_E_TYPE_UNKNOWN, v, v->tname, v->tlength);
                return;
            }
            i = variable(g, v, 0);
            if ((v->flags & MB5_F_POINTER) || g->failed)
                continue;
            if ((size = layout(g, w, NULL, NULL, 0)) < 1) {
                error(g, MB5_E_TYPE, v, v->tname, v->tlength);
                return;
            }
            g->p->var[i].local = 0;              /* one for all calls of a SUB */
            emit1(g, MB5_C_LOAD, i);
            emit1(g, MB5_C_OBJECT, (int32_t)size);
            emit1(g, MB5_C_STORE, i);
            identify(g, i, 0, w);
        }
        return;
    }
    for (v = n->child; v; v = v->next) {
        for (w = v->child; w && (w->kind != MB5_N_WORD || w->op == -1); w = w->next)
            ;
        if (w && (w->op == MB5_K_INVOKABLE || w->op == MB5_K_EXTERNAL)) {
            continue;
        } else if (w && w->op != MB5_K_LIBRARY) {
            unsupported(g, w->op);
        } else if (w && g->tree->dialect == MB5_AMIGABASIC) {
            if (type_of(g, v) == '$') {          /* measured */
                emit1(g, MB5_C_INTEGER, 13);
                emit(g, MB5_C_ERROR);
            }
        } else if (w && w->child) {
            library_name(g, w->child);
            emit2(g, MB5_C_GRAPHIC, MB5_K_LIBRARY, MB5_FORM(-1) | MB5_STEP1 | MB5_STEP2);
            emit(g, 1);
        } else if (!w && n->op != MB5_K_SUB && n->op != MB5_K_FUNCTION) {
            unsupported(g, MB5_K_DECLARE);
        }
    }
}

/* Upper bounds of an array; the words behind them are not meant. */
static int indexes_of(struct gen *g, const struct mb5_node *n)
{
    int count;

    if (!n || n->kind == MB5_N_WORD)
        return 0;
    if (g->tree->dialect != MB5_ACE) {
        expression(g, n);
        return 1 + indexes_of(g, n->next);
    }
    count = indexes_of(g, n->next);
    expression(g, n);
    return count + 1;
}

static int constant_bound(const struct gen *g, const struct mb5_node *n)
{
    if (n->kind == MB5_N_BINARY || n->kind == MB5_N_UNARY)
        return constant_bound(g, n->child) &&
               (!n->child->next || constant_bound(g, n->child->next));
    return n->kind == MB5_N_NUMBER || constant(g, n) != NULL;
}

static void assign(struct gen *g, const struct mb5_node *to, const struct mb5_node *value);

static void dim_statement(struct gen *g, const struct mb5_node *n)
{
    const struct mb5_node *v, *w, *at;
    const struct spot *s;
    struct mb5_node whole;
    int i, k, count, to, once;

    if (n->op == MB5_K_SHARED) {
        share(g, n);
        return;
    }
    if (n->op == MB5_K_CONST)                    /* collect() has them */
        return;
    if (n->op == MB5_K_EXTERNAL) {
        for (v = n->flags & MB5_F_FN ? NULL : n->child; v && !g->failed; v = v->next) {
            whole = *v;
            whole.kind = MB5_N_NAME;
            if (is_array(v))
                unsupported(g, n->op);
            else if (!memory_spot(g, &whole))
                nobody(g, v, 0);
        }
        return;
    }
    if (n->op != MB5_K_DIM && n->op != MB5_K_REDIM && n->op != MB5_K_COMMON && n->op != MB5_K_GLOBAL && n->op != MB5_K_STATIC &&
        n->op != MB5_K_SHORTINT && n->op != MB5_K_LONGINT && n->op != MB5_K_ADDRESS &&
        n->op != MB5_K_SINGLE && n->op != MB5_K_STRING && n->op != MB5_K_ATOM) {
        unsupported(g, n->op);
        return;
    }
    for (v = n->child; v && !g->failed; v = v->next) {
        i = variable(g, v, is_array(v));
        if (n->op == MB5_K_COMMON) {
            g->p->var[i].common = 1;
            continue;
        }
        if (n->op == MB5_K_STATIC)
            g->p->var[i].local = 0;
        at = word_of(v, MB5_K_ADDRESS);
        whole = *v;
        whole.child = NULL;
        whole.kind = is_array(v) ? MB5_N_INDEX : MB5_N_NAME;
        whole.flags |= is_array(v) ? MB5_F_ARRAY : 0;
        if (at && (s = memory_spot(g, &whole)) != NULL && s->kind != MACHINE) {
            expression(g, at->child);
            emit1(g, MB5_C_CONVERT, '&');
            emit1(g, MB5_C_STORE, s->var);
            continue;
        }
        if (at && is_array(v)) {
            count = indexes_of(g, v->child);
            expression(g, at->child);
            emit2(g, MB5_C_VIEW, i, count);
            continue;
        }
        count = to = 0;
        once = g->keep;
        for (w = v->child; w && w->kind != MB5_N_WORD; w = w->next, count++)
        {
            to |= w->op == MB5_K_TO && w->kind == MB5_N_BINARY;
            once &= constant_bound(g, w);
        }
        for (w = v->child; w && w->kind != MB5_N_WORD; w = w->next)
            if (!to && g->tree->dialect == MB5_ACE) {
                indexes_of(g, w);
                while (w->next && w->next->kind != MB5_N_WORD)
                    w = w->next;
            } else if (w->op == MB5_K_TO && w->kind == MB5_N_BINARY) {
                expression(g, w->child);
                expression(g, w->child->next);
            } else {
                if (to)
                    emit(g, MB5_C_NONE);
                expression(g, w);
            }
        if (count && (once || n->op == MB5_K_REDIM))     /* QBasic has made it before */
            emit1(g, MB5_C_ONCE, n->op == MB5_K_REDIM ? 2 : 1);
        if (count)
            emit2(g, to ? MB5_C_DIMTO : MB5_C_DIM, i, count);
        for (k = 0; count && k < g->places; k++)     /* machine code wants its address */
            if (g->place[k].at >= 0 && g->place[k].var == i) {
                emit1(g, MB5_C_MACHINE, (int32_t)g->place[k].at);
                emit1(g, MB5_C_REFARRAY, i);
                emit2(g, MB5_C_FUNCTION, MB5_K_ADDRESS, 1);
                emit2(g, MB5_C_PUTAT, '&', 0);
                emit(g, 4);
            }
        for (; w; w = w->next) {                 /* ACE */
            if (w->op == MB5_OP_SIGN + '=' && !is_array(v)) {
                assign(g, &whole, w->child);
            } else if (w->op != MB5_K_SIZE && w->op != MB5_OP_SIGN + '*') {
                                                 /* our strings grow */
                unsupported(g, w->op);
            }
        }
    }
}

static void if_statement(struct gen *g, const struct mb5_node *n, long next)
{
    const struct mb5_node *then = n->child->next;
    long other, end;

    expression(g, n->child);
    other = hole(g, MB5_C_JFALSE);
    if (then->child && then->child->line != n->line)
        patch(g, next);            /* RESUME NEXT goes on in the next line */
    block(g, then->child);
    if (then->next) {
        end = hole(g, MB5_C_JUMP);
        patch(g, other);
        block(g, then->next->child);
        patch(g, end);
    } else {
        patch(g, other);
    }
}

/* The statements of a loop. Behind the loop end_loop() has to follow. */
static void loop_block(struct gen *g, struct loop *l, int op, const struct mb5_node *n)
{
    l->op = op;
    l->leave = -1;
    l->up = g->loop;
    g->loop = l;
    block(g, n);
    g->loop = l->up;
}

static void end_loop(struct gen *g, const struct loop *l)
{
    long at = l->leave, before;

    for (; at >= 0 && !g->failed; at = before) {
        before = g->p->code[at];
        patch(g, at);
    }
}

/* EXIT FOR leaves the nearest FOR, also out of a WHILE in it. */
static void exit_loop(struct gen *g, const struct mb5_node *n, int op)
{
    struct loop *l = g->loop;
    long at;

    while (l && l->op != op)
        l = l->up;
    if (!l) {
        error(g, MB5_E_NO_START, n, n->text, n->length);
        return;
    }
    emit1(g, MB5_C_JUMP, (int32_t)l->leave);
    at = g->p->size - 1;
    l->leave = at;
}

/* Ends of the blocks of CASE and SELECT: a chain as in exit_loop(). */
static void block_ends(struct gen *g, long *end)
{
    emit1(g, MB5_C_JUMP, (int32_t)*end);
    *end = g->p->size - 1;
}

static void patch_ends(struct gen *g, long end)
{
    long before;

    for (; end >= 0 && !g->failed; end = before) {
        before = g->p->code[end];
        patch(g, end);
    }
}

/* Type of a value that is good enough to keep it: DOUBLE for all numbers
 * that are not just a variable. */
static int kept_type(const struct gen *g, const struct mb5_node *n)
{
    const struct mb5_node *c;
    int type = '#', i;

    switch (n->kind) {
    case MB5_N_STRING:
        return '$';
    case MB5_N_NAME: case MB5_N_INDEX:
        if ((c = constant(g, n)) != NULL && g->depth < 20)
            return kept_type(g, c->child);
        type = type_of(g, n);
        if ((i = find_function(g, n)) >= 0)
            type = g->p->sub[i].type;
        break;
    case MB5_N_FUNCTION:
        type = mb5_function_type(n->op) == '$' ? '$' : '#';
        break;
    case MB5_N_BINARY:
        if (n->op == MB5_OP_SIGN + '+' && kept_type(g, n->child) == '$')
            type = '$';
        break;
    }
    return type == '$' || type == '%' || type == '&' || type == '!' ? type : '#';
}

/* MB5: SELECT CASE. The value goes into a hidden variable. */
static void select_statement(struct gen *g, const struct mb5_node *n)
{
    const struct mb5_node *v = n->child, *w, *e;
    long end = -1, other, next = start(g, n);
    int i = new_var(g, NULL, kept_type(g, v), 0, g->scope), more;

    expression(g, v);
    emit1(g, MB5_C_STORE, i);
    patch(g, next);
    for (w = v->next; w && w->next && !g->failed; w = w->next->next) {
        if (!w->child) {                         /* ELSE */
            block(g, w->next->child);
            break;
        }
        patch(g, start(g, w));
        for (e = w->child, more = 0; e; e = e->next, more = 1) {
            emit1(g, MB5_C_LOAD, i);
            if (is_word(e, MB5_K_TO)) {
                expression(g, e->child);
                emit(g, MB5_C_GE);
                emit1(g, MB5_C_LOAD, i);
                expression(g, e->child->next);
                emit(g, MB5_C_LE);
                emit(g, MB5_C_AND);
            } else if (e->kind == MB5_N_WORD) {
                expression(g, e->child);
                emit(g, binary_op(e->op));
            } else {
                expression(g, e);
                emit(g, MB5_C_EQ);
            }
            if (more)
                emit(g, MB5_C_OR);
        }
        other = hole(g, MB5_C_JFALSE);
        block(g, w->next->child);
        block_ends(g, &end);
        patch(g, other);
    }
    patch_ends(g, end);
}

/* ACE: the first condition that is true. */
static void case_statement(struct gen *g, const struct mb5_node *n)
{
    const struct mb5_node *v;
    long end = -1, other;

    for (v = n->child; v && v->next && !g->failed; v = v->next->next) {
        patch(g, start(g, v));
        expression(g, v);
        other = hole(g, MB5_C_JFALSE);
        block(g, v->next->child);
        block_ends(g, &end);
        patch(g, other);
    }
    patch_ends(g, end);
}

/* ACE: in a CASE the variable has the members of this class. */
static void typecase_statement(struct gen *g, const struct mb5_node *n)
{
    const struct mb5_node *object = n->child, *v, *was, *record;
    struct typed *t = object->kind == MB5_N_NAME
                    ? (struct typed *)find_typed(g, object, g->scope) : NULL;
    long end = -1, other;
    int i = t ? (int)(t - g->typed) : -1;

    for (v = object->next; v && v->next && !g->failed; v = v->next->next) {
        patch(g, start(g, v));
        other = -1;
        was = i >= 0 ? g->typed[i].narrow : NULL;
        if (v->kind != MB5_N_EMPTY) {
            if (!(record = find_record(g, v->text, v->length)) || record->op != MB5_K_CLASS) {
                error(g, MB5_E_TYPE_UNKNOWN, v, v->text, v->length);
                return;
            }
            expression(g, object);
            emit1(g, MB5_C_ISA, hash(v->text, v->length));
            other = hole(g, MB5_C_JFALSE);
            if (i >= 0)
                g->typed[i].narrow = record;
        }
        block(g, v->next->child);
        if (i >= 0)
            g->typed[i].narrow = was;
        block_ends(g, &end);
        if (other >= 0)
            patch(g, other);
    }
    patch_ends(g, end);
}

static void keep_in_place(struct gen *g, const struct spot *s, const struct mb5_node *n)
{
    if (!s)
        return;
    spot_address(g, s, n);
    emit1(g, MB5_C_LOAD, s->var);
    spot_op(g, MB5_C_PUTAT, s);
}

static void for_statement(struct gen *g, const struct mb5_node *n, long next)
{
    const struct mb5_node *name = n->child, *from = name->next;
    const struct mb5_node *to = from->next, *step = to->next;
    int v = variable(g, name, 0), type, limit, by;
    const struct spot *s;
    struct loop l;
    long top, leave;

    if (g->failed)
        return;
    s = memory_spot(g, name);                    /* it counts in the variable all the same */
    type = g->p->var[v].type;
    limit = new_var(g, NULL, type, 0, g->scope);
    by = new_var(g, NULL, type, 0, g->scope);
    expression(g, from);
    expression(g, to);
    if (step->kind == MB5_N_EMPTY)
        emit1(g, MB5_C_INTEGER, 1);
    else
        expression(g, step);
    emit1(g, MB5_C_STORE, by);
    emit1(g, MB5_C_STORE, limit);
    emit1(g, MB5_C_STORE, v);
    top = g->p->size;
    emit1(g, MB5_C_FORTEST, v);
    emit2(g, limit, by, -1);
    leave = g->p->size - 1;
    keep_in_place(g, s, name);
    patch(g, next);
    loop_block(g, &l, MB5_K_FOR, step->next->child);
    next = start_line(g, step->next->length);    /* NEXT */
    if (s) {
        expression(g, name);
        emit1(g, MB5_C_STORE, v);
    }
    emit1(g, MB5_C_FORNEXT, v);
    emit(g, by);
    emit(g, (int32_t)top);
    patch(g, next);
    patch(g, leave);
    keep_in_place(g, s, name);
    end_loop(g, &l);
}

static void do_statement(struct gen *g, const struct mb5_node *n)
{
    const struct mb5_node *before = n->child, *behind = before->next;
    long top = g->p->size, next = start(g, n), leave = -1, end = -1;
    struct loop l;

    if (before->kind != MB5_N_EMPTY) {
        expression(g, before);
        leave = hole(g, MB5_C_JFALSE);
    }
    patch(g, next);
    loop_block(g, &l, MB5_K_DO, behind->next->child);
    next = start_line(g, behind->next->length);  /* LOOP */
    if (behind->kind != MB5_N_EMPTY) {
        expression(g, behind);
        end = hole(g, MB5_C_JFALSE);
    }
    emit1(g, MB5_C_JUMP, (int32_t)top);
    patch(g, next);
    if (leave >= 0)
        patch(g, leave);
    if (end >= 0)
        patch(g, end);
    end_loop(g, &l);
}

static void loop_statement(struct gen *g, const struct mb5_node *n)
{
    long top = g->p->size, next = start(g, n), leave;
    struct loop l;

    if (n->op == MB5_K_REPEAT) {
        patch(g, next);
        loop_block(g, &l, n->op, n->child->next->child);
        next = start_line(g, n->child->next->length);    /* UNTIL */
        expression(g, n->child);
        emit1(g, MB5_C_JFALSE, (int32_t)top);
        patch(g, next);
        end_loop(g, &l);
        return;
    }
    expression(g, n->child);
    leave = hole(g, MB5_C_JFALSE);
    patch(g, next);
    loop_block(g, &l, n->op, n->child->next->child);
    emit1(g, MB5_C_JUMP, (int32_t)top);
    patch(g, leave);
    end_loop(g, &l);
}

static void sub_statement(struct gen *g, const struct mb5_node *n)
{
    const struct mb5_node *b = n->child->next;
    char letter[26];
    long behind = hole(g, MB5_C_JUMP);
    int old = g->scope, sub = g->next_sub++, keep = 0;
    struct loop *loop = g->loop;

    for (; b && b->kind != MB5_N_BLOCK; b = b->next)
        keep |= is_word(b, MB5_K_STATIC) && g->tree->dialect == MB5_MB5;
    g->loop = NULL;
    memcpy(letter, g->letter, sizeof letter);
    if (!g->failed)
        g->p->sub[sub].pc = g->p->size;
    g->fresh = !keep;
    g->keep = keep;
    if (!g->failed)
        g->p->sub[sub].from = g->p->vars;
    g->scope = sub + 1;
    own_memory(g, g->scope, keep);
    block(g, b ? b->child : NULL);
    if (b)
        patch(g, start_line(g, b->length));      /* END SUB, for breakpoints */
    emit(g, MB5_C_ENDSUB);
    if (!g->failed)
        g->p->sub[sub].end = g->p->size;
    if (!g->failed)
        g->p->sub[sub].to = g->p->vars;
    g->fresh = g->keep = 0;
    g->loop = loop;
    g->scope = old;
    memcpy(g->letter, letter, sizeof letter);
    patch(g, behind);
}

static void deffn_statement(struct gen *g, const struct mb5_node *n)
{
    int sub = g->next_sub++, old = g->fn_scope;
    long behind;

    emit2(g, MB5_C_DEFFN, sub, -1);
    behind = g->p->size - 1;
    if (!g->failed)
        g->p->sub[sub].pc = g->p->size;
    g->fn_scope = sub + 1;
    expression(g, n->child->next);
    if (!g->failed)
        emit1(g, MB5_C_CONVERT, g->p->sub[sub].type);
    emit(g, MB5_C_ENDFN);
    g->fn_scope = old;
    patch(g, behind);
}

static void data_statement(struct gen *g, const struct mb5_node *n)
{
    const struct mb5_node *v;
    struct mb5_data *d;

    for (v = n->child; v; v = v->next) {
        if (!grow(g, &g->p->data, g->p->datas, &g->p->room[T_DATA], sizeof *d))
            return;
        d = &g->p->data[g->p->datas++];
        d->quoted = v->length && v->text[0] == '"';
        d->length = v->length - d->quoted;
        if (d->quoted && d->length && v->text[v->length - 1] == '"')
            d->length--;
        d->line = n->line;
        d->text = copy(g, v->text + d->quoted, d->length, 0);
    }
}

/* With a target, -1 without one. */
static void jump(struct gen *g, int op, const struct mb5_node *t)
{
    emit(g, op);
    if (t)
        target(g, t, op == MB5_C_RESTORE);
    else
        emit(g, op == MB5_C_RESTORE ? 0 : -1);
}

/* ---------------------------------------------------------- graphics --- */

/* Arguments of graphics commands: p x and y, r two points, n a value, s text,
 * m an array or an element of it. OBJECT.SHAPE has n or s. */
static const struct { short keyword; const char *form; } graphics[] = {
    {MB5_K_PSET, "pn"}, {MB5_K_PRESET, "pn"}, {MB5_K_CIRCLE, "pnnnnn"},
    {MB5_K_PAINT, "pnnn"}, {MB5_K_AREA, "p"}, {MB5_K_AREAFILL, "n"},
    {MB5_K_PATTERN, "nm"}, {MB5_K_PALETTE, "nnnn"}, {MB5_K_GET, "ppm"},
    {MB5_K_PUT, "pm"}, {MB5_K_SCROLL, "rnn"}, {MB5_K_WINDOW, "nsrnn"},
    {MB5_K_SCREEN, "nnnnn"}, {MB5_K_LINE, "ppnn"}, {MB5_K_MENU, "nnns"},
    /* i: any number of objects, one operation for each, or one for all */
    {MB5_K_OBJECT_SHAPE, "nn"}, {MB5_K_OBJECT_X, "nn"}, {MB5_K_OBJECT_Y, "nn"},
    {MB5_K_OBJECT_VX, "nn"}, {MB5_K_OBJECT_VY, "nn"}, {MB5_K_OBJECT_AX, "nn"},
    {MB5_K_OBJECT_AY, "nn"}, {MB5_K_OBJECT_HIT, "nnn"}, {MB5_K_OBJECT_PLANES, "nnn"},
    {MB5_K_OBJECT_PRIORITY, "nn"}, {MB5_K_OBJECT_CLIP, "r"}, {MB5_K_OBJECT_ON, "i"},
    {MB5_K_OBJECT_OFF, "i"}, {MB5_K_OBJECT_START, "i"}, {MB5_K_OBJECT_STOP, "i"},
    {MB5_K_OBJECT_CLOSE, "i"}, {MB5_K_SOUND, "nnnn"}, {MB5_K_WAVE, "nm"},
    {MB5_K_SAY, "sm"}, {MB5_K_SAYSAVE, "ssm"}, {MB5_K_PLAY, "s"}, {MB5_K_DRAW, "s"},
    {MB5_K_VIEW, "rnn"}, {MB5_K_BEVELBOX, "rn"}, {MB5_K_FONT, "sn"}, {MB5_K_STYLE, "n"},
    {MB5_K_MSGBOX, "ss"}
};

/* WINDOW as in QBasic: no number */
static int is_plane(const struct mb5_node *n)
{
    return n->op == MB5_K_WINDOW && (!n->child || n->child->kind == MB5_N_RECT ||
                                     is_word(n->child, MB5_K_SCREEN));
}

/* NULL if the statement has nothing to do with graphics. */
static const char *graphic_form(const struct mb5_node *n)
{
    const struct mb5_node *v = n->child;
    unsigned i;

    if (n->kind != MB5_N_COMMAND ||
        ((n->op == MB5_K_GET || n->op == MB5_K_PUT) && v->kind != MB5_N_POINT) ||
        (n->op == MB5_K_LINE && v->kind != MB5_N_POINT) ||
        (n->op == MB5_K_VIEW && is_word(v, MB5_K_PRINT)) ||
        (n->op == MB5_K_MENU && v->kind == MB5_N_WORD && v->op != MB5_K_RESET))
        return NULL;
    if (is_plane(n))
        return "r";
    for (i = 0; i < sizeof graphics / sizeof *graphics; i++)
        if (n->op == MB5_K_PALETTE && is_word(v, MB5_K_USING))
            return "m";
        else if (graphics[i].keyword == n->op)     /* ACE: address and length */
            return n->op == MB5_K_WAVE && v->next && v->next->next ? "nnn"
                                                                   : graphics[i].form;
    return NULL;
}

/* SCREEN as in QBasic */
static int is_pc_screen(const struct gen *g, const struct mb5_node *n)
{
    const struct mb5_node *v = n->child;
    int count = 0;

    if (g->tree->dialect != MB5_MB5 || n->kind != MB5_N_COMMAND || n->op != MB5_K_SCREEN ||
        (v && v->kind == MB5_N_WORD))
        return 0;
    for (; v; v = v->next)
        count++;
    return count < 5;
}

static int uses_pc(const struct gen *g, const struct mb5_node *n)
{
    for (; n; n = n->next)
        if (is_pc_screen(g, n) || uses_pc(g, n->child))
            return 1;
    return 0;
}

static int uses_window(const struct mb5_node *n)
{
    for (; n; n = n->next)
        if ((graphic_form(n) && n->op != MB5_K_SOUND && n->op != MB5_K_WAVE &&
             n->op != MB5_K_SAY && n->op != MB5_K_SAYSAVE && n->op != MB5_K_PLAY && n->op != MB5_K_STYLE &&
             n->op != MB5_K_MSGBOX) ||
            (n->kind == MB5_N_COMMAND && n->op == MB5_K_GADGET) ||
            (n->kind == MB5_N_FUNCTION &&
            (n->op == MB5_K_GADGET || n->op == MB5_K_POINT || n->op == MB5_K_PMAP || n->op == MB5_K_WINDOW ||
             n->op == MB5_K_MENU || n->op == MB5_K_MOUSE || n->op == MB5_K_PTAB)) ||
            uses_window(n->child))
            return 1;
    return 0;
}

static void point(struct gen *g, const struct mb5_node *p)
{
    if (p) {
        expression(g, p->child);
        expression(g, p->child->next);
    } else {
        emit(g, MB5_C_NONE);
        emit(g, MB5_C_NONE);
    }
}

static void graphic(struct gen *g, const struct mb5_node *n, const char *form)
{
    const struct mb5_node *v = n->child;
    int count = 0, word = -1, step = 0, points = 0;

    if (*form == 'i') {
        do {
            if (v)
                expression(g, v);
            emit2(g, MB5_C_GRAPHIC, n->op, MB5_FORM(-1));
            emit(g, v != NULL);
            v = v ? v->next : NULL;
        } while (v);
        return;
    }

    if (v && v->kind == MB5_N_WORD) {
        word = v->op;
        v = v->next;
    }
    if (n->op == MB5_K_LINE && (!v->next || v->next->kind != MB5_N_POINT)) {
        point(g, NULL);                          /* LINE -(x,y) */
        count = 2;
        points = 1;
        form++;
    }
    for (; *form; form++) {
        if (v && v->kind == MB5_N_WORD) {
            word = v->op >= 0 ? v->op : v->length == 2 ? MB5_BOXFILL : MB5_BOX;
            v = v->next;
        }
        switch (*form) {
        case 'p':
            if (v && v->op == MB5_K_STEP)
                step |= 1 << points;
            points++;
            point(g, v);
            count += 2;
            break;
        case 'r':
            if (v && v->kind == MB5_N_RECT) {
                if (v->child->next->op == MB5_K_STEP)
                    step |= MB5_STEP2;
                point(g, v->child);
                point(g, v->child->next);
            } else {
                point(g, NULL);
                point(g, NULL);
            }
            count += 4;
            break;
        case 'm':
            if (!v) {
                emit(g, MB5_C_NONE);
                emit(g, MB5_C_NONE);
            } else if (v->kind != MB5_N_NAME && v->kind != MB5_N_INDEX) {
                unsupported(g, n->op);
                return;
            } else {
                emit1(g, MB5_C_REFARRAY, variable(g, v, 1));
                if (v->child)
                    reference(g, v);
                else
                    emit(g, MB5_C_NONE);
            }
            count += 2;
            break;
        default:
            if (v)
                expression(g, v);
            else
                emit(g, MB5_C_NONE);
            count++;
        }
        v = v ? v->next : NULL;
    }
    if (v && v->kind == MB5_N_WORD)
        word = v->op >= 0 ? v->op : v->length == 2 ? MB5_BOXFILL : MB5_BOX;
    if (n->op == MB5_K_SOUND && word < 0 && g->tree->dialect == MB5_ACE)
        word = MB5_PERIOD;
    if (is_pc_screen(g, n))
        word = MB5_PC;
    if (is_plane(n) && word < 0)
        word = MB5_PLANE;
    if (g->tree->dialect == MB5_ACE && (n->op == MB5_K_WINDOW || n->op == MB5_K_SCREEN))
        step |= MB5_STEP1;                       /* the rules of ACE, see screen.c */
    emit2(g, MB5_C_GRAPHIC, n->op, MB5_FORM(word) | step);
    emit(g, count);
}

static void value_or_none(struct gen *g, const struct mb5_node *n)
{
    if (n)
        expression(g, n);
    else
        emit(g, MB5_C_NONE);
}

/* GADGET of ACE. All tags go to the host before the statement itself. */
static void gadget(struct gen *g, const struct mb5_node *n)
{
    const struct mb5_node *v = n->child, *type, *tag;
    int word = v->kind == MB5_N_WORD ? v->op : -1, count = 0, number, i;

    if (word >= 0) {
        v = v->next;
        tag = word == MB5_K_SETATTR ? v->next : NULL;
        type = NULL;
    } else {
        for (type = v, i = 0; type && i < 4; i++)
            type = type->next;
        tag = type && mb5_gadget_kind(type) ? type->next : NULL;
        if (type && mb5_gadget_kind(type))
            word = MB5_GADTOOLS;
    }
    for (; tag; tag = tag->next) {
        number = tag->kind == MB5_N_BINARY && tag->op == MB5_OP_SIGN + '=' &&
                 tag->child->kind == MB5_N_NAME
               ? mb5_gadget_tag(tag->child->text, tag->child->length) : -1;
        if (number < 0) {
            error(g, MB5_E_NAME_UNKNOWN, tag, tag->kind == MB5_N_BINARY ? tag->child->text : "",
                  tag->kind == MB5_N_BINARY ? tag->child->length : 0);
            return;
        }
        emit1(g, MB5_C_INTEGER, number);
        v = tag->child->next;
        if (v->kind == MB5_N_INDEX && !v->child) {       /* GTCY_Labels=a$() */
            emit1(g, MB5_C_REFARRAY, variable(g, v, 1));
            emit(g, MB5_C_NONE);
            count = 3;
        } else {
            expression(g, v);
            count = 2;
        }
        emit2(g, MB5_C_GRAPHIC, n->op, MB5_FORM(MB5_TAG));
        emit(g, count);
    }
    v = n->child->kind == MB5_N_WORD ? n->child->next : n->child;
    count = 0;
    if (word == MB5_K_SETATTR) {
        expression(g, v);
        count = 1;
    } else if (n->child->kind == MB5_N_WORD) {
        for (; v; v = v->next, count++)
            value_or_none(g, v);
    } else {
        expression(g, v);
        v = v->next;
        if (v->kind == MB5_N_WORD)
            emit1(g, MB5_C_INTEGER, v->op == MB5_K_ON);
        else
            expression(g, v);
        v = v->next;
        value_or_none(g, v);
        v = v ? v->next : NULL;
        for (i = 0; i < 2; i++)
            point(g, v && v->kind == MB5_N_RECT ? i ? v->child->next : v->child : NULL);
        if (type && type->kind == MB5_N_WORD)
            emit1(g, MB5_C_INTEGER, type->op == MB5_K_BUTTON ? 1 : type->op == MB5_K_STRING ? 2
                                  : type->op == MB5_K_LONGINT ? 3 : type->op == MB5_K_POTX ? 4 : 5);
        else
            value_or_none(g, type);
        for (i = 0; i < 4; i++) {
            type = type ? type->next : NULL;
            value_or_none(g, word == MB5_GADTOOLS ? NULL : type);
        }
        count = 12;
    }
    emit2(g, MB5_C_GRAPHIC, n->op, MB5_FORM(word));
    emit(g, count);
}

/* MESSAGE and SERIAL: READ gets a text, all others are one operation. */
static void port_statement(struct gen *g, const struct mb5_node *n)
{
    const struct mb5_node *word = n->child, *v, *to;
    struct mb5_node value, channel, length;
    int count = 0;

    if (word->op != MB5_K_READ) {
        for (v = word->next; v; v = v->next, count++)
            expression(g, v);
        emit2(g, MB5_C_GRAPHIC, n->op, MB5_FORM(word->op));
        emit(g, count);
        return;
    }
    to = word->next->next;
    value = channel = *word->next;
    value.kind = MB5_N_FUNCTION;
    value.op = MB5_K_READ;
    value.type = value.want = '$';
    value.flags = 0;
    value.child = &channel;
    channel.next = NULL;
    if (n->op == MB5_K_SERIAL) {
        length = *to->next;
        length.next = NULL;
        channel.next = &length;
    }
    if (type_of(g, to) == '$') {
        assign(g, to, &value);
        return;
    }
    address(g, to);                              /* an array: the text and a 0 behind it */
    expression(g, &value);
    emit2(g, MB5_C_PUTAT, '$', 0);
    emit(g, -1);
}

/* LIST and others that work with the text of the program. */
static void program_command(struct gen *g, const struct mb5_node *n)
{
    const struct mb5_node *v, *from = NULL, *to = NULL, *name = NULL;
    int dash = 0;

    for (v = n->child; v; v = v->next) {
        if (v->kind == MB5_N_TARGET && dash)
            to = v;
        else if (v->kind == MB5_N_TARGET)
            from = v;
        else if (v->op == MB5_OP_SIGN + '-' && v->kind == MB5_N_WORD)
            dash = 1;
        else if (!name)
            name = v;
        else if (n->op == MB5_K_LOAD) {          /* LOAD "x",R */
            expression(g, name);
            emit2(g, MB5_C_RUN, 1, 1);
            return;
        }
    }
    if (name)
        expression(g, name);
    emit2(g, MB5_C_PROGRAM, n->op, name != NULL);
    emit(g, dash);
    emit(g, from ? text_constant(g, from->text, from->length) : -1);
    emit(g, to ? text_constant(g, to->text, to->length) : -1);
}

/* Does the text speak of this register? */
static int speaks_of(const struct mb5_node *n, char number)
{
    long i;

    for (i = 1; i + 1 < n->length; i++)
        if (upper((unsigned char)n->text[i]) == 'A' && n->text[i + 1] == number &&
            (n->text[i - 1] == '(' || n->text[i - 1] == ',' || n->text[i - 1] == ' ' ||
             n->text[i - 1] == '\t'))
            return 1;
    return 0;
}

/* The variable of a place in the frame */
static int slot_variable(struct gen *g, const struct slot_place *f)
{
    int scope = f->shared ? 0 : f->scope, i;
    struct spot *s;

    for (i = 0, s = g->spot; i < g->spots; i++, s++)     /* its text is in memory */
        if (s->kind == OWN && s->scope == scope && !f->array && f->type == '$' &&
            same_text(f->node->text, f->node->length, s->node)) {
            if (s->var < 0)
                s->var = new_var(g, NULL, '&', 0, 0);
            return s->var;
        }
    i = find_var(g, f->node, f->type, f->array, scope);
    return i >= 0 ? i : new_var(g, f->node, f->type, f->array, scope);
}

static void assem_statement(struct gen *g, const struct mb5_node *n)
{
    int main_frame = speaks_of(n, '4'), own = g->scope && speaks_of(n, '5'), i, k, var, count = 0;
    const struct slot_place *f;
    long at;

    for (i = 0; i < g->assems && g->assem[i].node != n; i++)
        ;
    if (i == g->assems) {                        /* in the direct line */
        unsupported(g, n->op);
        return;
    }
    at = g->p->size;
    emit2(g, MB5_C_ASSEM, 0, (int32_t)g->assem[i].at);
    for (k = 0; k < g->frames && !g->failed; k++) {
        f = &g->frame[k];
        if (f->scope ? !own || f->scope != g->scope : !main_frame)
            continue;
        var = slot_variable(g, f);
        emit2(g, (int32_t)f->offset, (f->scope ? MB5_IN_SUB : 0) |
                                     (f->shared ? MB5_IN_ADDRESS : 0), var);
        count++;
    }
    if (!g->failed)
        g->p->code[at + 1] = 1 + 3 * count;
}

static void command(struct gen *g, const struct mb5_node *n)
{
    const struct mb5_node *v = n->child, *record;
    int count, flags;
    long size;
    const char *form = graphic_form(n);

    if (is_event(n->op) && (is_word(v, MB5_K_ON) || is_word(v, MB5_K_OFF) ||
                            is_word(v, MB5_K_STOP))) {
        emit2(g, MB5_C_EVENT, n->op, v->op);
        return;
    }
    if (form) {
        graphic(g, n, form);
        return;
    }
    switch (n->op) {
    case MB5_K_LIBRARY:
        flags = is_word(v, MB5_K_CLOSE);
        if (flags)
            v = v->next;
        count = v && v->kind != MB5_N_EMPTY;
        if (count)
            library_name(g, v);
        emit2(g, MB5_C_GRAPHIC, n->op, MB5_FORM(flags ? MB5_K_CLOSE : -1) |
              (g->tree->dialect == MB5_AMIGABASIC ? 0 : MB5_STEP1));
        emit(g, count);
        break;
    case MB5_K_GADGET:
        gadget(g, n);
        break;
    case MB5_K_MESSAGE: case MB5_K_SERIAL:
        port_statement(g, n);
        break;
    case MB5_K_PRINT: case MB5_K_LPRINT: case MB5_K_PRINTS:
        print_statement(g, n);
        break;
    case MB5_K_WRITE:
        write_statement(g, n);
        break;
    case MB5_K_INPUT: case MB5_K_LINE:
        if (n->op == MB5_K_LINE && (v->kind == MB5_N_POINT || v->kind == MB5_N_EMPTY))
            unsupported(g, n->op);
        else
            input_statement(g, n);
        break;
    case MB5_K_OPEN:
        open_statement(g, n);
        break;
    case MB5_K_CLOSE:
        count = arguments(g, v);
        emit1(g, MB5_C_CLOSE, count);
        break;
    case MB5_K_FIELD:
        field_statement(g, n);
        break;
    case MB5_K_GET: case MB5_K_PUT:
        if (v->kind == MB5_N_POINT || v->kind == MB5_N_RECT) {
            unsupported(g, n->op);
            break;
        }
        if (v->next && g->tree->dialect != MB5_AMIGABASIC &&
            (record = record_of(g, v->next)) != NULL) {
            count = arguments(g, v);             /* GET #1, a_struct, number */
            emit2(g, MB5_C_RECORD, n->op == MB5_K_PUT, (int32_t)layout(g, record, NULL, NULL, 0));
            emit(g, count == 3);
            break;
        }
        count = arguments(g, v);
        emit2(g, MB5_C_GETPUT, n->op == MB5_K_PUT, count == 2);
        break;
    case MB5_K_KILL: case MB5_K_CHDIR: case MB5_K_FILES:
        count = arguments(g, v);
        emit2(g, MB5_C_FILECOMMAND, n->op, count);
        break;
    case MB5_K_NAME:
        expression(g, v);
        expression(g, v->next->next);
        emit2(g, MB5_C_FILECOMMAND, n->op, 2);
        break;
    case MB5_K_WIDTH:
        if (n->type == '#') {
            count = arguments(g, v);
        } else {
            emit1(g, MB5_C_INTEGER, is_word(v, MB5_K_LPRINT) ? -1 : 0);
            count = 1 + arguments(g, v->kind == MB5_N_WORD ||
                                     v->kind == MB5_N_STRING ? v->next : v);
        }
        emit1(g, MB5_C_WIDTH, count);
        break;
    case MB5_K_POKE: case MB5_K_POKEW: case MB5_K_POKEL: case MB5_K_FREE:
        arguments(g, v);
        emit1(g, MB5_C_POKE, n->op);
        break;
    case MB5_K_CLS: case MB5_K_LOCATE: case MB5_K_BEEP: case MB5_K_SLEEP:
    case MB5_K_COLOR:
        if (is_word(v, MB5_K_FOR)) {             /* SLEEP FOR seconds, also parts */
            expression(g, v->next);
            emit2(g, MB5_C_GRAPHIC, n->op, MB5_FORM(MB5_K_FOR));
            emit(g, 1);
            break;
        }
        for (; v && v->kind == MB5_N_WORD; v = v->next)
            ;
        count = arguments(g, v);
        emit2(g, MB5_C_CONSOLE, n->op, count);
        break;
    case MB5_K_VIEW:                             /* PRINT [n TO n] */
        for (count = 0; v; v = v->next)
            if (v->kind != MB5_N_WORD) {
                expression(g, v);
                count++;
            }
        emit2(g, MB5_C_CONSOLE, n->op, count);
        break;
    case MB5_K_GOTO:
        jump(g, MB5_C_JUMP, v);
        break;
    case MB5_K_GOSUB:
        jump(g, MB5_C_GOSUB, v);
        break;
    case MB5_K_RETURN:
        jump(g, MB5_C_RETURN, v);
        break;
    case MB5_K_RESTORE:
        jump(g, MB5_C_RESTORE, v);
        break;
    case MB5_K_RESUME:
        if (v && v->kind == MB5_N_WORD)
            emit1(g, MB5_C_RESUME, -2);
        else
            jump(g, MB5_C_RESUME, v && number_of(v) ? v : NULL);
        break;
    case MB5_K_ERROR:
        if (n->flags & MB5_F_WRONG)
            emit1(g, MB5_C_INTEGER, n->type);
        else
            expression(g, v);
        emit(g, MB5_C_ERROR);
        break;
    case MB5_K_END:
        emit(g, MB5_C_END);
        break;
    case MB5_K_ASSERT:
        assert_statement(g, v);
        break;
    case MB5_K_STOP:
        emit(g, MB5_C_STOP);
        break;
    case MB5_K_SYSTEM:
        emit(g, MB5_C_SYSTEM);
        break;
    case MB5_K_CONT:
        emit(g, MB5_C_CONT);
        break;
    case MB5_K_EXIT:
        if ((is_word(v, MB5_K_SUB) || is_word(v, MB5_K_FUNCTION) ||
             is_word(v, MB5_K_METHOD)) && g->scope)
            emit(g, MB5_C_ENDSUB);
        else if (is_word(v, MB5_K_FOR) || is_word(v, MB5_K_WHILE) ||
                 is_word(v, MB5_K_REPEAT) || is_word(v, MB5_K_DO))
            exit_loop(g, n, v->op);
        else
            unsupported(g, n->op);
        break;
    case MB5_K_READ:
        for (; v; v = v->next) {
            reference(g, v);
            emit(g, MB5_C_READ);
            fix(g, v);
        }
        break;
    case MB5_K_SWAP:
        reference(g, v);
        reference(g, v->next);
        v = v->next;
        emit1(g, MB5_C_SWAP, v->kind == MB5_N_NAME && !memory_spot(g, v) ? variable(g, v, 0) : -1);
        break;
    case MB5_K_LSET: case MB5_K_RSET:
        if (n->op == MB5_K_RSET)
            fix(g, v);
        reference(g, v);
        expression(g, v->next);
        if (n->op == MB5_K_LSET && (size = fixed_size(g, v)) >= 0) {
            emit1(g, MB5_C_FIXED, (int32_t)size);
            emit(g, MB5_C_ASSIGN);
            break;
        }
        emit1(g, MB5_C_LSET, n->op == MB5_K_RSET);
        break;
    case MB5_K_MID_S:
        fix(g, v);
        reference(g, v);
        count = arguments(g, v->next);
        emit1(g, MB5_C_MID, count);
        break;
    case MB5_K_ERASE:
        for (; v; v = v->next)
            emit1(g, MB5_C_ERASE, variable(g, v, 1));
        break;
    case MB5_K_CLEAR:
        if (is_word(v, MB5_K_ALLOC)) {
            emit1(g, MB5_C_POKE, n->op);
            break;
        }
        count = arguments(g, v);
        emit1(g, MB5_C_CLEAR, count);
        own_memory(g, 0, 0);
        break;
    case MB5_K_RANDOMIZE:
        /* RANDOMIZE TIMER has a form of its own in the manual: as an
         * expression it would be too large from 9:06 on */
        count = v && !v->next && v->kind == MB5_N_FUNCTION &&
                v->op == MB5_K_TIMER && !v->child ? 0 : arguments(g, v);
        emit1(g, MB5_C_RANDOMIZE, !v && g->tree->dialect != MB5_ACE ? 2
                                 : count && g->tree->dialect == MB5_ACE ? 3 : count);
        break;
    case MB5_K_OPTION:
        if (is_word(v, MB5_K_BASE) && v->next->kind == MB5_N_NUMBER)
            emit1(g, MB5_C_BASE, v->next->text[0] == '1');
        else if (v && v->length == 7 && upper((unsigned char)v->text[0]) == 'D' &&
                 /* OPTION DIALECT counts when the text is loaded, see mb5_dialect_of() */
                 g->tree->dialect != (v->next->length == 10 ? MB5_AMIGABASIC :
                                      upper((unsigned char)v->next->text[0]) == 'A' ? MB5_ACE
                                                                                   : MB5_MB5))
            unsupported(g, n->op);
        /* else switches of the compiler of ACE: there is nothing to switch here */
        break;
    case MB5_K_DEFINT: case MB5_K_DEFLNG: case MB5_K_DEFSNG: case MB5_K_DEFDBL:
    case MB5_K_DEFSTR:
        set_letters(g, n);
        break;
    case MB5_K_TRON: case MB5_K_TROFF:
        emit1(g, MB5_C_TRACE, n->op == MB5_K_TRON);
        break;
    case MB5_K_CHAIN:
        flags = 0;
        if (is_word(v, MB5_K_MERGE)) {
            flags = 2;
            v = v->next;
        }
        expression(g, v);
        count = v->next && v->next->kind != MB5_N_EMPTY &&
                v->next->kind != MB5_N_WORD;
        if (count)
            expression(g, v->next);
        for (v = v->next; v && v->kind != MB5_N_WORD; v = v->next)
            ;
        if (is_word(v, MB5_K_ALL)) {
            flags |= 1;
            v = v->next;
        }
        emit2(g, MB5_C_CHAIN, flags, count);
        v = v ? v->next : NULL;                  /* behind DELETE */
        emit(g, v ? text_constant(g, v->text, v->length) : -1);
        for (; v && v->next; v = v->next)        /* the dash, the last line */
            ;
        emit(g, v ? text_constant(g, v->text, v->length) : -1);
        break;
    case MB5_K_RUN:
        count = v != NULL;
        if (v)
            expression(g, v);
        emit2(g, MB5_C_RUN, count, v && v->next);
        break;
    case MB5_K_LIST: case MB5_K_LLIST: case MB5_K_DELETE: case MB5_K_NEW:
    case MB5_K_LOAD: case MB5_K_MERGE:
        program_command(g, n);
        break;
    case MB5_K_SAVE:
        count = v != NULL;
        if (v) {
            expression(g, v);
            v = v->next;
        }
        emit2(g, MB5_C_SAVE, v ? upper((unsigned char)v->text[0]) : 0, count);
        break;
    case MB5_K_ASSEM:
        assem_statement(g, n);
        break;
    default:
        unsupported(g, n->op);
    }
}

static void assign(struct gen *g, const struct mb5_node *to, const struct mb5_node *value)
{
    const struct spot *s = find_spot(g, to, to->kind == MB5_N_INDEX);
    long size = fixed_size(g, to);
    int result = own_result(g, to);

    if (s && s->kind != CUT && result < 0) {
        spot_address(g, s, to);
        expression(g, value);
        if (s->kind == MACHINE && s->type != '$')
            emit1(g, MB5_C_CONVERT, s->type);
        spot_op(g, MB5_C_PUTAT, s);
        return;
    }
    if (to->kind != MB5_N_NAME)
        reference(g, to);
    expression(g, value);
    if (size >= 0)
        emit1(g, MB5_C_FIXED, (int32_t)size);
    else if (s && result < 0)
        cut(g, s);
    if (to->kind != MB5_N_NAME)
        emit(g, MB5_C_ASSIGN);
    else
        emit1(g, MB5_C_STORE, result >= 0 ? result : variable(g, to, 0));
}

static void block(struct gen *g, const struct mb5_node *n)
{
    const struct spot *s;
    long next;

    for (; n && !g->failed; n = n->next) {
        switch (n->kind) {
        case MB5_N_LABEL:
            label(g, n);
            continue;
        case MB5_N_BLOCK:
            block(g, n->child);
            continue;
        case MB5_N_SUB:
            sub_statement(g, n);
            continue;
        case MB5_N_TYPE:                         /* the parser needed it */
        case MB5_N_GENERIC:
            continue;
        case MB5_N_DATA:
            data_statement(g, n);
            continue;
        case MB5_N_LOOP:
            if (n->op == MB5_K_DO)
                do_statement(g, n);
            else
                loop_statement(g, n);
            continue;
        case MB5_N_CASE:
            if (n->op == MB5_K_SELECT)
                select_statement(g, n);
            else if (n->op == MB5_K_CASE)
                case_statement(g, n);
            else
                typecase_statement(g, n);
            continue;
        }
        next = start(g, n);
        switch (n->kind) {
        case MB5_N_COMMAND:
            command(g, n);
            break;
        case MB5_N_ASSIGN:
            if (n->child->kind == MB5_N_MEMBER) {
                store_member(g, n->child, n->child->next,
                             n->op == MB5_OP_SIGN + '-' ? -1 : 1);
            } else if (n->child->kind == MB5_N_INDIRECT) {
                expression(g, n->child->child);
                expression(g, n->child->next);
                emit1(g, MB5_C_CONVERT, n->child->type);
                emit2(g, MB5_C_PUTAT, n->child->type, 0);
                emit(g, -1);
            } else if (n->op >= 0 && (s = memory_spot(g, n->child)) != NULL) {
                spot_address(g, s, n->child);
                expression(g, n->child);
                emit1(g, MB5_C_INTEGER, n->op == MB5_OP_SIGN + '-' ? -1 : 1);
                emit(g, MB5_C_ADD);
                emit1(g, MB5_C_CONVERT, s->type);
                spot_op(g, MB5_C_PUTAT, s);
            } else if (n->op >= 0) {             /* ++a */
                if (n->child->kind != MB5_N_NAME)
                    reference(g, n->child);
                expression(g, n->child);
                emit1(g, MB5_C_INTEGER, n->op == MB5_OP_SIGN + '-' ? -1 : 1);
                emit(g, MB5_C_ADD);
                if (n->child->kind != MB5_N_NAME)
                    emit(g, MB5_C_ASSIGN);
                else
                    emit1(g, MB5_C_STORE, variable(g, n->child, 0));
            } else {
                assign(g, n->child, n->child->next);
            }
            break;
        case MB5_N_CALL:
            call_statement(g, n);
            break;
        case MB5_N_IF:
            if_statement(g, n, next);
            break;
        case MB5_N_FOR:
            for_statement(g, n, next);
            continue;
        case MB5_N_ON:
            on_statement(g, n);
            break;
        case MB5_N_DECLARE:
            declare_statement(g, n);
            break;
        case MB5_N_DIM:
            dim_statement(g, n);
            break;
        case MB5_N_DEFFN:
            if (g->direct) {
                emit1(g, MB5_C_INTEGER, 12);
                emit(g, MB5_C_ERROR);
            } else {
                deffn_statement(g, n);
            }
            break;
        default:
            unsupported(g, -1);
        }
        write_back(g);
        if (!g->failed && g->p->code[next] < 0)
            patch(g, next);
    }
}

/* Does this SUB have SHARED n? */
static int shares(const struct mb5_node *body, const struct mb5_node *n)
{
    const struct mb5_node *v;

    for (; body; body = body->next) {
        for (v = body->kind == MB5_N_DIM && body->op == MB5_K_SHARED ? body->child : NULL; v;
             v = v->next)
            if (same_text(v->text, v->length, n) && !is_array(v))
                return 1;
        if (shares(body->child, n))
            return 1;
    }
    return 0;
}

/* Finds the string variables whose address the program wants: @a$, in ACE also VARPTR
 * and SADD. subs counts like new_sub(). */
static void addresses(struct gen *g, const struct mb5_node *n, const struct mb5_node *body,
                      int *subs)
{
    const struct mb5_node *v;
    struct spot *s;
    char letter[26];
    int i, old = g->scope;

    for (; n && !g->failed; n = n->next) {
        if (n->kind == MB5_N_SUB) {
            g->scope = ++*subs;
            memcpy(letter, g->letter, sizeof letter);
            addresses(g, n->child->next, n->child->next, subs);
            memcpy(g->letter, letter, sizeof letter);
            g->scope = old;
            continue;
        }
        if (n->kind == MB5_N_DEFFN)
            ++*subs;
        if (n->kind == MB5_N_COMMAND &&
            (n->op == MB5_K_DEFINT || n->op == MB5_K_DEFLNG || n->op == MB5_K_DEFSNG ||
             n->op == MB5_K_DEFDBL || n->op == MB5_K_DEFSTR))
            set_letters(g, n);
        v = n->kind == MB5_N_ADDRESS ||
            (n->kind == MB5_N_FUNCTION && g->tree->dialect == MB5_ACE &&
             (n->op == MB5_K_VARPTR || n->op == MB5_K_SADD)) ? n->child : NULL;
        if (v && v->kind == MB5_N_NAME && type_of(g, v) == '$' && !constant(g, v) &&
            !declared(g, v) && !find_native(g, v) && find_function(g, v) < 0 && !is_fn(g, v)) {
            i = find_var(g, v, '$', 0, 0);
            s = new_spot(g, v, 0, (i >= 0 && g->p->var[i].shared) || shares(body, v)
                                  ? 0 : g->scope);
            if (s && s->kind == CUT) {
                s->kind = OWN;
                s->size = s->size ? s->size : 1024;
            }
        }
        addresses(g, n->child, body, subs);
    }
}

static int uses(const struct mb5_node *n, int kind, int keyword, int word)
{
    for (; n; n = n->next)
        if ((n->kind == kind && n->op == keyword && (word < 0 || is_word(n->child, word))) ||
            uses(n->child, kind, keyword, word))
            return 1;
    return 0;
}

/* Errors as in ACE: if the program switches ON ERROR on as there, or looks at ERR
 * itself. Without that it ends with a message instead of going on with nonsense. */
static int takes_notes(const struct mb5_tree *tree)
{
    const struct mb5_node *root = tree->root;

    if (tree->dialect == MB5_AMIGABASIC)
        return 0;
    return uses(root, MB5_N_COMMAND, MB5_K_ERROR, MB5_K_ON) ||
           (tree->dialect == MB5_ACE && !uses(root, MB5_N_COMMAND, MB5_K_RESUME, -1) &&
            (uses(root, MB5_N_FUNCTION, MB5_K_ERR, -1) ||
             uses(root, MB5_N_FUNCTION, MB5_K_HANDLE, -1)));
}

/* ---------------------------------------------------- machine code --- */

static void find_assem(struct gen *g, const struct mb5_node *n)
{
    for (; n && !g->failed; n = n->next) {
        if (n->kind == MB5_N_COMMAND && n->op == MB5_K_ASSEM &&
            grow(g, &g->assem, g->assems, &g->assem_room, sizeof *g->assem))
            g->assem[g->assems++].node = n;
        find_assem(g, n->child);
    }
}

static void add_slot(struct gen *g, const struct mb5_node *n, int type, int array, int shared,
                     long *used)
{
    struct slot_place *f;
    int i;

    for (i = 0; i < g->frames; i++) {
        f = &g->frame[i];
        if (f->scope == g->scope && same_text(n->text, n->length, f->node) &&
            (f->shared || (f->type == type && f->array == array)))
            return;
    }
    if (!grow(g, &g->frame, g->frames, &g->frame_room, sizeof *f))
        return;
    f = &g->frame[g->frames++];
    f->node = n;
    f->scope = g->scope;
    f->type = type;
    f->array = array;
    f->shared = shared;
    *used += array || shared ? 4 : type == '%' ? 2 : type == '#' ? 8 : 4;
    f->offset = *used;
}

/* Is n a variable that stands in the frame? */
static int in_frame(struct gen *g, const struct mb5_node *n)
{
    int i;

    if ((n->flags & MB5_F_FN) || constant(g, n) || find_native(g, n) || declared(g, n) ||
        find_function(g, n) >= 0 || find_sub(g, n, 0) >= 0 || find_generic(g, n) || is_fn(g, n))
        return 0;
    i = find_var(g, n, type_of(g, n), n->kind == MB5_N_INDEX || is_array(n), 0);
    return i < 0 || !g->p->var[i].shared;        /* GLOBAL and others have a place of their own */
}

/* The places of variables as the compiler of ACE gives them, one after the other (measured).
 * subs counts like new_sub(). */
static void frame(struct gen *g, const struct mb5_node *n, int *subs, long *used)
{
    const struct mb5_node *v;
    const struct typed *t;
    char letter[26];
    int old = g->scope, type;
    long own;

    for (; n && !g->failed; n = n->next) {
        switch (n->kind) {
        case MB5_N_SUB:
            g->scope = ++*subs;
            own = 0;
            memcpy(letter, g->letter, sizeof letter);
            for (v = n->child->child; v; v = v->next)
                add_slot(g, v, type_of(g, v), is_array(v), 0, &own);
            frame(g, n->child->next, subs, &own);
            memcpy(g->letter, letter, sizeof letter);
            g->scope = old;
            continue;
        case MB5_N_DEFFN:
            ++*subs;
            continue;
        case MB5_N_TYPE: case MB5_N_GENERIC:
            continue;
        case MB5_N_DECLARE:
            for (v = n->op == MB5_K_STRUCT || n->op == MB5_K_CLASS ? n->child : NULL; v; v = v->next)
                add_slot(g, v, '&', 0, 0, used);
            continue;
        case MB5_N_COMMAND:
            if (n->op == MB5_K_DEFINT || n->op == MB5_K_DEFLNG || n->op == MB5_K_DEFSNG ||
                n->op == MB5_K_DEFDBL || n->op == MB5_K_DEFSTR)
                set_letters(g, n);
            break;
        case MB5_N_DIM:
            if (n->op == MB5_K_CONST || n->op == MB5_K_EXTERNAL)
                continue;
            for (v = n->child; v; v = v->next) {
                if (n->op == MB5_K_SHARED) {
                    t = find_typed(g, v, 0);
                    type = v->type ? plain_type(v, v->type) : t ? t->type : type_of(g, v);
                    add_slot(g, v, type,
                             is_array(v) || (find_var(g, v, type, 0, 0) < 0 &&
                                             find_var(g, v, type, 1, 0) >= 0), 1, used);
                } else {
                    frame(g, v->child, subs, used);
                    if (in_frame(g, v))
                        add_slot(g, v, type_of(g, v), is_array(v), 0, used);
                }
            }
            continue;
        case MB5_N_NAME: case MB5_N_INDEX:
            if (in_frame(g, n))
                add_slot(g, n, type_of(g, n), n->kind == MB5_N_INDEX, 0, used);
            break;
        }
        frame(g, n->child, subs, used);
    }
}

static int symbol_of(struct gen *g, struct mb5_machine *m, const struct mb5_node *n, int sub)
{
    char name[MB5_ASM_NAME];
    long i = 0, k;

    if (n->length + 6 > MB5_ASM_NAME) {
        error(g, MB5_E_MACHINE, n, n->text, n->length);
        return -1;
    }
    if (sub) {
        strcpy(name, "_SUB_");
        i = 5;
    } else if (n->text[0] != '_') {
        name[i++] = '_';
    }
    for (k = 0; k < n->length; k++)              /* only the names of SUBs are changed */
        name[i++] = (char)(sub ? upper((unsigned char)n->text[k]) : n->text[k]);
    name[i] = '\0';
    i = mb5_symbol_make(m, name);
    if (i < 0)
        error(g, MB5_E_MEMORY, NULL, NULL, 0);
    return (int)i;
}

/* Memory for a name that nobody defines; returns its place or -1. */
static long give_place(struct mb5_machine *m, int symbol, long size)
{
    long at;

    if (!mb5_machine_zeros(m, 0))
        return -1;
    at = m->size;
    if (!mb5_machine_zeros(m, size))
        return -1;
    m->symbol[symbol].state = MB5_SYM_PLACE;
    m->symbol[symbol].value = at;
    return at;
}

static int missing(const struct mb5_machine *m, const char *name)
{
    int k = mb5_symbol_find(m, name);

    return k >= 0 && m->symbol[k].state == MB5_SYM_UNKNOWN ? k : -1;
}

/* What the libraries of ACE have and its programs may use in ASSEM, as our own code.
 * late: object files are there; they may mean something else by some of these names. */
static void provide(struct mb5_machine *m, struct mb5_native_block *b, int late)
{
    static const struct { const char *name, *text; } routine[] = {
        {"_strcpy", "1$: move.b (a1)+,(a0)+\n bne.s 1$\n rts\n"},
        {"_strncpy", " subq.l #1,d1\n bmi.s 2$\n"
                     "1$: move.b (a1)+,(a0)+\n beq.s 2$\n subq.l #1,d1\n bpl.s 1$\n2$: rts\n"},
        {"lmulu", " movem.l d2-d3,-(sp)\n move.l 12(sp),d0\n move.l 16(sp),d1\n"
                  " move.l d0,d2\n mulu d1,d0\n move.l d2,d3\n swap d3\n mulu d1,d3\n"
                  " swap d1\n mulu d2,d1\n add.w d3,d1\n swap d1\n clr.w d1\n add.l d1,d0\n"
                  " movem.l (sp)+,d2-d3\n rts\n"}
    };
    static const struct { const char *name; long value; } number[] = {
        {"_LVOForbid", -132}, {"_LVOPermit", -138}, {"_AbsExecBase", 4}, {"_SysBase", 4}
    };
    static const char *const base[MB5_BASES] = {
        "_DOSBase", "_GfxBase", "_IntuitionBase", "_stdout"
    };
    struct mb5_asm_text text;
    unsigned i;
    int k;

    for (i = 0; i < sizeof routine / sizeof *routine && !late; i++)
        if (missing(m, routine[i].name) >= 0) {
            memset(&text, 0, sizeof text);
            text.label = routine[i].name;
            text.text = routine[i].text;
            text.length = (long)strlen(text.text);
            mb5_assemble(m, &text, 1, 0, 0);
        }
    for (i = 0; i < sizeof number / sizeof *number && late; i++)
        if ((k = missing(m, number[i].name)) >= 0) {
            m->symbol[k].state = MB5_SYM_NUMBER;
            m->symbol[k].value = number[i].value;
        }
    for (i = 0; i < MB5_BASES; i++)
        if (late == (i < 3) && (k = missing(m, base[i])) >= 0)
            b->base[i] = 1 + give_place(m, k, 4);
}

static void machine_error(struct gen *g, const struct mb5_machine *m, const char *file)
{
    struct mb5_node at;
    char text[400];

    memset(&at, 0, sizeof at);
    at.line = m->line;
    snprintf(text, sizeof text, "%.255s%s%s", file, *file ? ": " : "",
             *m->message ? m->message : "out of memory");
    error(g, MB5_E_MACHINE, m->line ? &at : NULL, text, (long)strlen(text));
}

/* ASSEM and the files become one block. */
static void machine_texts(struct gen *g, struct mb5_machine *m)
{
    const struct mb5_machine_files *files = g->tree->machine;
    struct mb5_asm_text *text = calloc((size_t)g->assems + 1, sizeof *text);
    char (*name)[16] = calloc((size_t)g->assems + 1, sizeof *name);
    int i;

    if (!text || !name)
        error(g, MB5_E_MEMORY, NULL, NULL, 0);
    for (i = 0; i < g->assems && !g->failed; i++) {
        sprintf(name[i], " A%d", i);
        text[i].text = g->assem[i].node->text;
        text[i].length = g->assem[i].node->length;
        text[i].line = (int)g->assem[i].node->line + 1;
        text[i].label = name[i];
        text[i].leave = 1;
    }
    if (g->assems && !g->failed &&
        !mb5_assemble(m, text, g->assems, files ? files->cpu : 60, files ? files->fpu : 1))
        machine_error(g, m, "");
    for (i = 0; i < g->assems && !g->failed; i++)
        g->assem[i].at = m->symbol[mb5_symbol_find(m, name[i])].value;
    free(text);
    free(name);
    for (i = 0; i < g->natives && !g->failed; i++)
        if (!g->native[i].sub || find_sub(g, g->native[i].node, 0) < 0)
            symbol_of(g, m, g->native[i].node, g->native[i].sub);
    for (i = 0; i < g->places && !g->failed; i++)
        if (g->place[i].op == MB5_K_EXTERNAL)
            symbol_of(g, m, g->place[i].node, 0);
    if (!g->failed)
        provide(m, &g->p->machine, 0);
    for (i = 0; files && i < files->files && !g->failed; i++) {
        m->line = 0;
        if (!mb5_object(m, files->file[i].data, files->file[i].size))
            machine_error(g, m, files->file[i].name);
    }
    if (!g->failed)
        provide(m, &g->p->machine, 1);
}

/* A variable whose name machine code knows lives in the block. */
static void machine_variable(struct gen *g, struct mb5_machine *m, struct place *v)
{
    int type = g->p->var[v->var].type, array = g->p->var[v->var].array, k;
    char name[MB5_ASM_NAME];
    struct spot *s;
    long at;

    if (v->op == MB5_K_EXTERNAL) {
        k = symbol_of(g, m, v->node, 0);
    } else {
        if (v->node->length + 2 > MB5_ASM_NAME || (array && type == '$'))
            return;
        sprintf(name, "%s%.*s", v->node->text[0] == '_' ? "" : "_", (int)v->node->length,
                v->node->text);
        k = mb5_symbol_find(m, name);
        if (k >= 0 && m->symbol[k].state == MB5_SYM_UNKNOWN) {
            at = give_place(m, k, type == '$' ? 4 + 1024 : type == '#' ? 8 : 4);
            if (at >= 0 && type == '$')
                mb5_machine_ref(m, at, k, 4, MB5_REF_32, 0);
        } else if (v->op != MB5_K_COMMON) {      /* GLOBAL: a label of the same name */
            return;
        }
    }
    if (k < 0 || m->symbol[k].state != MB5_SYM_PLACE)        /* the linker tells it */
        return;
    if (array) {
        if (v->op != MB5_K_EXTERNAL)
            v->at = m->symbol[k].value;
        return;
    }
    if (!grow(g, &g->spot, g->spots, &g->spot_room, sizeof *s))
        return;
    s = &g->spot[g->spots++];
    memset(s, 0, sizeof *s);
    s->node = v->node;
    s->kind = MACHINE;
    s->var = v->var;
    s->type = type;
    s->at = m->symbol[k].value;
    s->pointer = type == '$' && v->op != MB5_K_EXTERNAL;
    s->size = type == '$' ? s->pointer ? 1024 : 32767 : type == '%' ? 2 : type == '#' ? 8 : 4;
}

/* direct: the line of direct mode, or NULL. */
static void machine_code(struct gen *g, const struct mb5_node *direct)
{
    const struct mb5_machine_files *files = g->tree->machine;
    struct mb5_native_block *b = &g->p->machine;
    int i, k, subs = 0;
    struct mb5_machine m;
    const struct mb5_node *n;
    long used = 0;

    for (n = g->tree->root->child; n && n != direct; n = n->next)
        find_assem(g, n->child);
    for (i = k = 0; i < g->places; i++)
        k |= g->place[i].op == MB5_K_EXTERNAL;
    if (g->failed || (!g->assems && !g->natives && !k && (!files || !files->files)))
        return;
    memset(&m, 0, sizeof m);
    machine_texts(g, &m);
    for (i = 0; i < g->places && !g->failed; i++)
        machine_variable(g, &m, &g->place[i]);
    m.line = 0;
    *m.message = '\0';
    if (!g->failed && !mb5_link(&m))
        machine_error(g, &m, "");
    for (i = 0; i < g->natives && !g->failed; i++)
        if (!g->native[i].sub || find_sub(g, g->native[i].node, 0) < 0) {
            k = symbol_of(g, &m, g->native[i].node, g->native[i].sub);
            if (k >= 0 && m.symbol[k].state == MB5_SYM_PLACE)
                g->native[i].at = m.symbol[k].value;
        }
    if (!g->failed) {
        b->data = m.data;
        b->size = m.size;
        b->reloc = m.reloc;
        b->relocs = m.relocs;
        b->chip = m.chip;
        m.data = NULL;
        m.reloc = NULL;
        memset(g->letter, MB5_TY_SINGLE, sizeof g->letter);
        for (n = g->assems ? g->tree->root->child : NULL; n && n != direct; n = n->next)
            frame(g, n->child, &subs, &used);
        memset(g->letter, MB5_TY_SINGLE, sizeof g->letter);
    }
    mb5_machine_free(&m);
}

int mb5_generate(struct mb5_program *program, const struct mb5_tree *tree,
                 const struct mb5_node *direct,
                 const struct mb5_program *before, mb5_report report, void *ctx)
{
    const struct mb5_node *n;
    const struct mb5_var *v;
    char letter[26];
    struct gen g;
    int i;

    memset(program, 0, sizeof *program);
    memset(&g, 0, sizeof g);
    g.p = program;
    g.tree = tree;
    g.report = report;
    g.ctx = ctx;
    memset(g.letter, MB5_TY_SINGLE, sizeof g.letter);
    for (n = tree->root->child; n && n != direct; n = n->next)
        collect(&g, n->child);
    if (tree->dialect != MB5_AMIGABASIC) {
        memset(g.letter, MB5_TY_SINGLE, sizeof g.letter);
        i = 0;
        for (n = tree->root->child; n && n != direct; n = n->next)
            addresses(&g, n->child, NULL, &i);
    }
    g.handle = malloc(((size_t)program->subs + 1) * sizeof *g.handle);
    for (i = 0; g.handle && i < program->subs; i++)
        g.handle[i] = -1;
    memset(g.letter, MB5_TY_SINGLE, sizeof g.letter);
    /* ACE has no window until the program opens one */
    if (tree->dialect != MB5_ACE && !uses_pc(&g, tree->root))
        for (n = tree->root->child; n && n != direct; n = n->next)
            if (uses_window(n->child)) {
                emit2(&g, MB5_C_GRAPHIC, 0, 0);
                emit(&g, 0);
                break;
            }
    if (tree->dialect != MB5_AMIGABASIC)
        machine_code(&g, direct);
    g.notes = takes_notes(tree);
    if (g.notes)
        emit(&g, MB5_C_NOTED);
    own_memory(&g, 0, 0);
    for (n = tree->root->child; n && n != direct; n = n->next)
        block(&g, n->child);
    emit(&g, MB5_C_END);
    program->entry = program->size;
    program->own = program->vars;
    for (i = before ? before->own : 0; before && i < before->vars; i++) {
        v = &before->var[i];
        new_var(&g, NULL, v->type, v->array, v->scope);
        if (g.failed)
            break;
        program->var[i].shared = v->shared;
        program->var[i].common = v->common;
        if (v->name)
            program->var[i].name = copy(&g, v->name, (long)strlen(v->name), 0);
    }
    if (direct) {
        g.direct = 1;
        memcpy(letter, g.letter, sizeof letter);
        collect(&g, direct->child);
        memcpy(g.letter, letter, sizeof letter);
        block(&g, direct->child);
        emit(&g, MB5_C_END);
    }
    resolve(&g);
    free(g.typed);
    free(g.constant);
    free(g.record);
    free(g.method);
    free(g.handle);
    free(g.spot);
    free(g.native);
    free(g.place);
    free(g.assem);
    free(g.frame);
    free(g.label);
    free(g.fixup);
    free(g.alias);
    return !g.failed;
}

int mb5_program_files(struct mb5_program *p, char *const *file, int count)
{
    struct mb5_string *more;
    int i;

    if (count < 2)
        return 1;
    more = realloc(p->text, (size_t)(p->texts + count) * sizeof *more);
    if (!more)
        return 0;
    p->text = more;
    for (i = 1; i < count; i++) {
        more = &p->text[p->texts];
        more->refs = 1;
        more->length = (long)strlen(file[i]);
        more->s = malloc((size_t)more->length + 1);
        if (!more->s)
            return 0;
        strcpy(more->s, file[i]);
        p->texts++;
        p->files++;
    }
    return 1;
}

void mb5_program_free(struct mb5_program *p)
{
    int i;

    for (i = 0; i < p->vars; i++)
        free(p->var[i].name);
    for (i = 0; i < p->subs; i++)
        free(p->sub[i].name);
    for (i = 0; i < p->datas; i++)
        free(p->data[i].text);
    for (i = 0; i < p->texts; i++)
        free(p->text[i].s);
    free(p->code);
    free(p->var);
    free(p->sub);
    free(p->data);
    free(p->text);
    free(p->number);
    free(p->machine.data);
    free(p->machine.reloc);
    memset(p, 0, sizeof *p);
}

#define OP(name, operands) {#name, operands},
static const struct { const char *name; int operands; } ops[] = {
#include "mb5_ops.def"
};
#undef OP

long mb5_program_line(const struct mb5_program *p, long line)
{
    long pc, found = 0, here;
    int count;

    for (pc = 0; pc < p->entry; pc += count) {
        if (p->code[pc] == MB5_C_STMT) {
            here = p->code[pc + 1];
            if (MB5_LINE_FILE(here) == MB5_LINE_FILE(line) && here >= line &&
                (!found || here < found))
                found = here;
        }
        count = ops[p->code[pc++]].operands;
        if (count < 0)
            count = (int)p->code[pc] + 1;
    }
    return found;
}

void mb5_program_dump(const struct mb5_program *p,
                      int (*put)(void *ctx, const char *text, long length),
                      void *ctx)
{
    char line[64];
    long pc, i;
    int count;

    for (pc = 0; pc < p->size; ) {
        sprintf(line, "%5ld %s", pc, ops[p->code[pc]].name);
        put(ctx, line, (long)strlen(line));
        count = ops[p->code[pc++]].operands;
        if (count < 0)
            count = (int)p->code[pc] + 1;
        for (i = 0; i < count; i++) {
            sprintf(line, " %ld", (long)p->code[pc++]);
            put(ctx, line, (long)strlen(line));
        }
        put(ctx, "\n", 1);
    }
}
