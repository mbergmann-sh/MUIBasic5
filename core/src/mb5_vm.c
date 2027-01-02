/*
 * MUIBasic5 - interpreter. See mb5_vm.h.
 *
 * An operation that fails calls fail() and goes on with harmless values; the
 * main loop looks for an error behind every operation. So there is only one
 * place where errors are handled, and nothing has to be freed on the way.
 */
#include <float.h>
#include <limits.h>
#include <math.h>
#include <stddef.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include "mb5_vm.h"
#include "mb5_math.h"
#include "mb5_native.h"
#include "mb5_num.h"
#include "mb5_pre.h"
#include "mb5_using.h"

#define STACK      256
#define FRAMES_MAX 20000
#define CHANNELS   256
#define MAX_TEXT   32767
#define ZONE       14
#define MIXED      0x7FFFFFFFL   /* larger than any index: see mb5_68k.c */
#define T_REF      'r'           /* a value that points to a variable */
#define T_ARRAY    'A'           /* ... to an array */
#define T_NONE     0

struct array {
    char  type;
    int   dims;
    long  base;                  /* lowest index; MIXED: it is not the same for
                                    all dimensions, they are behind upper */
    long *upper;                 /* highest index of every dimension */
    long  count;
    char *data;
    int   foreign;               /* VIEW: data is not ours */
};

struct value {
    char type;                   /* % & ! # $, T_REF, T_ARRAY, T_NONE */
    char to;                     /* T_REF, T_ARRAY: type of the variable */
    union {
        int32_t            i;    /* % & */
        float              f;
        double             d;
        struct mb5_string *s;
        void              *p;
    } u;
};

struct slot {
    void *ref;                   /* parameter: the variable of the caller */
    int   used;                  /* has ever got a value */
    union {
        int16_t            i;
        int32_t            l;
        float              f;
        double             d;
        struct mb5_string *s;
        struct array      *a;
    } u;
};

enum frame_kind { F_GOSUB, F_SUB, F_FN };

struct frame {
    enum frame_kind kind;
    int             sub;
    int             height;      /* of the stack, F_FN */
    long            pc, stmt;
    int             event;       /* 1 + number of the trap, F_GOSUB */
    /* F_SUB */
    int             again;       /* the SUB was running already ... */
    struct slot    *saved;       /* ... with these variables */
    int             value;       /* a FUNCTION: what its statements change: */
    int32_t         channel;
    struct mb5_string *using;
    long            using_pos;
    int             using_any;
};

/* ON TIMER and others, in the order of MB5_ON_... */
struct trap {
    long target;                 /* or -1 */
    int  state;                  /* MB5_K_ON, MB5_K_STOP or MB5_K_OFF */
    int  inside;                 /* its routine is running: like STOP */
    int  waiting;
    int  jump;                   /* ON ... GOTO: it does not come back */
    long on;                     /* code of TIMER ON and so on */
};

struct field {
    struct field       *next;
    struct mb5_string **variable;
    long                offset, width;
};

struct device {
    long column;
    long width;                  /* 0: no limit */
    long zone;                   /* of the comma in PRINT */
};

struct file {
    void         *handle;
    int           mode;          /* I O A R, C: COM1: in both directions */
    int           kind;          /* S K L C: SCRN: KYBD: LPT1: COM1:, or 0 */
    struct device device;
    long          pos, size, start;
    int           back;          /* character put back, or -1 */
    long          record;        /* length */
    long          last;          /* number of the last record */
    char         *buffer;
    struct field *field;
    long          used;          /* by FIELD */
    long          at;            /* GET and PUT of structures: next byte */
};

/* Memory of ALLOC and of structures. Where addresses are larger than a LONG the
 * program gets a number instead, and only such memory can be used. */
struct block {
    struct block *next;
    void         *memory;
    uint32_t      at;
    long          size;
    int           object;        /* CLEAR ALLOC leaves it */
};

/* SADD(a$+CHR$(0)) is the address of a text that no variable has. The last
 * ones are kept, enough for all arguments of a system call. */
#define HELD 16

struct mb5_vm {
    struct mb5_hot            hot;        /* has to be the first */
    struct mb5_host           host;
    const struct mb5_program *p;
    struct block             *block;
    uint32_t                  next_at;
    uint32_t                  machine;    /* address of the machine code, or 0 */
    char                     *active;     /* SUB is running, function is defined */
    struct value              stack[STACK];
    int                       top;
    struct frame             *frame;
    int                       frames, frame_room;
    struct file              *file[CHANNELS];
    int                       fields;     /* FIELD was used */
    int                       between;    /* columns, after PTAB */
    int                       once;       /* after MB5_C_ONCE */
    int                       pc;         /* SCREEN as in QBasic was used */
    long                      room;       /* for data, of CLEAR; 0: 25000 */
    struct array            **spare;      /* see hand_over() */
    struct mb5_string       **constant;   /* texts of the program, made when
                                             they are needed */
    int                       constants;
    int                       keyword;
    long                      cont;       /* for CONT, or -1 */
    struct mb5_chain          chain;
    int                       chained;
    long                      handler;    /* ON ERROR GOTO, or -1 */
    int                       handling;
    int                       err;
    long                      err_line, err_stmt;
    int                       notes;      /* ACE, see note() */
    int                       base;       /* OPTION BASE */
    int                       data;
    uint32_t                  random;
    struct device             device[2];  /* screen and printer */
    struct mb5_string        *using;
    long                      using_pos;
    int                       using_any;
    char                      input[1024];
    long                      input_pos, input_size;
    struct trap               trap[MB5_EVENTS];
    int                       waiting;    /* one of them is */
    int                       breath;     /* see events() */
    struct mb5_string        *held[HELD]; /* texts SADD gave an address of */
    int                       holds;
    int                       thread;     /* the SUB of a task is running */
    int                       trace;      /* TRON */
    mb5_watch                 watch;
    void                     *watcher;
};

#ifdef MB5_COMPILED
/* mb5_native.h and mb5_68k.c know these places. */
#define AT(type, field, place) \
    _Static_assert(offsetof(struct type, field) == place, #type "." #field)
AT(mb5_hot, stmt, MB5_HOT_STMT);
AT(mb5_hot, error, MB5_HOT_ERROR);
AT(mb5_hot, status, MB5_HOT_STATUS);
AT(mb5_hot, channel, MB5_HOT_CHANNEL);
AT(mb5_hot, slot, MB5_HOT_SLOT);
AT(mb5_hot, code, MB5_HOT_CODE);
AT(mb5_hot, native, MB5_HOT_NATIVE);
AT(mb5_hot, signal, MB5_HOT_SIGNAL);
AT(mb5_hot, sp, MB5_HOT_SP);
AT(mb5_hot, undo, MB5_HOT_UNDO);
AT(mb5_vm, hot, 0);
AT(slot, ref, 0);
AT(slot, used, 4);
AT(slot, u, MB5_SLOT_VALUE);
AT(array, dims, 2);
AT(array, base, 6);
AT(array, upper, 10);
AT(array, data, 18);
_Static_assert(sizeof(struct slot) == MB5_SLOT_SIZE, "size of a variable");
#endif

static void fail(struct mb5_vm *vm, int number)
{
    if (!vm->hot.error)
        vm->hot.error = number;
}

/* ----------------------------------------------------------- strings --- */

#ifdef __amigaos__
/* Short texts come and go all the time: their memory is kept for the next
 * ones. The C library gives all of it back at the end. */
#define BLOCKS 9                                 /* up to 72 bytes */
static void *block[BLOCKS];

static void *new_block(size_t size)
{
    size_t k = (size - 1) >> 3;
    void *p;

    if (k >= BLOCKS)
        return malloc(size);
    p = block[k];
    if (!p)
        return malloc((k + 1) << 3);
    block[k] = *(void **)p;
    return p;
}

static void free_block(void *p, size_t size)
{
    size_t k = (size - 1) >> 3;

    if (k >= BLOCKS) {
        free(p);
        return;
    }
    *(void **)p = block[k];
    block[k] = p;
}
#else
static void *new_block(size_t size) { return malloc(size); }
static void free_block(void *p, size_t size) { (void)size; free(p); }
#endif

static struct mb5_string *new_text(struct mb5_vm *vm, const char *s, long length)
{
    struct mb5_string *t;

    if (length > MAX_TEXT) {
        fail(vm, 15);
        length = 0;
    }
    t = new_block(sizeof *t + (size_t)length + 1);
    if (!t) {
        fail(vm, 14);
        return NULL;
    }
    t->refs = 1;
    t->length = length;
    t->s = (char *)(t + 1);
    if (s)
        memcpy(t->s, s, (size_t)length);
    t->s[length] = '\0';
    return t;
}

static void drop_text(struct mb5_string *t)
{
    if (t && !--t->refs)
        free_block(t, sizeof *t + (size_t)t->length + 1);
}

/* NULL is the empty text. */
static const char *chars(const struct mb5_string *t) { return t ? t->s : ""; }
static long length_of(const struct mb5_string *t) { return t ? t->length : 0; }

/* ------------------------------------------------------------- stack --- */

static void drop(struct value *v)
{
    if (v->type == '$')
        drop_text(v->u.s);
    v->type = T_NONE;
}

static struct value *push(struct mb5_vm *vm, int type)
{
    struct value *v;

    if (vm->top >= STACK - 1) {
        fail(vm, 16);
        v = &vm->stack[STACK - 1];       /* kept free for this */
    } else {
        v = &vm->stack[vm->top++];
    }
    v->type = (char)type;
    v->u.p = NULL;
    return v;
}

/* The value stays there until the next push. */
static struct value *pop(struct mb5_vm *vm)
{
    return &vm->stack[--vm->top];
}

static void push_integer(struct mb5_vm *vm, long i) { push(vm, '%')->u.i = (int32_t)i; }
static void push_long(struct mb5_vm *vm, long i) { push(vm, '&')->u.i = (int32_t)i; }

static void push_text(struct mb5_vm *vm, const char *s, long length)
{
    struct mb5_string *t = new_text(vm, s, length);

    push(vm, '$')->u.s = t;
}

static void push_single(struct mb5_vm *vm, double d)
{
    if (!(fabs(d) <= FLT_MAX)) {
        float f = d > 0 && d < 1e39 ? (float)d : 0;

        if (!(f > 0 && f <= FLT_MAX)) {
            fail(vm, 6);
            d = 0;
        }
    }
    /* smaller numbers than the smallest normal one become 0 */
    push(vm, '!')->u.f = fabs(d) < FLT_MIN ? 0 : (float)d;
}

static void push_double(struct mb5_vm *vm, double d)
{
    if (!(fabs(d) <= DBL_MAX)) {
        fail(vm, 6);
        d = 0;
    }
    push(vm, '#')->u.d = fabs(d) < DBL_MIN ? 0 : d;
}

static void clear_stack(struct mb5_vm *vm, int height)
{
    while (vm->top > height)
        drop(pop(vm));
}

static double real(struct mb5_vm *vm, const struct value *v)
{
    switch (v->type) {
    case '%': case '&': return v->u.i;
    case '!': return v->u.f;
    case '#': return v->u.d;
    }
    fail(vm, 13);
    return 0;
}

/* To a whole number; halves go to the even one. */
static int32_t whole(struct mb5_vm *vm, const struct value *v, double max)
{
    double d, r;

    if (v->type == '%' || v->type == '&') {
        if (v->u.i <= max && v->u.i >= -max - 1)
            return v->u.i;
        fail(vm, 6);
        return 0;
    }
    d = real(vm, v);
    if (!(fabs(d) < 3e9)) {
        fail(vm, 6);
        return 0;
    }
    r = floor(d + .5);
    if (r - d == .5 && fmod(r, 2) != 0)
        r -= 1;
    if (r > max || r < -max - 1) {
        fail(vm, 6);
        return 0;
    }
    return (int32_t)r;
}

static long pop_long(struct mb5_vm *vm)
{
    struct value *v = pop(vm);
    long i = whole(vm, v, 2147483647.0);

    drop(v);
    return i;
}

static long pop_integer(struct mb5_vm *vm)
{
    struct value *v = pop(vm);
    long i = whole(vm, v, 32767.0);

    drop(v);
    return i;
}

static double pop_real(struct mb5_vm *vm)
{
    struct value *v = pop(vm);
    double d = real(vm, v);

    drop(v);
    return d;
}

/* The caller has to drop it. NULL for the empty text and after an error. */
static struct mb5_string *pop_text(struct mb5_vm *vm)
{
    struct value *v = pop(vm);

    if (v->type == '$')
        return v->u.s;
    fail(vm, 13);
    return NULL;
}

/* --------------------------------------------------------- variables --- */

static size_t size_of(int type)
{
    switch (type) {
    case '%': return sizeof(int16_t);
    case '&': return sizeof(int32_t);
    case '!': return sizeof(float);
    case '#': return sizeof(double);
    }
    return sizeof(struct mb5_string *);
}

static void *address(const struct mb5_vm *vm, int var)
{
    struct slot *s = &vm->hot.slot[var];

    return s->ref ? s->ref : (void *)&s->u;
}

static void load(struct mb5_vm *vm, int type, const void *at)
{
    struct value *v = push(vm, type);

    switch (type) {
    case '%': v->u.i = *(const int16_t *)at; break;
    case '&': v->u.i = *(const int32_t *)at; break;
    case '!': v->u.f = *(const float *)at; break;
    case '#': v->u.d = *(const double *)at; break;
    default:
        v->u.s = *(struct mb5_string *const *)at;
        if (v->u.s)
            v->u.s->refs++;
    }
}

/* Takes the variable out of the record of a file. */
static void unfield(struct mb5_vm *vm, struct mb5_string **variable)
{
    struct field **q, *f;
    int i;

    if (!vm->fields)
        return;
    for (i = 1; i < CHANNELS; i++) {
        if (!vm->file[i])
            continue;
        for (q = &vm->file[i]->field; *q; )
            if ((*q)->variable == variable) {
                f = *q;
                *q = f->next;
                free(f);
            } else {
                q = &(*q)->next;
            }
    }
}

/* Stores the value and drops it. */
static void store(struct mb5_vm *vm, int type, void *at, struct value *v)
{
    struct mb5_string *old;
    double d;

    if ((type == '$') != (v->type == '$')) {
        fail(vm, 13);
        drop(v);
        return;
    }
    switch (type) {
    case '%': {
        int32_t i = whole(vm, v, 32767.0);
        if (!vm->hot.error)
            *(int16_t *)at = (int16_t)i;
        break;
    }
    case '&': {
        int32_t i = whole(vm, v, 2147483647.0);
        if (!vm->hot.error)
            *(int32_t *)at = i;
        break;
    }
    case '!':
        if (v->type == '!') {
            *(float *)at = v->u.f;
            break;
        }
        d = real(vm, v);
        push_single(vm, d);
        v = pop(vm);
        if (!vm->hot.error)
            *(float *)at = v->u.f;
        break;
    case '#':
        *(double *)at = real(vm, v);
        break;
    default:
        old = *(struct mb5_string **)at;
        *(struct mb5_string **)at = v->u.s;
        drop_text(old);
        unfield(vm, at);
    }
    v->type = T_NONE;
}

/* A reference from the stack; NULL if it is none or points to an array. */
static void *pop_ref(struct mb5_vm *vm, int *type)
{
    struct value *v = pop(vm);

    *type = v->to;
    if (v->type == T_REF && v->u.p)
        return v->u.p;
    drop(v);
    fail(vm, 5);
    return NULL;
}

static struct mb5_string **pop_text_ref(struct mb5_vm *vm)
{
    int type;
    void *at = pop_ref(vm, &type);

    if (at && type != '$') {
        fail(vm, 13);
        return NULL;
    }
    return at;
}

/* A text for a variable AS STRING * n */
static void fixed(struct mb5_vm *vm, long length)
{
    struct mb5_string *t = pop_text(vm), *s;
    long n = length_of(t);

    if (vm->hot.error)
        return;
    s = new_text(vm, NULL, length);
    if (s && length) {
        memcpy(s->s, chars(t), (size_t)(n < length ? n : length));
        if (n < length)
            memset(s->s + n, ' ', (size_t)(length - n));
    }
    drop_text(t);
    push(vm, '$')->u.s = s;
}

/* ------------------------------------------------------------ arrays --- */

static void free_array(struct mb5_vm *vm, struct array *a)
{
    long i;

    if (!a)
        return;
    if (a->type == '$')
        for (i = 0; i < a->count; i++) {
            unfield(vm, (struct mb5_string **)a->data + i);
            drop_text(((struct mb5_string **)a->data)[i]);
        }
    free(a->upper);
    if (!a->foreign)
        free(a->data);
    free(a);
}

static long lowest(const struct array *a, int dimension)
{
    return a->base == MIXED ? a->upper[a->dims + dimension] : a->base;
}

/* lower may be NULL: OPTION BASE. view: where its data is, or NULL */
static struct array *new_array(struct mb5_vm *vm, int type, int dims,
                               const long *upper, const long *lower, void *view)
{
    struct array *a = calloc(1, sizeof *a);
    size_t size = size_of(type);
    int i;

    if (!a) {
        fail(vm, 7);
        return NULL;
    }
    a->type = (char)type;
    a->dims = dims;
    a->base = vm->base;
    a->count = 1;
    a->upper = malloc((size_t)dims * 2 * sizeof *upper);
    for (i = 0; a->upper && lower && i < dims; i++) {
        a->upper[dims + i] = lower[i];
        a->base = !i || lower[i] == a->base ? lower[i] : MIXED;
    }
    for (i = 0; a->upper && i < dims; i++) {
        long low = lowest(a, i);

        a->upper[i] = upper ? upper[i] : 10;
        if (a->upper[i] < low)
            fail(vm, a->upper[i] < 0 && !lower ? 5 : 9);
        else if (a->upper[i] - low + 1 > (LONG_MAX >> 4) / a->count)
            fail(vm, 7);
        else
            a->count *= a->upper[i] - low + 1;
    }
    a->foreign = view != NULL;
    if (a->upper && !vm->hot.error)
        a->data = view ? view : calloc((size_t)a->count, size);
    if (!a->data) {
        fail(vm, 7);
        a->count = 0;
        free_array(vm, a);
        return NULL;
    }
    return a;
}

/* Takes the indexes from the stack. An array nobody has dimensioned gets 10
 * as the highest index. */
static void *element(struct mb5_vm *vm, int var, int count)
{
    struct array **at = address(vm, var), *a;
    long index = 0, i[STACK], low;
    int k;

    for (k = count - 1; k >= 0; k--)
        i[k] = pop_long(vm);
    if (!*at && !vm->hot.error)
        *at = new_array(vm, vm->p->var[var].type, count, NULL, NULL, NULL);
    a = *at;
    if (!a || vm->hot.error)
        return NULL;
    if (a->dims != count) {
        fail(vm, 9);
        return NULL;
    }
    for (k = count - 1; k >= 0; k--) {           /* the first one runs fastest */
        low = lowest(a, k);
        if (i[k] < low || i[k] > a->upper[k]) {
            fail(vm, i[k] < 0 && low >= 0 && a->base != MIXED ? 5 : 9);
            return NULL;
        }
        index = index * (a->upper[k] - low + 1) + i[k] - low;
    }
    return a->data + (size_t)index * size_of(a->type);
}

/* with_lower: lowest and highest index of every dimension */
static void dim(struct mb5_vm *vm, int var, int count, int with_lower)
{
    struct array **at = address(vm, var);
    long upper[STACK], lower[STACK];
    int k;

    for (k = count - 1; k >= 0; k--) {
        upper[k] = pop_long(vm);
        if (!with_lower)
            continue;
        lower[k] = vm->base;
        if (vm->stack[vm->top - 1].type == T_NONE)
            pop(vm);
        else
            lower[k] = pop_long(vm);
    }
    if (vm->hot.error)
        return;
    k = vm->once;
    vm->once = 0;
    if (*at && k == 2) {
        free_array(vm, *at);
        *at = NULL;
    }
    if (*at && !k)
        fail(vm, 10);
    else if (!*at)
        *at = new_array(vm, vm->p->var[var].type, count, upper, with_lower ? lower : NULL,
                        NULL);
}

static unsigned char *memory_at(const struct mb5_vm *vm, uint32_t at, long size);

/* DIM a(n) ADDRESS x; it may be somewhere else the next time. */
static void view(struct mb5_vm *vm, int var, int count)
{
    struct array **at = address(vm, var);
    uint32_t place = (uint32_t)pop_long(vm);
    long upper[STACK];
    void *p = NULL;
    int k;

    for (k = count - 1; k >= 0; k--)
        upper[k] = pop_long(vm);
    if (vm->hot.error)
        return;
    if (*at && !(*at)->foreign) {
        fail(vm, 10);
        return;
    }
    if (place && !(place & 1))
        p = memory_at(vm, place, 2);
    if (!p) {
        fail(vm, 5);
        return;
    }
    free_array(vm, *at);
    *at = new_array(vm, vm->p->var[var].type, count, upper, NULL, p);
}

static int any_array(const struct mb5_vm *vm)
{
    int i;

    for (i = 0; i < vm->p->vars; i++)
        if (vm->p->var[i].array && ((!vm->hot.slot[i].ref && vm->hot.slot[i].u.a) ||
                                    (vm->spare && vm->spare[i])))
            return 1;
    return 0;
}

static void erase(struct mb5_vm *vm, int var)
{
    struct array **at = address(vm, var);

    if (!*at)
        fail(vm, 38);
    free_array(vm, *at);
    *at = NULL;
}

static void bound(struct mb5_vm *vm, int upper, int var, int count)
{
    struct array *a = *(struct array **)address(vm, var);
    long n = count ? pop_integer(vm) : 1;

    if (!a)
        fail(vm, 38);
    else if (n < 1 || n > a->dims)
        fail(vm, 9);
    else if (upper & 2)
        n = a->dims + 1 - n;
    if (vm->hot.error)
        push_integer(vm, 0);
    else
        push_integer(vm, upper & 1 ? a->upper[n - 1] : lowest(a, (int)n - 1));
}

/* -------------------------------------------------------- arithmetic --- */

/* Type both operands are converted to. LONG and SINGLE meet in DOUBLE. */
static int common_type(int a, int b)
{
    if (a == '#' || b == '#' || (a == '&' && b == '!') || (a == '!' && b == '&'))
        return '#';
    return a == '!' || b == '!' ? '!' : a == '&' || b == '&' ? '&' : '%';
}

static void add_text(struct mb5_vm *vm)
{
    struct mb5_string *b = pop_text(vm), *a = pop_text(vm), *t;
    long la = length_of(a), lb = length_of(b);

    t = new_text(vm, NULL, la + lb);
    if (t && t->length) {
        memcpy(t->s, chars(a), (size_t)la);
        memcpy(t->s + la, chars(b), (size_t)lb);
    }
    drop_text(a);
    drop_text(b);
    push(vm, '$')->u.s = t;
}

static void push_whole(struct mb5_vm *vm, int type, int64_t r)
{
    /* too large: the result takes the next larger type */
    if (type == '%' && r >= -32768 && r <= 32767)
        push_integer(vm, (long)r);
    else if (type == '%')
        push_single(vm, (double)r);
    else if (r >= -2147483647 - 1 && r <= 2147483647)
        push_long(vm, (long)r);
    else
        push_double(vm, (double)r);
}

static double power(struct mb5_vm *vm, double a, double b)
{
    if (!a && b < 0) {
        fail(vm, 11);
        return 0;
    }
    if (a < 0 && b != floor(b)) {
        fail(vm, 5);
        return 0;
    }
    return mb5_pow(a, b);
}

static void calculate(struct mb5_vm *vm, int op)
{
    struct value *b = &vm->stack[vm->top - 1], *a = b - 1;
    int type;
    double x, y, r = 0;
    int64_t i, k;

    if (op == MB5_C_ADD && a->type == '$' && b->type == '$') {
        add_text(vm);
        return;
    }
    x = real(vm, a);
    y = real(vm, b);
    if (vm->hot.error) {
        clear_stack(vm, vm->top - 2);
        push_integer(vm, 0);
        return;
    }
    type = common_type(a->type, b->type);
    i = a->u.i;
    k = b->u.i;
    vm->top -= 2;
    if ((type == '%' || type == '&') && op <= MB5_C_MUL) {
        push_whole(vm, type, op == MB5_C_ADD ? i + k : op == MB5_C_SUB ? i - k
                                                                       : i * k);
        return;
    }
    switch (op) {
    case MB5_C_ADD: r = x + y; break;
    case MB5_C_SUB: r = x - y; break;
    case MB5_C_MUL: r = x * y; break;
    case MB5_C_DIV:
        if (y)
            r = x / y;
        else
            fail(vm, 11);
        break;
    case MB5_C_POWER: r = power(vm, x, y); break;
    }
    if (type == '#' || type == '&')
        push_double(vm, r);
    else
        push_single(vm, r);
}

static void negate(struct mb5_vm *vm)
{
    struct value *v = &vm->stack[vm->top - 1];

    switch (v->type) {
    case '%': case '&': {
        int type = v->type;
        int64_t i = v->u.i;
        vm->top--;
        push_whole(vm, type, -i);
        break;
    }
    case '!': v->u.f = 0 - v->u.f; break;        /* there is no -0 */
    case '#': v->u.d = 0 - v->u.d; break;
    default: fail(vm, 13);
    }
}

static void int_divide(struct mb5_vm *vm)
{
    struct value *b = &vm->stack[vm->top - 1], *a = b - 1;
    int type = a->type == '%' && b->type == '%' ? '%' : '&';
    int64_t k = whole(vm, b, 2147483647.0), i = whole(vm, a, 2147483647.0);

    clear_stack(vm, vm->top - 2);
    if (!k && !vm->hot.error)
        fail(vm, 11);
    push_whole(vm, type, k ? i / k : 0);
}

static void modulo(struct mb5_vm *vm)
{
    long b = pop_integer(vm), a = pop_integer(vm);

    if (!b && !vm->hot.error)
        fail(vm, 11);
    push_integer(vm, b ? a % b : 0);
}

static void wide_modulo(struct mb5_vm *vm)
{
    struct value *b = &vm->stack[vm->top - 1], *a = b - 1;
    int type = a->type == '%' && b->type == '%' ? '%' : '&';
    int64_t k = whole(vm, b, 2147483647.0), i = whole(vm, a, 2147483647.0);

    clear_stack(vm, vm->top - 2);
    if (!k && !vm->hot.error)
        fail(vm, 11);
    push_whole(vm, type, k ? i % k : 0);
}

static void logic(struct mb5_vm *vm, int op)
{
    struct value *b = &vm->stack[vm->top - 1], *a = b - 1;
    int small = a->type == '%' && b->type == '%';
    int32_t x = whole(vm, a, 2147483647.0), y = whole(vm, b, 2147483647.0), r = 0;

    clear_stack(vm, vm->top - 2);
    switch (op) {
    case MB5_C_AND: r = x & y; break;
    case MB5_C_OR:  r = x | y; break;
    case MB5_C_XOR: r = x ^ y; break;
    case MB5_C_EQV: r = ~(x ^ y); break;
    case MB5_C_IMP: r = ~x | y; break;
    }
    push(vm, small ? '%' : '&')->u.i = r;
}

static void compare(struct mb5_vm *vm, int op)
{
    struct value *b = &vm->stack[vm->top - 1], *a = b - 1;
    int c = 0;

    if (a->type == '$' && b->type == '$') {
        long la = length_of(a->u.s), lb = length_of(b->u.s);
        c = memcmp(chars(a->u.s), chars(b->u.s), (size_t)(la < lb ? la : lb));
        if (!c)
            c = (la > lb) - (la < lb);
    } else {
        double x = real(vm, a), y = real(vm, b);
        c = (x > y) - (x < y);
    }
    clear_stack(vm, vm->top - 2);
    switch (op) {
    case MB5_C_EQ: c = c == 0; break;
    case MB5_C_NE: c = c != 0; break;
    case MB5_C_LT: c = c < 0; break;
    case MB5_C_GT: c = c > 0; break;
    case MB5_C_LE: c = c <= 0; break;
    default:       c = c >= 0;
    }
    push_integer(vm, -c);
}

static void convert(struct mb5_vm *vm, int type)
{
    struct value *v = &vm->stack[vm->top - 1];
    struct slot s;

    if (v->type == type)
        return;
    memset(&s, 0, sizeof s);
    vm->top--;
    if ((type == '$') != (v->type == '$')) {
        fail(vm, 13);
        drop(v);
        load(vm, type, &s.u);
        return;
    }
    store(vm, type, &s.u, v);
    load(vm, type, &s.u);
}

/* ------------------------------------------------------------- files --- */

static struct file *file_at(struct mb5_vm *vm, long channel)
{
    if (channel < 1 || channel >= CHANNELS || !vm->file[channel]) {
        fail(vm, 52);
        return NULL;
    }
    return vm->file[channel];
}

static int close_file(struct mb5_vm *vm, int channel)
{
    struct file *f = vm->file[channel];
    struct field *e;
    int error;

    if (!f)
        return 0;
    vm->file[channel] = NULL;
    while ((e = f->field) != NULL) {             /* they become empty */
        f->field = e->next;
        drop_text(*e->variable);
        *e->variable = NULL;
        free(e);
    }
    error = f->handle ? vm->host.close(vm->host.ctx, f->handle) : 0;
    free(f->buffer);
    free(f);
    return error;
}

static void close_all(struct mb5_vm *vm)
{
    int i;

    for (i = 1; i < CHANNELS; i++)
        close_file(vm, i);
}

/* SCRN:, KYBD:, LPT1:, COM1: as S, K, L, C; 0 for a file. */
static int device_kind(const char *name)
{
    static const char *const known[] = {"SCRN:", "KYBD:", "LPT1:", "COM1:"};
    int i, k;

    for (i = 0; i < 4; i++) {
        for (k = 0; k < 5 && (name[k] >= 'a' && name[k] <= 'z' ? name[k] - 32 : name[k]) ==
                    known[i][k]; k++)
            ;
        if (k == 5)
            return known[i][0];
    }
    return 0;
}

static void open_file(struct mb5_vm *vm, const struct mb5_string *name,
                      int mode, long channel, long record)
{
    struct file *f;
    int error = 0, kind = device_kind(chars(name));

    if (vm->hot.error)
        return;
    if (channel < 0 || channel >= CHANNELS)
        fail(vm, 5);
    else if (!channel)
        fail(vm, 52);
    else if (vm->file[channel])
        fail(vm, 55);
    else if (!length_of(name))
        fail(vm, 53);
    else if (record < 1 || record > MAX_TEXT)
        fail(vm, 5);
    else if (kind == 'S' ? mode != 'O' : kind == 'K' ? mode != 'I'
             : kind == 'C' ? mode == 'A' : kind == 'L' && mode == 'I')
        fail(vm, 54);                            /* measured, but not LPT1: */
    if (kind)
        mode = kind == 'K' ? 'I' : kind == 'C' ? 'C' : 'O';
    if (vm->hot.error)
        return;
    f = calloc(1, sizeof *f);
    if (f && mode == 'R')
        f->buffer = calloc(1, (size_t)record);
    if (!f || (mode == 'R' && !f->buffer)) {
        free(f);
        fail(vm, 7);
        return;
    }
    f->handle = kind && kind != 'C' ? NULL
              : vm->host.open(vm->host.ctx, name->s, mode, &error);
    if (!f->handle && (!kind || kind == 'C')) {
        free(f->buffer);
        free(f);
        fail(vm, error ? error : 53);
        return;
    }
    f->mode = mode;
    f->kind = kind;
    f->device.zone = ZONE;
    f->record = record;
    f->back = -1;
    f->size = kind ? 0 : vm->host.size(vm->host.ctx, f->handle);
    f->pos = f->start = mode == 'A' ? f->size : 0;
    vm->file[channel] = f;
}

/* Next character of a file open for input, -1 at the end. */
static int get_char(struct mb5_vm *vm, struct file *f)
{
    char c;
    int back = f->back;

    if (back >= 0) {
        f->back = -1;
        f->pos++;
        return back;
    }
    if (f->kind == 'K')
        return vm->host.key(vm->host.ctx, 1);
    if (vm->host.read(vm->host.ctx, f->handle, &c, 1) != 1)
        return -1;
    f->pos++;
    return (unsigned char)c;
}

static void unget_char(struct file *f, int c)
{
    if (c >= 0) {
        f->back = c;
        f->pos--;
    }
}

/* KYBD: and COM1: is there something to read? */
static int ready(struct mb5_vm *vm, struct file *f)
{
    if (f->kind == 'K' && f->back < 0)
        unget_char(f, vm->host.key(vm->host.ctx, 0));
    return f->back >= 0 || (f->kind == 'C' && vm->host.size(vm->host.ctx, f->handle) > 0);
}

static int at_eof(const struct file *f)
{
    return f->mode == 'R' ? f->last * f->record >= f->size && f->last
                          : f->mode != 'I' || f->pos >= f->size;
}

static void field(struct mb5_vm *vm, int first)
{
    struct mb5_string **variable = pop_text_ref(vm);
    long width = pop_integer(vm);
    struct file *f = file_at(vm, vm->hot.channel);
    struct field *e, **q;
    struct value v;

    if (vm->hot.error)
        return;
    if (f->mode != 'R') {
        fail(vm, f->kind == 'C' ? 50 : 54);      /* measured */
        return;
    }
    if (first)
        f->used = 0;
    if (width < 0 || f->used + width > f->record) {
        fail(vm, 50);
        return;
    }
    v.type = '$';
    v.u.s = new_text(vm, f->buffer + f->used, width);
    e = malloc(sizeof *e);
    if (!e || vm->hot.error) {
        free(e);
        drop(&v);
        fail(vm, 7);
        return;
    }
    store(vm, '$', variable, &v);
    vm->fields = 1;
    e->variable = variable;
    e->offset = f->used;
    e->width = width;
    e->next = NULL;
    for (q = &f->field; *q; q = &(*q)->next)
        ;
    *q = e;
    f->used += width;
}

/* The fields of a file get their texts from the record. */
static void refresh(struct mb5_vm *vm, struct file *f)
{
    struct field *e;
    struct mb5_string *t;

    for (e = f->field; e; e = e->next) {
        t = new_text(vm, f->buffer + e->offset, e->width);
        if (!t)
            return;
        drop_text(*e->variable);
        *e->variable = t;
    }
}

static void get_put(struct mb5_vm *vm, int put, int with_number)
{
    long number = with_number ? pop_long(vm) : 0;
    struct file *f = file_at(vm, pop_integer(vm));

    if (vm->hot.error)
        return;
    if (f->mode != 'R') {
        fail(vm, 54);
        return;
    }
    if (!with_number)
        number = f->last + 1;
    if (number < 1) {
        fail(vm, number < 0 ? 5 : 63);
        return;
    }
    if (number - 1 > LONG_MAX / f->record - 1) {
        fail(vm, 63);
        return;
    }
    f->last = number;
    f->device.column = 0;
    if (put) {
        /* a gap in front of the record is filled */
        static const char zero[64];
        long gap = (number - 1) * f->record - f->size, part;

        vm->host.seek(vm->host.ctx, f->handle, gap > 0 ? f->size
                                               : (number - 1) * f->record);
        for (; gap > 0; gap -= part) {
            part = gap < (long)sizeof zero ? gap : (long)sizeof zero;
            if (!vm->host.put(vm->host.ctx, f->handle, zero, part))
                fail(vm, 61);
        }
        if (!vm->host.put(vm->host.ctx, f->handle, f->buffer, f->record))
            fail(vm, 61);
        if (number * f->record > f->size)
            f->size = number * f->record;
        return;
    }
    /* behind the end the record stays as it is */
    if ((number - 1) * f->record < f->size) {
        vm->host.seek(vm->host.ctx, f->handle, (number - 1) * f->record);
        if (vm->host.read(vm->host.ctx, f->handle, f->buffer, f->record) < 0)
            fail(vm, 57);
    }
    f->device.column = f->record;                /* PRINT # finds no room */
    refresh(vm, f);
}

/* LSET, RSET and MID$=: the variable keeps its length. */
static void overwrite(struct mb5_vm *vm, struct mb5_string **at, long from,
                      const char *s, long length)
{
    struct mb5_string *t;
    struct field *e;
    int i;

    if (vm->hot.error || !*at)
        return;
    t = new_text(vm, (*at)->s, (*at)->length);
    if (!t)
        return;
    memcpy(t->s + from, s, (size_t)length);
    drop_text(*at);
    *at = t;
    for (i = 1; i < CHANNELS; i++)
        if (vm->file[i])
            for (e = vm->file[i]->field; e; e = e->next)
                if (e->variable == at)
                    memcpy(vm->file[i]->buffer + e->offset, t->s, (size_t)e->width);
}

static void lset(struct mb5_vm *vm, int right)
{
    struct mb5_string *s = pop_text(vm), **at = pop_text_ref(vm), *t;
    long width = at ? length_of(*at) : 0, length = length_of(s);

    if (length > width)
        length = width;
    t = vm->hot.error ? NULL : new_text(vm, NULL, width);
    if (t) {
        memset(t->s, ' ', (size_t)width);
        memcpy(t->s + (right ? width - length : 0), chars(s), (size_t)length);
        overwrite(vm, at, 0, t->s, width);
    }
    drop_text(t);
    drop_text(s);
}

static void mid_assign(struct mb5_vm *vm, int count)
{
    struct mb5_string *s = pop_text(vm), **at;
    long length = count == 3 ? pop_integer(vm) : MAX_TEXT;
    long from = pop_integer(vm), room;

    at = pop_text_ref(vm);
    room = at ? length_of(*at) - from + 1 : 0;
    if (!vm->hot.error && (from < 1 || length < 0))
        fail(vm, 5);
    if (length > length_of(s))
        length = length_of(s);
    if (length > room)
        length = room;
    if (!vm->hot.error && length > 0)
        overwrite(vm, at, from - 1, chars(s), length);
    drop_text(s);
}

/* ------------------------------------------------------------ output --- */

static struct device *device(struct mb5_vm *vm)
{
    struct file *f = vm->hot.channel > 0 ? vm->file[vm->hot.channel] : NULL;

    return f && f->kind != 'S' && f->kind != 'L' ? &f->device
         : &vm->device[f ? f->kind == 'L' : vm->hot.channel < 0];
}

static int out(void *ctx, const char *s, long length)
{
    struct mb5_vm *vm = ctx;
    struct file *f;
    long *col = &device(vm)->column, i, room;

    if (vm->hot.error || length <= 0)
        return !vm->hot.error;
    /* On the screen a long text goes on in the next line. Not measured: files. */
    while (!vm->hot.channel && device(vm)->width) {
        room = device(vm)->width - *col;
        for (i = 0; i < length && i <= room && (unsigned char)s[i] >= 32; i++)
            ;
        if (i <= room || (unsigned char)*s < 32) /* the column may be beyond it */
            break;
        if (room > 0) {                          /* fits: no deeper than this */
            if (!out(vm, s, room))
                return 0;
            s += room;
            length -= room;
        }
        if (!out(vm, "\n", 1))
            return 0;
    }
    if (vm->hot.channel > 0 && (f = vm->file[vm->hot.channel]) != NULL &&
        (f->kind == 'S' || f->kind == 'L')) {    /* like PRINT and LPRINT */
        long channel = vm->hot.channel;

        vm->hot.channel = f->kind == 'S' ? 0 : -1;
        out(vm, s, length);
        vm->hot.channel = channel;
        return !vm->hot.error;
    }
    if (vm->hot.channel <= 0) {
        if (!vm->host.write(vm->host.ctx, vm->hot.channel < 0, s, length))
            fail(vm, 57);
    } else if (!(f = file_at(vm, vm->hot.channel))) {
        return 0;
    } else if (f->mode == 'I') {
        fail(vm, 54);
        return 0;
    } else if (f->mode == 'R') {                 /* into the record */
        if (f->device.column + length > f->record) {
            fail(vm, 50);
            return 0;
        }
        memcpy(f->buffer + f->device.column, s, (size_t)length);
        f->device.column += length;
        return 1;
    } else {
        if (!vm->host.put(vm->host.ctx, f->handle, s, length))
            fail(vm, 61);
        f->pos += length;
        if (f->pos > f->size)
            f->size = f->pos;
    }
    for (i = 0; i < length; i++)                 /* others do not count */
        *col = s[i] == '\n' || s[i] == '\r' ? 0
             : (unsigned char)s[i] >= 32 || (vm->pc && !vm->hot.channel && s[i] != 7 &&
               !(s[i] >= 9 && s[i] < 14) && s[i] < 28) ? *col + 1
             : vm->hot.channel || (s[i] != '\t' && s[i] != '\b') ? *col
             : s[i] == '\t' ? (*col | 7) + 1 : *col - (*col > 0);
    return !vm->hot.error;
}

static void blanks(struct mb5_vm *vm, long count)
{
    static const char blank[] = "                ";
    struct mb5_arg to[MB5_ARGS];

    if (vm->between && !vm->hot.channel && count > 0) {
        /* goes on at a whole column (measured) */
        vm->between = 0;
        memset(to, 0, sizeof to);
        to[0].n = vm->device[0].column += count;
        vm->host.graphic(vm->host.ctx, MB5_K_PTAB, 1, to, 1);
        return;
    }

    for (; count > 0 && !vm->hot.error; count -= 16)
        out(vm, blank, count < 16 ? count : 16);
}

/* Digits without the blanks of PRINT. */
static long number_text(struct mb5_vm *vm, const struct value *v, char *text)
{
    if (v->type == '!') {
        uint32_t bits;
        memcpy(&bits, &v->u.f, sizeof bits);
        mb5_num_single(bits, text);
    } else if (v->type == '#') {
        uint64_t bits;
        memcpy(&bits, &v->u.d, sizeof bits);
        mb5_num_double(bits, text);
    } else if (v->type == '%' || v->type == '&') {
        uint32_t i = (uint32_t)v->u.i;
        int n, k = 0;
        if (v->u.i < 0) {
            text[k++] = '-';
            i = 0 - i;
        }
        for (n = k + mb5_num_whole_digits(i, text + k); k < n; k++)
            text[k] += '0';
        text[k] = '\0';
    } else {
        fail(vm, 13);
        text[0] = '\0';
    }
    return (long)strlen(text);
}

/* A value that does not fit into the line starts a new one. */
static void make_room(struct mb5_vm *vm, long length)
{
    const struct device *d = device(vm);

    if (d->width && d->column && d->column + length > d->width)
        out(vm, "\n", 1);
}

static void comma(struct mb5_vm *vm)
{
    const struct device *d = device(vm);
    long to = d->column - d->column % d->zone + d->zone;

    if (d->width && to + d->zone > d->width)
        out(vm, "\n", 1);
    else
        blanks(vm, to - d->column);
}

static void spc(struct mb5_vm *vm)
{
    const struct device *d = device(vm);
    long width = d->width ? d->width : 255, to = d->column + pop_integer(vm);

    if (to > width) {
        out(vm, "\n", 1);
        to %= width;
    }
    blanks(vm, to - d->column);
}

static void set_width(struct mb5_vm *vm, int count)
{
    long zone = ZONE, width = 255, size[2];
    int given = 0, i;
    struct device *d;
    struct value *v;

    if (count > 2) {
        v = pop(vm);
        given |= (v->type != T_NONE) << 1;
        if (v->type != T_NONE)
            zone = whole(vm, v, 32767);
        drop(v);
    }
    if (count > 1) {
        v = pop(vm);
        given |= v->type != T_NONE;
        if (v->type != T_NONE)
            width = whole(vm, v, 32767);
        drop(v);
    }
    vm->hot.channel = (int)pop_integer(vm);
    if (vm->hot.channel > 0)
        file_at(vm, vm->hot.channel);
    if (vm->pc && !vm->hot.channel && !vm->hot.error) {      /* columns, lines */
        size[0] = given & 1 ? width : -1;
        size[1] = given & 2 ? zone : -1;
        i = vm->host.console(vm->host.ctx, MB5_K_WIDTH, size, 2);
        if (i)
            fail(vm, i);
        vm->device[0].column = i ? vm->device[0].column : 0;
        vm->device[0].width = !i && given & 1 ? width : vm->device[0].width;
        return;
    }
    if (zone < 1 || width < 1 || width > 255)
        fail(vm, 5);
    if (!vm->hot.error) {
        d = device(vm);
        d->zone = zone;
        d->width = width == 255 ? 0 : width;
    }
    vm->hot.channel = 0;
}

static void print(struct mb5_vm *vm)
{
    struct value *v = pop(vm);
    char text[MB5_NUM_MAX + 2];
    long length;

    if (v->type == '$') {
        make_room(vm, length_of(v->u.s));
        out(vm, chars(v->u.s), length_of(v->u.s));
    } else {
        length = number_text(vm, v, text + 1);
        text[0] = ' ';
        text[length + 1] = ' ';
        make_room(vm, length + 1 + (text[1] != '-'));
        if (text[1] == '-')
            out(vm, text + 1, length + 1);
        else
            out(vm, text, length + 2);
    }
    drop(v);
}

static void write_value(struct mb5_vm *vm, int comma)
{
    struct value *v = pop(vm);
    char text[MB5_NUM_MAX];
    long length;

    if (comma)
        out(vm, ",", 1);
    if (v->type == '$') {
        out(vm, "\"", 1);
        out(vm, chars(v->u.s), length_of(v->u.s));
        out(vm, "\"", 1);
    } else {
        length = number_text(vm, v, text);
        out(vm, text, length);
    }
    drop(v);
}

static void tab(struct mb5_vm *vm)
{
    long to = pop_integer(vm), *col = &device(vm)->column;

    if (to < 1)
        to = 1;
    if (*col > to - 1)
        out(vm, "\n", 1);
    blanks(vm, to - 1 - *col);
}

static void print_using(struct mb5_vm *vm)
{
    struct value *v = pop(vm);
    const char *f = chars(vm->using);
    long length = length_of(vm->using);
    int kind = mb5_using_next(f, length, &vm->using_pos, out, vm);

    if (!kind && vm->using_any) {                /* once more from the start */
        vm->using_pos = 0;
        kind = mb5_using_next(f, length, &vm->using_pos, out, vm);
    }
    vm->using_any = 1;
    if (kind <= 0)
        fail(vm, 5);
    else if ((kind == '$') != (v->type == '$'))
        fail(vm, 13);
    else if (kind == '$')
        mb5_using_text(f, length, &vm->using_pos, chars(v->u.s),
                       length_of(v->u.s), out, vm);
    else
        mb5_using_number(f, length, &vm->using_pos, real(vm, v),
                         v->type == '#', out, vm);
    drop(v);
}

/* ------------------------------------------------------------- input --- */

static int is_blank(int c) { return c == ' ' || c == '\t'; }

/* Reads a number. With all set nothing but blanks may follow. Returns 0 if
 * that is not so or the number is too large. */
static int read_number(const char *s, long length, int all, double *d)
{
    uint64_t bits;
    long used;
    int negative = 0;

    *d = 0;
    while (length && is_blank(*s))
        s++, length--;
    if (length && (*s == '-' || *s == '+')) {
        negative = *s == '-';
        s++, length--;
    }
    while (length && is_blank(*s))
        s++, length--;
    used = length ? mb5_num_value(s, length, &bits) : 0;
    if (used < 0)
        return 0;
    if (used)
        memcpy(d, &bits, sizeof *d);
    if (negative)
        *d = 0 - *d;
    for (; all && used < length; used++)
        if (!is_blank(s[used]))
            return 0;
    return 1;
}

/* Gives text to a variable of any type. Returns 0 if it is no number. */
static int assign_text(struct mb5_vm *vm, int type, void *at, const char *s,
                       long length)
{
    struct value v;

    v.type = type == '$' ? '$' : '#';
    if (type == '$')
        v.u.s = new_text(vm, s, length);
    else if (!read_number(s, length, 1, &v.u.d))
        return 0;
    store(vm, type, at, &v);
    return 1;
}

static void read_data(struct mb5_vm *vm)
{
    const struct mb5_data *d;
    int type;
    void *at = pop_ref(vm, &type);

    if (!at)
        return;
    if (vm->data >= vm->p->datas) {
        fail(vm, 4);
        return;
    }
    d = &vm->p->data[vm->data];
    if ((d->quoted && type != '$') ||
        !assign_text(vm, type, at, d->text, d->length))
        fail(vm, 2);
    else if (!vm->hot.error)
        vm->data++;
}

static void input_line(struct mb5_vm *vm, int flags, int whole_line)
{
    struct mb5_string *prompt = flags & 4 ? pop_text(vm) : NULL;

    (void)whole_line;
    out(vm, chars(prompt), length_of(prompt));
    drop_text(prompt);
    if (flags & 1)
        out(vm, "? ", 2);
    vm->input_pos = 0;
    vm->input_size = vm->host.read_line(vm->host.ctx, vm->input, sizeof vm->input);
    if (vm->input_size < 0) {
        vm->input_size = 0;
        fail(vm, 62);
    }
    if (!(flags & 2))
        vm->device[0].column = 0;
}

/* RANDOMIZE alone asks like the original. Not measured: what it does with an
 * answer that is no number. */
static long ask_seed(struct mb5_vm *vm)
{
    static const char question[] = "Random Number Seed (-32768 to 32767)? ";
    double d;

    vm->hot.channel = 0;
    while (!vm->hot.error) {
        out(vm, question, sizeof question - 1);
        input_line(vm, 0, 1);
        if (!vm->hot.error && read_number(vm->input, vm->input_size, 1, &d) &&
            d >= -32768 && d <= 32767)
            return (long)floor(d + 0.5);
    }
    return 0;
}

/* One value of the line: up to a comma, or text in quotes. */
static void input_item(struct mb5_vm *vm, int last, long again, int whole_line)
{
    int type;
    void *at = pop_ref(vm, &type);
    const char *s = vm->input;
    long from = vm->input_pos, to, end = vm->input_size;
    int good;

    if (!at)
        return;
    if (whole_line) {
        if (type != '$')
            fail(vm, 13);
        else
            assign_text(vm, type, at, s, end);
        return;
    }
    while (from < end && is_blank(s[from]))
        from++;
    good = vm->input_pos <= end;
    if (from < end && s[from] == '"' && type == '$') {
        for (to = ++from; to < end && s[to] != '"'; to++)
            ;
        vm->input_pos = to + 1;
        while (vm->input_pos < end && is_blank(s[vm->input_pos]))
            vm->input_pos++;
        good = good && (vm->input_pos >= end || s[vm->input_pos] == ',');
    } else {
        for (to = from; to < end && s[to] != ','; to++)
            ;
        vm->input_pos = to;
        while (to > from && is_blank(s[to - 1]))
            to--;
    }
    if (good)
        good = assign_text(vm, type, at, s + from, to - from);
    if (last && vm->input_pos < end)
        good = 0;
    vm->input_pos++;
    if (!good && !vm->hot.error) {
        vm->hot.channel = 0;
        out(vm, "?Redo from start\n", 17);
        vm->hot.pc = again;
    }
}

static void file_item(struct mb5_vm *vm, int whole_line)
{
    int type, c, quoted = 0;
    void *at = pop_ref(vm, &type);
    struct file *f = file_at(vm, vm->hot.channel);
    char *s = vm->input;
    long n = 0;
    struct mb5_string *t;
    struct value v;

    if (vm->hot.error)
        return;
    if (f->mode != 'I' && f->kind != 'C') {
        fail(vm, 54);
        return;
    }
    if (whole_line && type != '$') {
        fail(vm, 13);
        return;
    }
    c = get_char(vm, f);
    if (c < 0) {
        fail(vm, 62);
        return;
    }
    t = new_text(vm, NULL, type == '$' ? MAX_TEXT : 255);
    if (!t)
        return;
    s = t->s;
    if (!whole_line) {
        while (is_blank(c))
            c = get_char(vm, f);
        if (c == '"' && type == '$') {
            quoted = 1;
            c = get_char(vm, f);
        }
    }
    while (c >= 0) {
        if (f->kind && c == '\r')                /* the key Return */
            c = '\n';
        if (quoted ? c == '"'
                   : c == '\n' || (!whole_line && c == ',') ||
                     (type != '$' && is_blank(c)))
            break;
        if (c != '\r' || quoted) {
            if (n < t->length)
                s[n++] = (char)c;
        }
        c = get_char(vm, f);
    }
    while (!quoted && !whole_line && n && is_blank(s[n - 1]))
        n--;
    if (quoted || (type != '$' && is_blank(c))) {
        /* up to the separator behind it */
        do
            c = get_char(vm, f);
        while (is_blank(c));
        if (c != ',' && c != '\n')
            unget_char(f, c);
    }
    if (type == '$') {
        v.type = '$';
        v.u.s = new_text(vm, s, n);
    } else {
        v.type = '#';
        if (!read_number(s, n, 1, &v.u.d))
            fail(vm, 13);
    }
    drop_text(t);
    store(vm, type, at, &v);
}

/* --------------------------------------------------------- functions --- */

static void push_cut(struct mb5_vm *vm, struct mb5_string *s, long from, long length)
{
    long size = length_of(s);

    if (from > size)
        from = size;
    if (length > size - from)
        length = size - from;
    push_text(vm, chars(s) + from, length);
    drop_text(s);
}

static void push_based(struct mb5_vm *vm, int shift)
{
    struct value *v = pop(vm);
    uint32_t n = (uint32_t)whole(vm, v, 2147483647.0);
    char text[32];
    int i = sizeof text;

    if (v->type == '%')
        n &= 0xFFFF;
    drop(v);
    do {
        text[--i] = "0123456789ABCDEF"[n & ((1U << shift) - 1)];
        n >>= shift;
    } while (n);
    push_text(vm, text + i, (long)sizeof text - i);
}

/* SIN and others: DOUBLE gives DOUBLE, the others SINGLE. */
/* Returns the number of an error, or 0. */
static int math_function(int keyword, int is_double, double *d)
{
    /* measured limits: 8192 pi and 2^27, for TAN half of that */
    if (keyword == MB5_K_SIN || keyword == MB5_K_COS || keyword == MB5_K_TAN) {
        double limit = is_double ? 134217728.0 : 25735.927;

        if (fabs(*d) >= (keyword == MB5_K_TAN ? limit / 2 : limit))
            return 5;
    }
    if (!is_double) {
        enum mb5_quick quick =
            keyword == MB5_K_SIN ? MB5_QUICK_SIN : keyword == MB5_K_COS ? MB5_QUICK_COS
          : keyword == MB5_K_TAN ? MB5_QUICK_TAN : keyword == MB5_K_ATN ? MB5_QUICK_ATN
          : keyword == MB5_K_EXP ? MB5_QUICK_EXP : keyword == MB5_K_LOG ? MB5_QUICK_LOG
                                                 : MB5_QUICK_SQRT;
        double r;

        if ((*d > 0 || quick < MB5_QUICK_LOG) && mb5_quick(quick, *d, &r)) {
            *d = r;
            return 0;
        }
    }
    switch (keyword) {
    case MB5_K_SIN: *d = mb5_sin(*d); break;
    case MB5_K_COS: *d = mb5_cos(*d); break;
    case MB5_K_TAN: *d = mb5_tan(*d); break;
    case MB5_K_ATN: *d = mb5_atn(*d); break;
    case MB5_K_EXP: *d = mb5_exp(*d); break;
    case MB5_K_LOG:
        if (*d <= 0)
            return 5;
        *d = mb5_log(*d);
        break;
    default:
        if (*d < 0)
            return 5;
        *d = mb5_sqrt(*d);
    }
    return 0;
}

static void mathematics(struct mb5_vm *vm, int keyword)
{
    int type = vm->stack[vm->top - 1].type;
    double d = pop_real(vm);
    int error = math_function(keyword, type == '#', &d);

    if (error) {
        fail(vm, error);
        d = 0;
    }
    if (type == '#')
        push_double(vm, d);
    else
        push_single(vm, d);
}

/* ABS, INT, FIX: the type stays. */
static void same_type(struct mb5_vm *vm, int keyword)
{
    struct value *v = &vm->stack[vm->top - 1];
    double d;

    if (v->type == '%' || v->type == '&') {
        if (keyword == MB5_K_ABS && v->u.i < 0)
            negate(vm);
        return;
    }
    d = real(vm, v);
    if (keyword == MB5_K_ABS)
        d = fabs(d);
    else
        d = keyword == MB5_K_FIX && d < 0 ? 0 - floor(-d) : floor(d);
    if (v->type == '!')
        v->u.f = (float)d;
    else if (v->type == '#')
        v->u.d = d;
}

/* The bytes of a number as on the Amiga, highest first. */
static void make_bytes(struct mb5_vm *vm, int keyword)
{
    int type = keyword == MB5_K_MKI_S ? '%' : keyword == MB5_K_MKL_S ? '&'
             : keyword == MB5_K_MKS_S ? '!' : '#';
    int size = (int)size_of(type), i;
    struct value *v;
    uint64_t bits = 0;
    char text[8];

    convert(vm, type);
    v = pop(vm);
    if (type == '#') {
        memcpy(&bits, &v->u.d, sizeof bits);
    } else if (type == '!') {
        uint32_t b;
        memcpy(&b, &v->u.f, sizeof b);
        bits = b;
    } else {
        bits = (uint32_t)v->u.i;
    }
    for (i = size - 1; i >= 0; i--, bits >>= 8)
        text[i] = (char)(bits & 0xFF);
    push_text(vm, text, size);
}

static void from_bytes(struct mb5_vm *vm, int keyword)
{
    int type = keyword == MB5_K_CVI ? '%' : keyword == MB5_K_CVL ? '&'
             : keyword == MB5_K_CVS ? '!' : '#';
    int size = (int)size_of(type), i;
    struct mb5_string *s = pop_text(vm);
    struct value *v;
    uint64_t bits = 0;

    if (length_of(s) < size)
        fail(vm, 5);
    else
        for (i = 0; i < size; i++)
            bits = bits << 8 | (unsigned char)s->s[i];
    drop_text(s);
    v = push(vm, type);
    if (type == '#') {
        memcpy(&v->u.d, &bits, sizeof bits);
    } else if (type == '!') {
        uint32_t b = (uint32_t)bits;
        memcpy(&v->u.f, &b, sizeof b);
    } else {
        v->u.i = type == '%' ? (int32_t)(int16_t)(uint16_t)bits
                             : (int32_t)(uint32_t)bits;
    }
}

static void instr(struct mb5_vm *vm, int count)
{
    struct mb5_string *b, *a;
    long from = 1, i, at = 0;

    b = pop_text(vm);
    a = pop_text(vm);
    if (count == 3)
        from = pop_integer(vm);
    if (from < 1)
        fail(vm, 5);
    else
        for (i = from - 1; i + length_of(b) <= length_of(a) &&
                           i < length_of(a); i++)
            if (!memcmp(chars(a) + i, chars(b), (size_t)length_of(b))) {
                at = i + 1;
                break;
            }
    drop_text(a);
    drop_text(b);
    push_integer(vm, at);
}

/* The last place that is not behind from. */
static void rinstr(struct mb5_vm *vm, int count)
{
    struct mb5_string *b = pop_text(vm), *a = pop_text(vm);
    long i = length_of(a) - length_of(b) + 1, from = count == 3 ? pop_long(vm) : i;

    if (from < i)
        i = from;
    if (!length_of(b))
        i = 0;
    while (i > 0 && memcmp(chars(a) + i - 1, chars(b), (size_t)length_of(b)))
        i--;
    drop_text(a);
    drop_text(b);
    push_integer(vm, i > 0 ? i : 0);
}

/* LPAD$, RPAD$, REPEAT$ and REVERSE$ */
static void fill_text(struct mb5_vm *vm, int keyword)
{
    int pads = keyword == MB5_K_LPAD_S || keyword == MB5_K_RPAD_S;
    struct mb5_string *with = pads ? pop_text(vm) : NULL, *s, *to;
    long n = keyword == MB5_K_REVERSE_S ? 1 : pop_integer(vm), length, i, more = 0;

    s = pop_text(vm);
    length = length_of(s);
    if (pads) {
        more = length_of(with) && n > length ? n - length : 0;
        n = 1;
    }
    to = new_text(vm, NULL, n > 0 ? length * n + more : 0);
    if (to && pads) {
        memset(to->s, more ? chars(with)[0] : ' ', (size_t)to->length);
        memcpy(to->s + (keyword == MB5_K_LPAD_S ? more : 0), chars(s), (size_t)length);
    } else if (to) {
        for (i = 0; i < to->length; i++)
            to->s[i] = chars(s)[keyword == MB5_K_REVERSE_S ? length - 1 - i : i % length];
    }
    drop_text(s);
    drop_text(with);
    push(vm, '$')->u.s = to;
}

static void replace(struct mb5_vm *vm)
{
    struct mb5_string *by = pop_text(vm), *what = pop_text(vm), *s = pop_text(vm), *to = NULL;
    long i, n, length = length_of(what);
    int pass;

    for (pass = 0; pass < 2; pass++) {           /* counts, then copies */
        for (i = n = 0; i < length_of(s); )
            if (length && i + length <= length_of(s) &&
                !memcmp(chars(s) + i, chars(what), (size_t)length)) {
                if (pass)
                    memcpy(to->s + n, chars(by), (size_t)length_of(by));
                n += length_of(by);
                i += length;
            } else {
                if (pass)
                    to->s[n] = chars(s)[i];
                n++;
                i++;
            }
        if (!pass && (!(to = new_text(vm, NULL, n)) || vm->hot.error))
            break;
    }
    drop_text(by);
    drop_text(what);
    drop_text(s);
    push(vm, '$')->u.s = to;
}

/* FMT$: writes to to, if it is not NULL, and returns the length. */
static long formatted(struct mb5_vm *vm, const struct mb5_string *f, struct value *v,
                      int count, char *to)
{
    const char *s = chars(f), *end = s + length_of(f), *at, *text;
    long n = 0, width, most, length, gap;
    int left, zero, sign;
    char number[16], c;
    uint32_t u;

    while (s < end) {
        at = s;
        if (*s++ != '%') {
            if (to)
                to[n] = *at;
            n++;
            continue;
        }
        left = zero = sign = 0;
        width = 0;
        most = -1;
        if (s < end && *s == '-')
            left = *s++;
        if (s < end && *s == '0')
            zero = *s++;
        for (; s < end && *s >= '0' && *s <= '9' && width < 10000; s++)
            width = width * 10 + *s - '0';
        if (s < end && *s == '.')
            for (s++, most = 0; s < end && *s >= '0' && *s <= '9' && most < 10000; s++)
                most = most * 10 + *s - '0';
        if (s < end && *s == 'l')
            s++;
        c = s < end ? *s++ : 0;
        if (c == '%') {
            text = "%";
            length = 1;
        } else if (!c || !strchr("duxsc", c)) {  /* stays as it is */
            text = at;
            length = s - at;
            width = 0;
        } else if (!count) {
            fail(vm, 5);
            return 0;
        } else if (c == 's') {
            if (v->type != '$') {
                fail(vm, 13);
                return 0;
            }
            text = chars(v->u.s);
            length = length_of(v->u.s);
            if (most >= 0 && most < length)
                length = most;
            zero = 0;
            v++;
            count--;
        } else {
            u = (uint32_t)whole(vm, v++, 2147483647.0);
            count--;
            length = 0;
            sign = c == 'd' && u >> 31;
            if (sign)
                u = 0 - u;
            if (c == 'c')
                number[sizeof number - ++length] = (char)u;
            else
                do {
                    number[sizeof number - ++length] =
                        "0123456789ABCDEF"[u % (c == 'x' ? 16 : 10)];
                    u /= c == 'x' ? 16 : 10;
                } while (u);
            if (sign && !zero)
                number[sizeof number - ++length] = '-';
            text = number + sizeof number - length;
            sign = sign && zero;
        }
        gap = width > length + sign ? width - length - sign : 0;
        if (to) {
            if (sign)
                to[n] = '-';
            if (!left)
                memset(to + n + sign, zero ? '0' : ' ', (size_t)gap);
            memcpy(to + n + sign + (left ? 0 : gap), text, (size_t)length);
            if (left)
                memset(to + n + sign + length, ' ', (size_t)gap);
        }
        n += sign + gap + length;
    }
    return n;
}

static void format(struct mb5_vm *vm, int count)
{
    struct value *v = vm->stack + vm->top - count;
    struct mb5_string *to = NULL;
    long n = 0;

    if (v->type != '$')
        fail(vm, 13);
    else
        n = formatted(vm, v->u.s, v + 1, count - 1, NULL);
    to = new_text(vm, NULL, vm->hot.error ? 0 : n);
    if (to && !vm->hot.error)
        formatted(vm, v->u.s, v + 1, count - 1, to->s);
    clear_stack(vm, vm->top - count);
    push(vm, '$')->u.s = to;
}

static void two_digits(char *s, int n)
{
    s[0] = (char)('0' + n / 10 % 10);
    s[1] = (char)('0' + n % 10);
}

static void date_time(struct mb5_vm *vm, int date)
{
    char text[] = "00-00-0000";
    int year, month, day;
    long t = (long)vm->host.clock(vm->host.ctx, &year, &month, &day);

    if (date) {
        two_digits(text, month);
        two_digits(text + 3, day);
        two_digits(text + 6, year / 100);
        two_digits(text + 8, year);
        push_text(vm, text, 10);
        return;
    }
    text[2] = text[5] = ':';
    two_digits(text, (int)(t / 3600));
    two_digits(text + 3, (int)(t / 60 % 60));
    two_digits(text + 6, (int)(t % 60));
    push_text(vm, text, 8);
}

/* The same numbers as the original; found by comparing what it prints: 24 bits,
 * next = last * 214013 + 2531011. RANDOMIZE sets the lower 16 bits only. */
static void next_random(struct mb5_vm *vm, int count)
{
    struct value v;
    double d = 1;
    uint32_t n;

    if (count) {
        v = *pop(vm);
        d = real(vm, &v);
    }
    if (d < 0) {
        n = (uint32_t)whole(vm, &v, 32767.0);
        if (!vm->hot.error)
            vm->random = (n & 0xFF) << 16 | (n & 0xFFFF);
    }
    if (d != 0 && !vm->hot.error)
        vm->random = (vm->random * 214013U + 2531011U) & 0xFFFFFF;
    push_double(vm, vm->random / 16777216.0);
}

#ifdef MB5_COMPILED
static int not_normal(double d)
{
    return d && !(fabs(d) <= DBL_MAX && fabs(d) >= DBL_MIN);
}

int mb5_vm_math(int32_t keyword, double *d)
{
    switch (keyword & 0xFFFF) {
    case MB5_K_INT: *d = floor(*d); return 0;
    case MB5_K_FIX: *d = *d < 0 ? 0 - floor(-*d) : floor(*d); return 0;
    case MB5_K_SGN: *d = (*d > 0) - (*d < 0); return 0;
    }
    return math_function(keyword & 0xFFFF, keyword >> 16 != 0, d) ||
           not_normal(*d);
}

int mb5_vm_power(double *two)
{
    if ((!two[0] && two[1] < 0) || (two[0] < 0 && two[1] != floor(two[1])))
        return 1;
    two[0] = mb5_pow(two[0], two[1]);
    return not_normal(two[0]);
}

void mb5_vm_random(struct mb5_vm *vm, double *d)
{
    if (!vm->hot.undo)
        vm->hot.undo = (int32_t)vm->random + 1;
    vm->random = (vm->random * 214013U + 2531011U) & 0xFFFFFF;
    *d = vm->random * (1 / 16777216.0);
}

void mb5_vm_not_random(struct mb5_vm *vm)
{
    if (vm->hot.undo)
        vm->random = (uint32_t)vm->hot.undo - 1;
    vm->hot.undo = 0;
}
#endif

static void input_text(struct mb5_vm *vm, int count)
{
    long channel = count == 2 ? pop_integer(vm) : 0, n = pop_integer(vm), i;
    struct file *f = count == 2 ? file_at(vm, channel) : NULL;
    struct mb5_string *t;
    int c;

    if (n < 1)
        fail(vm, 5);
    if (f && f->mode != 'I' && f->kind != 'C')
        fail(vm, 54);
    t = vm->hot.error ? NULL : new_text(vm, NULL, n);
    for (i = 0; t && i < n; i++) {
        c = f ? get_char(vm, f) : vm->host.key(vm->host.ctx, 1);
        if (c < 0) {
            fail(vm, 62);
            break;
        }
        t->s[i] = (char)(c > 255 ? 0 : c);
    }
    push(vm, '$')->u.s = t;
}

/* ------------------------------------------------------------ memory --- */

/* Addresses are LONG. On a computer with larger ones (only the tests run
 * there) these commands are not available. */
static int no_addresses(struct mb5_vm *vm, int keyword)
{
    if (sizeof(void *) <= 4)
        return 0;
    vm->hot.status = MB5_VM_UNSUPPORTED;
    vm->keyword = keyword;
    return 1;
}

/* NULL after an error: words and long words need an even address. */
static volatile void *pop_address(struct mb5_vm *vm, int odd)
{
    long at = pop_long(vm);

    if (!odd && (at & 1))
        fail(vm, 5);
    return vm->hot.error ? NULL : (volatile void *)(uintptr_t)(uint32_t)at;
}

/* ALLOC; 0 without memory */
static uint32_t allocate(struct mb5_vm *vm, long size, int kind, int object)
{
    struct block *b = calloc(1, sizeof *b);

    if (b && !(b->memory = vm->host.allocate(vm->host.ctx, size, kind))) {
        free(b);
        b = NULL;
    }
    if (!b)
        return 0;
    b->size = size;
    b->object = object;
    b->at = (uint32_t)(uintptr_t)b->memory;
    if (sizeof(void *) > 4) {
        b->at = vm->next_at + 0x10000;
        vm->next_at = (b->at + (uint32_t)size + 15) & ~(uint32_t)15;
    }
    b->next = vm->block;
    vm->block = b;
    return b->at;
}

/* Frees the block at this address; objects < 0: all, 0: all of ALLOC. */
static int release(struct mb5_vm *vm, uint32_t at, int objects)
{
    struct block **p = &vm->block, *b;
    int found = 0;

    while ((b = *p) != NULL)
        if (objects < 0 || (!b->object && (!objects || b->at == at))) {
            *p = b->next;
            vm->host.release(vm->host.ctx, b->memory);
            free(b);
            found = 1;
        } else {
            p = &b->next;
        }
    return found;
}

/* size bytes there, or NULL: only this memory is known. */
static unsigned char *memory_at(const struct mb5_vm *vm, uint32_t at, long size)
{
    const struct block *b;

    if (sizeof(void *) <= 4)
        return (unsigned char *)(uintptr_t)at;
    for (b = vm->block; b; b = b->next)
        if (at >= b->at && (long)(at - b->at) <= b->size - size)
            return (unsigned char *)b->memory + (at - b->at);
    return NULL;
}

static uint32_t get_bytes(const unsigned char *p, int count)
{
    uint32_t n = 0;

    if (sizeof(void *) <= 4 && !((uintptr_t)p & 1)) {
        if (count == 2)
            return *(const volatile uint16_t *)p;
        if (count == 4)
            return *(const volatile uint32_t *)p;
    }
    while (count--)
        n = n << 8 | *p++;
    return n;
}

static void set_bytes(unsigned char *p, int count, uint32_t n)
{
    if (sizeof(void *) <= 4 && !((uintptr_t)p & 1) && count > 1) {
        if (count == 2)
            *(volatile uint16_t *)p = (uint16_t)n;
        else
            *(volatile uint32_t *)p = n;
        return;
    }
    for (; count--; n >>= 8)
        p[count] = (unsigned char)n;
}

/* A member of a structure, or what *%a means (size -1). The address 0 is a
 * pointer that points nowhere: error 5. */
static unsigned char *member(struct mb5_vm *vm, uint32_t base, long offset, long size,
                             int bytes)
{
    unsigned char *p = NULL;

    if (!vm->hot.error && (base || size < 0))
        p = memory_at(vm, base + (uint32_t)offset, bytes);
    if (!p && (size >= 0 || sizeof(void *) > 4))
        fail(vm, 5);
    return p;
}

static int bytes_of(int type)
{
    return type == '%' ? 2 : type == '&' || type == '!' ? 4 : type == '#' ? 8 : 1;
}

static long text_length(struct mb5_vm *vm, uint32_t at, long size)
{
    const unsigned char *p;
    long n;

    for (n = 0; n < size && (p = memory_at(vm, at + (uint32_t)n, 1)) != NULL && *p; n++)
        ;
    return n;
}

static void fetch(struct mb5_vm *vm, int type, long offset, long size)
{
    uint32_t base = (uint32_t)pop_long(vm), bits;
    uint64_t wide;
    unsigned char *p = member(vm, base, offset, size, type == 'o' ? 0 : bytes_of(type));
    float f;
    double d;

    if (vm->hot.error) {
        if (type == '$')
            push_text(vm, "", 0);
        else
            push_integer(vm, 0);
        return;
    }
    switch (type) {
    case 'o': push_long(vm, (int32_t)(base + (uint32_t)offset)); break;
    case 'b': push_integer(vm, *p); break;
    case '%': push_integer(vm, (int16_t)get_bytes(p, 2)); break;
    case '&': push_long(vm, (int32_t)get_bytes(p, 4)); break;
    case '!':
        bits = get_bytes(p, 4);
        memcpy(&f, &bits, sizeof f);
        push(vm, '!')->u.f = f;
        break;
    case '#':
        wide = (uint64_t)get_bytes(p, 4) << 32 | get_bytes(p + 4, 4);
        memcpy(&d, &wide, sizeof d);
        push(vm, '#')->u.d = d;
        break;
    default:
        push_text(vm, (const char *)p, text_length(vm, base + (uint32_t)offset, size));
    }
}

static void put_at(struct mb5_vm *vm, int type, long offset, long size)
{
    struct mb5_string *s = NULL;
    uint32_t bits = 0;
    uint64_t wide = 0;
    float f;
    double d;
    long n = 0;
    unsigned char *p;

    if (type == '$') {
        s = pop_text(vm);
        n = length_of(s) < size || size < 0 ? length_of(s) : size - 1;
    } else if (type == '!') {
        f = pop(vm)->u.f;                        /* CONVERT was there */
        memcpy(&bits, &f, sizeof f);
    } else if (type == '#') {
        d = pop(vm)->u.d;
        memcpy(&wide, &d, sizeof d);
    } else {
        n = pop_long(vm);
        if (type == 'b' && (n < -128 || n > 255))
            fail(vm, 6);
        bits = (uint32_t)n;
    }
    p = member(vm, (uint32_t)pop_long(vm), offset, size,
               type == '$' ? (int)n + 1 : bytes_of(type));
    if (!vm->hot.error && type == '$') {
        memcpy(p, chars(s), (size_t)n);
        p[n] = 0;
    } else if (!vm->hot.error && type == '#') {
        set_bytes(p, 4, (uint32_t)(wide >> 32));
        set_bytes(p + 4, 4, (uint32_t)wide);
    } else if (!vm->hot.error) {
        set_bytes(p, bytes_of(type), bits);
    }
    drop_text(s);
}

/* Element of an array in a structure */
static void place(struct mb5_vm *vm, long offset, long size, long count)
{
    long i = pop_long(vm);
    uint32_t base = (uint32_t)pop_long(vm);

    if (!vm->hot.error && !base)
        fail(vm, 5);
    if (i < 0 || (count && i >= count))
        fail(vm, 9);
    push_long(vm, (int32_t)(base + (uint32_t)(offset + i * size)));
}

static void object(struct mb5_vm *vm, long size)
{
    long at = pop_long(vm);

    if (!at && !(at = (long)allocate(vm, size, 7, 1)))
        fail(vm, 7);
    push_long(vm, at);
}

/* GET and PUT of ACE: a structure is the record. */
static void record(struct mb5_vm *vm, int put, long size, int with_number)
{
    long number = with_number ? pop_long(vm) : 0;
    uint32_t at = (uint32_t)pop_long(vm);
    struct file *f = file_at(vm, pop_integer(vm));
    unsigned char *p = member(vm, at, 0, size, (int)size);
    long n;

    if (vm->hot.error)
        return;
    if (f->mode != 'R') {
        fail(vm, 54);
        return;
    }
    if (with_number && (number < 1 || number > LONG_MAX / size)) {
        fail(vm, 63);
        return;
    }
    if (with_number)
        f->at = (number - 1) * size;
    if (put) {
        static const char zero[64];

        vm->host.seek(vm->host.ctx, f->handle, f->at < f->size ? f->at : f->size);
        for (; f->size < f->at; f->size += n) {
            n = f->at - f->size < (long)sizeof zero ? f->at - f->size : (long)sizeof zero;
            if (!vm->host.put(vm->host.ctx, f->handle, zero, n)) {
                fail(vm, 61);
                return;
            }
        }
        if (!vm->host.put(vm->host.ctx, f->handle, (const char *)p, size)) {
            fail(vm, 61);
            return;
        }
        f->at += size;
        if (f->at > f->size)
            f->size = f->at;
    } else if (f->at < f->size) {                /* else it stays as it is */
        vm->host.seek(vm->host.ctx, f->handle, f->at);
        n = vm->host.read(vm->host.ctx, f->handle, (char *)p, size);
        if (n < 0)
            fail(vm, 57);
        else
            f->at += n;
    }
}

static void peek(struct mb5_vm *vm, int keyword)
{
    volatile void *at;
    int32_t n = 0;
    long size = keyword == MB5_K_PEEK ? 1 : keyword == MB5_K_PEEKW ? 2 : 4;
    const unsigned char *p;

    if (sizeof(void *) > 4 && vm->block) {
        p = memory_at(vm, (uint32_t)pop_long(vm), size);
        if (!p)
            fail(vm, 5);
        n = p ? (int32_t)get_bytes(p, (int)size) : 0;
        if (size == 4)
            push_long(vm, n);
        else
            push_integer(vm, size == 2 ? (int16_t)n : n);
        return;
    }
    if (no_addresses(vm, keyword)) {
        drop(pop(vm));
        push_integer(vm, 0);
        return;
    }
    at = pop_address(vm, keyword == MB5_K_PEEK);
    /* address 0 is fine, NULL means an error only together with hot.error */
    if (!vm->hot.error)
        n = keyword == MB5_K_PEEK ? *(volatile uint8_t *)at
          : keyword == MB5_K_PEEKW ? *(volatile int16_t *)at
          : *(volatile int32_t *)at;
    if (keyword == MB5_K_PEEKL)
        push_long(vm, n);
    else
        push_integer(vm, n);
}

static void poke(struct mb5_vm *vm, int keyword)
{
    volatile void *at;
    long n;
    unsigned char *p;
    int size = keyword == MB5_K_POKE ? 1 : keyword == MB5_K_POKEW ? 2 : 4;

    if (keyword == MB5_K_CLEAR) {                /* CLEAR ALLOC */
        release(vm, 0, 0);
        return;
    }
    if (keyword == MB5_K_FREE) {
        n = pop_long(vm);
        if (!vm->hot.error && n && !release(vm, (uint32_t)n, 1))
            fail(vm, 5);
        return;
    }
    if (!(sizeof(void *) > 4 && vm->block) && no_addresses(vm, keyword)) {
        clear_stack(vm, vm->top - 2);
        return;
    }
    n = pop_long(vm);
    at = pop_address(vm, keyword == MB5_K_POKE);
    if (keyword == MB5_K_POKE && (n < 0 || n > 255))
        fail(vm, 5);                             /* measured, see pokes.bas */
    if (keyword == MB5_K_POKEW && (n < -65536 || n > 65535))
        fail(vm, 6);
    if (vm->hot.error)
        return;
    if (sizeof(void *) > 4) {
        if ((p = memory_at(vm, (uint32_t)(uintptr_t)at, size)) != NULL)
            set_bytes(p, size, (uint32_t)n);
        else
            fail(vm, 5);
    } else if (keyword == MB5_K_POKE)
        *(volatile uint8_t *)at = (uint8_t)n;
    else if (keyword == MB5_K_POKEW)
        *(volatile uint16_t *)at = (uint16_t)n;
    else
        *(volatile uint32_t *)at = (uint32_t)n;
}

/* On a PC: an element of an array that is in memory of ALLOC. 0 if this is none. */
static uint32_t known_address(const struct mb5_vm *vm, const struct value *v)
{
    const struct array *a = v->type == T_ARRAY && v->u.p ? *(struct array **)v->u.p : NULL;
    const char *p = a ? a->data : v->type == T_REF ? (const char *)v->u.p : NULL;
    const struct block *b;

    for (b = sizeof(void *) > 4 && p ? vm->block : NULL; b; b = b->next)
        if (p >= (const char *)b->memory && p < (const char *)b->memory + b->size)
            return b->at + (uint32_t)(p - (const char *)b->memory);
    return 0;
}

static void address_of(struct mb5_vm *vm, int keyword)
{
    const void *at = NULL;
    struct mb5_string *s;
    uint32_t known = known_address(vm, &vm->stack[vm->top - 1]);
    int type;

    if (known) {
        drop(pop(vm));
        push_long(vm, (int32_t)known);
        return;
    }
    if (no_addresses(vm, keyword == MB5_K_ADDRESS ? MB5_K_VARPTR : keyword)) {
        drop(pop(vm));
    } else if (keyword == MB5_K_ADDRESS && vm->stack[vm->top - 1].type == T_ARRAY) {
        struct value *v = pop(vm);               /* @a for DIM a(9) */

        at = v->u.p && *(struct array **)v->u.p ? (*(struct array **)v->u.p)->data : NULL;
        drop(v);
    } else if (keyword != MB5_K_SADD) {
        if (vm->stack[vm->top - 1].type == T_ARRAY) {
            drop(pop(vm));
            fail(vm, 5);                         /* measured */
        } else {
            at = pop_ref(vm, &type);
        }
    } else {
        s = pop_text(vm);
        at = chars(s);
        if (s && s->refs == 1) {
            drop_text(vm->held[vm->holds]);
            vm->held[vm->holds] = s;
            vm->holds = (vm->holds + 1) % HELD;
        } else {
            drop_text(s);
        }
    }
    push_long(vm, (int32_t)(uintptr_t)at);
}

/* ---------------------------------------------------------- graphics --- */

/* An array and perhaps an element of it, from there on. */
static void pop_memory(struct mb5_vm *vm, struct mb5_arg *a)
{
    struct value *e = pop(vm), *v = pop(vm);
    struct array *array = v->type == T_ARRAY && v->u.p
                        ? *(struct array **)v->u.p : NULL;

    if (v->type == T_NONE)
        return;
    if (!array || array->type == '$') {
        fail(vm, array ? 13 : 5);
        return;
    }
    a->type = 'm';
    a->element = array->type;
    a->p = array->data;
    a->n = array->count * (long)size_of(array->type);
    if (e->type == T_REF && e->u.p) {
        a->n -= (char *)e->u.p - array->data;
        a->p = e->u.p;
    }
}

/* After WINDOW (QBasic) places may be any numbers; the host looks at them. */
static int has_places(int keyword)
{
    return keyword == MB5_K_PSET || keyword == MB5_K_PRESET || keyword == MB5_K_LINE ||
           keyword == MB5_K_CIRCLE || keyword == MB5_K_PAINT || keyword == MB5_K_GET ||
           keyword == MB5_K_PUT || keyword == MB5_K_WINDOW;
}

/* To the nearest whole number, halves to the even one; no overflow. */
static long near(double d)
{
    return d > 2e9 ? 2000000000 : d < -2e9 ? -2000000000 : d == d ? (long)rint(d) : 0;
}

/* GADGET: the texts of a whole array, each with a 0 behind it. Empty ones at the end do
 * not count: DIM a$(3) has one more than most people think of. */
static struct mb5_string *pop_labels(struct mb5_vm *vm)
{
    struct value *v;
    struct array *array;
    struct mb5_string *s;
    long i, count, size = 0;
    char *to;

    pop(vm);
    v = pop(vm);
    array = v->u.p ? *(struct array **)v->u.p : NULL;
    if (!array || array->type != '$') {
        fail(vm, 13);
        return NULL;
    }
    for (count = array->count; count > 1; count--)
        if (length_of(((struct mb5_string **)array->data)[count - 1]))
            break;
    for (i = 0; i < count; i++)
        size += length_of(((struct mb5_string **)array->data)[i]) + 1;
    s = size > MAX_TEXT ? NULL : new_text(vm, NULL, size);
    if (!s && !vm->hot.error)
        fail(vm, 15);
    for (i = 0, to = s ? s->s : NULL; s && i < count; i++) {
        size = length_of(((struct mb5_string **)array->data)[i]);
        memcpy(to, chars(((struct mb5_string **)array->data)[i]), (size_t)size);
        to += size;
        *to++ = '\0';
    }
    return s;
}

static void graphic(struct mb5_vm *vm, int keyword, int form, int count)
{
    struct mb5_arg arg[MB5_ARGS];
    struct mb5_string *text[MB5_ARGS] = {NULL};
    struct value *v;
    double d, max = keyword == MB5_K_PATTERN ? 65535
                  : keyword == MB5_K_WAVE || keyword == MB5_K_SERIAL || keyword == MB5_K_GADGET || (keyword == MB5_K_PALETTE && vm->pc) ? 2147483647.0
                  : keyword == MB5_K_SOUND && vm->pc ? 65535 : 32767;
    int i, error;

    memset(arg, 0, sizeof arg);
    for (i = count - 1; i >= 0; i--) {
        v = &vm->stack[vm->top - 1];
        if (i && keyword == MB5_K_GADGET && vm->stack[vm->top - 2].type == T_ARRAY) {
            text[--i] = pop_labels(vm);
            arg[i].type = '$';
            arg[i].element = '$';
            arg[i].s = chars(text[i]);
            arg[i].n = length_of(text[i]);
        } else if (i && (vm->stack[vm->top - 2].type == T_ARRAY ||
                  (keyword == MB5_K_PATTERN && i == 2))) {
            pop_memory(vm, &arg[--i]);
        } else if (v->type == '$') {
            text[i] = pop_text(vm);
            arg[i].type = '$';
            arg[i].s = chars(text[i]);
            arg[i].n = length_of(text[i]);
        } else if (pop(vm)->type != T_NONE) {
            d = real(vm, v);
            arg[i].type = 'n';
            arg[i].d = d;
            if (vm->pc && has_places(keyword))
                arg[i].n = near(d);
            else if (fabs(d) > max + 1)          /* rounding comes below */
                fail(vm, 6);
            else
                arg[i].n = whole(vm, v, max);
        }
    }
    if (!vm->hot.error && keyword == MB5_K_PTAB && vm->hot.channel)
        fail(vm, 5);
    if (!vm->hot.error) {
        error = vm->host.graphic(vm->host.ctx, keyword, form, arg, count);
        if (error > 0 && vm->notes && (keyword == MB5_K_SCREEN || keyword == MB5_K_WINDOW))
            error = keyword == MB5_K_SCREEN ? 600 : 700;
        if (!error && keyword == MB5_K_PTAB) {
            vm->device[0].column = arg[0].n;
            vm->between = 1;
        }
        if (!error && MB5_WORD(form) == MB5_PC) {
            vm->pc = 1;
            vm->device[0].column = 0;
            vm->device[0].width = arg[0].n;
            vm->device[0].zone = ZONE;
        }
        if (error < 0 && keyword) {
            vm->hot.status = MB5_VM_UNSUPPORTED;
            vm->keyword = keyword;
        } else if (error > 0) {
            fail(vm, error);
        }
    }
    for (i = 0; i < count; i++)
        drop_text(text[i]);
}

/* What code outside of BASIC left in d0 and d1 */
static void push_result(struct mb5_vm *vm, int type, const long *result)
{
    int32_t bits[2];

    bits[0] = (int32_t)result[0];
    bits[1] = (int32_t)result[1];
    if (type == '%') {
        push_integer(vm, (int16_t)bits[0]);
    } else if (type == '!') {
        memcpy(&push(vm, '!')->u.f, bits, 4);
    } else if (type == '#') {
        uint64_t both = (uint64_t)(uint32_t)bits[0] << 32 | (uint32_t)bits[1];
        memcpy(&push(vm, '#')->u.d, &both, 8);
    } else if (type == '$') {
        push_text(vm, result[0] ? (const char *)(intptr_t)result[0] : "",
                  result[0] ? (long)strlen((const char *)(intptr_t)result[0]) : 0);
    } else {
        push_long(vm, bits[0]);
    }
}

static void outside(struct mb5_vm *vm, const int32_t *c)
{
    const struct mb5_string *name = vm->p->text + c[0];
    int ace = c[2] & MB5_OUT_ACE, type = c[2] >> 8, i, error;
    long arg[MB5_OUTSIDE] = {0}, result[2] = {0, 0}, n, code = 0;
    struct mb5_string *text[MB5_OUTSIDE] = {0}, *t;
    int32_t bits[2];
    struct value *v;

    for (i = c[3] - 1; i >= 0; i--) {
        if (vm->stack[vm->top - 1].type == '$') {
            t = pop_text(vm);
            if (!ace)
                fail(vm, 13);
            if (i < MB5_OUTSIDE) {
                text[i] = t;
                arg[i] = (long)(intptr_t)chars(t);
            } else {
                drop_text(t);
            }
            continue;
        }
        v = pop(vm);
        n = v->type == '%' || v->type == '&' ? v->u.i : 0;
        if (ace && v->type == '!') {
            memcpy(bits, &v->u.f, 4);            /* ACE does not look at types */
            n = bits[0];
        } else if (ace && v->type == '#') {
            n = whole(vm, v, 2147483647.0);
        } else if (v->type != '%' && v->type != '&') {
            fail(vm, 13);
        }
        if (i < MB5_OUTSIDE)
            arg[i] = n;
    }
    if (c[1] >= 0) {
        type = vm->p->var[c[1]].type;
        if (!ace && (type == '%' || type == '$')) {
            fail(vm, 13);
        } else if (type != '$') {
            load(vm, type, address(vm, c[1]));
            code = whole(vm, pop(vm), 2147483647.0);
        }
    }
    if (!vm->hot.error) {
        error = vm->host.outside(vm->host.ctx, name->s, c[2] & 255, code, arg,
                                 c[3] < MB5_OUTSIDE ? c[3] : MB5_OUTSIDE, result);
        if (error)
            fail(vm, error);
    }
    for (i = 0; i < MB5_OUTSIDE; i++)
        drop_text(text[i]);
    if (c[2] & MB5_OUT_FUNCTION)
        push_result(vm, type, result);
}

/* ------------------------------------------ machine code of the program --- */

static void jump_out(struct mb5_vm *vm, struct mb5_jump *j)
{
    int error;

    if (vm->hot.error)
        return;
    error = vm->host.machine ? vm->host.machine(vm->host.ctx, j) : 73;
    if (error)
        fail(vm, error);
}

/* A call of EXTERNAL: SHORTINT as a word, a string as its address. */
static void native(struct mb5_vm *vm, long at, int form, int count)
{
    struct mb5_string *text[MB5_OUTSIDE] = {0};
    unsigned char stack[MB5_OUTSIDE * 8];
    long end = sizeof stack, place = 0, n;
    int type = form >> 8, below = form & 1, i, size;
    struct mb5_jump j;
    struct value *v;
    uint32_t bits[2];

    if (count > MB5_OUTSIDE)
        fail(vm, 5);
    /* the last one is taken first; in C it has the highest address, in ACE the lowest */
    for (i = count - 1; i >= 0; i--) {
        v = &vm->stack[vm->top - 1];
        bits[1] = 0;
        size = v->type == '%' ? 2 : v->type == '#' ? 8 : 4;
        if (v->type == '$' && i < MB5_OUTSIDE) {
            text[i] = pop_text(vm);
            bits[0] = (uint32_t)(uintptr_t)chars(text[i]);
        } else {
            v = pop(vm);
            if (v->type == '!') {
                memcpy(bits, &v->u.f, 4);
            } else if (v->type == '#') {
                uint64_t wide;

                memcpy(&wide, &v->u.d, 8);
                bits[0] = (uint32_t)(wide >> 32);
                bits[1] = (uint32_t)wide;
            } else {
                bits[0] = (uint32_t)v->u.i;
            }
        }
        if (i >= MB5_OUTSIDE)
            continue;
        if (!below)
            end -= size;
        n = below ? place : end;
        set_bytes(stack + n, size == 2 ? 2 : 4, bits[0]);
        if (size == 8)
            set_bytes(stack + n + 4, 4, bits[1]);
        place += size;
    }
    memset(&j, 0, sizeof j);
    j.kind = below ? MB5_J_BELOW : MB5_J_CALL;
    j.address = (long)(vm->machine + (uint32_t)at);
    j.stack = stack + (below ? 0 : end);
    j.bytes = place;
    jump_out(vm, &j);
    for (i = 0; i < MB5_OUTSIDE; i++)
        drop_text(text[i]);
    if (type)
        push_result(vm, type, j.result);
}

#define FRAME_TEXT 1024                          /* as large as in ACE */

/* ASSEM: the code finds the variables in frames like those of ACE. What it writes there
 * goes back to them. */
static void assembled(struct mb5_vm *vm, const int32_t *c)
{
    long size[2] = {0, 0}, texts = 0, room, n;
    int count = (int)(c[0] - 1) / 3, i, type, in;
    unsigned char *memory, *frame[2], *text, *p;
    const int32_t *e;
    struct mb5_string *s;
    struct array *a;
    struct mb5_jump j;
    struct value *v;
    uint32_t bits;

    for (i = 0, e = c + 2; i < count; i++, e += 3) {
        in = e[1] & MB5_IN_SUB;
        if (e[0] > size[in])
            size[in] = e[0];
        if (vm->p->var[e[2]].type == '$' && !vm->p->var[e[2]].array) {
            s = *(struct mb5_string **)address(vm, e[2]);
            texts += (length_of(s) + 1 > FRAME_TEXT ? length_of(s) + 1 : FRAME_TEXT) + 4;
        }
    }
    for (i = 0; i < 2; i++)
        size[i] = (size[i] + 3) & ~3L;
    room = size[0] + size[1] + 64;               /* something above each frame */
    memory = calloc(1, (size_t)(room + texts));
    if (!memory) {
        fail(vm, 7);
        return;
    }
    frame[0] = memory + size[0];
    frame[1] = frame[0] + 32 + size[1];
    text = memory + room;
    for (i = 0, e = c + 2; i < count; i++, e += 3) {
        type = vm->p->var[e[2]].type;
        p = frame[e[1] & MB5_IN_SUB] - e[0];
        if (vm->p->var[e[2]].array) {
            a = *(struct array **)address(vm, e[2]);
            set_bytes(p, 4, (uint32_t)(uintptr_t)(a && type != '$' ? a->data : NULL));
        } else if (type == '$') {
            s = *(struct mb5_string **)address(vm, e[2]);
            n = length_of(s);
            memcpy(text, chars(s), (size_t)n);
            set_bytes(p, 4, (uint32_t)(uintptr_t)text);
            text += ((n + 1 > FRAME_TEXT ? n + 1 : FRAME_TEXT) + 3) & ~3L;
        } else if (e[1] & MB5_IN_ADDRESS) {
            set_bytes(p, 4, (uint32_t)(uintptr_t)address(vm, e[2]));
        } else {
            memcpy(p, address(vm, e[2]), (size_t)bytes_of(type));
        }
    }
    memset(&j, 0, sizeof j);
    j.kind = MB5_J_CALL;
    j.address = (long)(vm->machine + (uint32_t)c[1]);
    j.stack = memory;
    j.a4 = frame[0];
    j.a5 = frame[1];
    jump_out(vm, &j);
    text = memory + room;
    for (i = 0, e = c + 2; i < count && !vm->hot.error; i++, e += 3) {
        type = vm->p->var[e[2]].type;
        p = frame[e[1] & MB5_IN_SUB] - e[0];
        if (vm->p->var[e[2]].array || (type != '$' && (e[1] & MB5_IN_ADDRESS)))
            continue;
        if (type == '$') {                       /* the address may be another one now */
            s = *(struct mb5_string **)address(vm, e[2]);
            n = length_of(s);
            bits = get_bytes(p, 4);
            p = bits ? (unsigned char *)(uintptr_t)bits : text;
            text += ((n + 1 > FRAME_TEXT ? n + 1 : FRAME_TEXT) + 3) & ~3L;
            if (strlen((char *)p) == (size_t)n && !memcmp(p, chars(s), (size_t)n))
                continue;
            push_text(vm, (char *)p, (long)strlen((char *)p));
            v = pop(vm);
            store(vm, '$', address(vm, e[2]), v);
        } else {
            memcpy(address(vm, e[2]), p, (size_t)bytes_of(type));
        }
    }
    free(memory);
}

/* Gives the machine code its memory. Returns an error number. */
static int load_machine(struct mb5_vm *vm, const struct mb5_native_block *m)
{
    struct block **b;
    struct mb5_jump j;
    unsigned char *p;
    int i;

    for (b = &vm->block; vm->machine && *b; b = &(*b)->next)
        if ((*b)->at == vm->machine) {           /* that of the program before */
            struct block *old = *b;

            *b = old->next;
            vm->host.release(vm->host.ctx, old->memory);
            free(old);
            break;
        }
    vm->machine = 0;
    if (!m->size)
        return 0;
    vm->machine = allocate(vm, m->size, m->chip ? 0 : 6, 1);
    if (!vm->machine)
        return 7;
    p = memory_at(vm, vm->machine, m->size);
    memcpy(p, m->data, (size_t)m->size);
    for (i = 0; i < m->relocs; i++)
        set_bytes(p + m->reloc[i], 4, get_bytes(p + m->reloc[i], 4) + vm->machine);
    memset(&j, 0, sizeof j);
    for (i = 0; i < MB5_BASES && vm->host.machine; i++)
        if (m->base[i]) {
            j.kind = MB5_J_BASE;
            j.bytes = i;
            vm->host.machine(vm->host.ctx, &j);
            set_bytes(p + m->base[i] - 1, 4, (uint32_t)j.result[0]);
        }
    j.kind = MB5_J_WRITTEN;
    if (vm->host.machine)
        vm->host.machine(vm->host.ctx, &j);
    return 0;
}

static void note(struct mb5_vm *vm, int error);

static void graphic_function(struct mb5_vm *vm, int keyword, int count)
{
    struct mb5_arg arg[MB5_ARGS];
    int i, error = 0;

    memset(arg, 0, sizeof arg);
    for (i = count - 1; i >= 0; i--) {
        arg[i].type = 'n';
        if (vm->pc && (keyword == MB5_K_POINT || keyword == MB5_K_PMAP)) {
            arg[i].d = pop_real(vm);             /* WINDOW: also parts of a number */
            arg[i].n = near(arg[i].d);
        } else {
            arg[i].n = pop_integer(vm);
        }
    }
    if (!vm->hot.error)
        error = vm->host.graphic(vm->host.ctx, keyword, 0, arg, count);
    if (error < 0) {
        vm->hot.status = MB5_VM_UNSUPPORTED;
        vm->keyword = keyword;
    } else if (error && keyword == MB5_K_SERIAL && vm->notes) {
        note(vm, error);                         /* 0, and the statement goes on */
        arg[0].n = 0;
    } else if (error) {
        fail(vm, error);
    }
    if (keyword == MB5_K_WINDOW || keyword == MB5_K_SCREEN || keyword == MB5_K_SERIAL ||
        keyword == MB5_K_GADGET)
        push_long(vm, vm->hot.error ? 0 : arg[0].n);
    else if (keyword == MB5_K_PMAP || (keyword == MB5_K_POINT && count == 1))
        push_single(vm, vm->hot.error ? 0 : arg[0].d);
    else
        push_integer(vm, vm->hot.error ? 0 : arg[0].n);
}

/* MSGBOX, INPUTBOX, INPUTBOX$, FILEBOX$ */
static void request(struct mb5_vm *vm, int keyword, int count)
{
    struct mb5_string *text[MB5_ARGS] = {NULL};
    struct mb5_arg arg[MB5_ARGS];
    int i, error = 0;
    double d = 0;

    memset(arg, 0, sizeof arg);
    for (i = count - 1; i >= 0; i--) {
        if (vm->stack[vm->top - 1].type == T_NONE) {
            pop(vm);
        } else if (i > 2) {                      /* the place */
            arg[i].type = 'n';
            arg[i].n = pop_integer(vm);
        } else {
            text[i] = pop_text(vm);
            arg[i].type = '$';
            arg[i].s = chars(text[i]);
            arg[i].n = length_of(text[i]);
        }
    }
    if (!vm->hot.error)
        error = vm->host.graphic(vm->host.ctx, keyword == MB5_K_INPUTBOX ? MB5_K_INPUTBOX_S
                                                                         : keyword, 0, arg, count);
    if (error > 0)
        fail(vm, error);
    error |= vm->hot.error;
    if (keyword == MB5_K_MSGBOX) {
        push_integer(vm, error ? 0 : arg[0].n);
    } else if (keyword == MB5_K_INPUTBOX) {
        if (!error && (!read_number(arg[0].s, arg[0].n, 0, &d) || fabs(d) >= 2147483648.0)) {
            fail(vm, 6);
            d = 0;
        }
        push_long(vm, (int32_t)d);
    } else {
        push_text(vm, error ? "" : arg[0].s, error ? 0 : arg[0].n);
    }
    for (i = 0; i < count; i++)
        drop_text(text[i]);
}

static void translate(struct mb5_vm *vm)
{
    struct mb5_string *s = pop_text(vm);
    struct mb5_arg arg[2];
    int error;

    memset(arg, 0, sizeof arg);
    arg[0].type = '$';
    arg[0].s = chars(s);
    arg[0].n = length_of(s);
    error = vm->host.graphic(vm->host.ctx, MB5_K_TRANSLATE_S, 0, arg, 2);
    if (error > 0)
        fail(vm, error);
    push_text(vm, error ? "" : arg[1].s, error ? 0 : arg[1].n);
    drop_text(s);
}

/* MESSAGE READ: a channel; SERIAL READ: a channel and a length. -> text */
static void read_port(struct mb5_vm *vm, int count)
{
    struct mb5_arg arg[3];
    int i, error = 0;

    memset(arg, 0, sizeof arg);
    for (i = count - 1; i >= 0; i--) {
        arg[i].type = 'n';
        arg[i].n = pop_long(vm);
    }
    if (!vm->hot.error)
        error = vm->host.graphic(vm->host.ctx, count > 1 ? MB5_K_SERIAL : MB5_K_MESSAGE,
                                 MB5_FORM(MB5_K_READ), arg, 3);
    if (error)
        fail(vm, error < 0 ? 73 : error);
    push_text(vm, vm->hot.error ? "" : arg[2].s, vm->hot.error ? 0 : arg[2].n);
}

/* Programs for AmigaBASIC put FRE(0) into integers. The original has 25000 bytes
 * for data and 1344 of them in use when a program starts (measured). Unlike there
 * it does not become less here. */
static void fre(struct mb5_vm *vm, int original)
{
    long n = 0, most = (vm->room ? vm->room : 25000) - 1344;

    if (original)
        pop_integer(vm);
    if (vm->stack[vm->top - 1].type == '$')
        drop(pop(vm));
    else
        n = pop_long(vm);
    original = original && n != -1 && n != -2;
    n = vm->host.memory(vm->host.ctx, n);
    push_long(vm, (int32_t)(original && n > most ? most : n));
}

static void bind(struct mb5_vm *vm, int count);

static void function(struct mb5_vm *vm, int keyword, int count)
{
    struct mb5_string *s;
    struct file *f;
    long n, k;
    double d;
    char text[MB5_NUM_MAX + 1];

    switch (keyword) {
    case MB5_K_SIN: case MB5_K_COS: case MB5_K_TAN: case MB5_K_ATN:
    case MB5_K_EXP: case MB5_K_LOG: case MB5_K_SQR:
        mathematics(vm, keyword);
        break;
    case MB5_K_ABS: case MB5_K_INT: case MB5_K_FIX:
        same_type(vm, keyword);
        break;
    case MB5_K_SGN:
        d = pop_real(vm);
        push_integer(vm, (d > 0) - (d < 0));
        break;
    case MB5_K_CINT: convert(vm, '%'); break;
    case MB5_K_CLNG: convert(vm, '&'); break;
    case MB5_K_CSNG: convert(vm, '!'); break;
    case MB5_K_CDBL: convert(vm, '#'); break;
    case MB5_K_RND:
        next_random(vm, count);
        break;
    case MB5_K_LEN:
        s = pop_text(vm);
        push_integer(vm, length_of(s));
        drop_text(s);
        break;
    case MB5_K_ASC:
        s = pop_text(vm);
        if (!length_of(s))
            fail(vm, 5);
        push_integer(vm, (unsigned char)chars(s)[0]);
        drop_text(s);
        break;
    case MB5_K_CHR_S:
        n = pop_integer(vm);
        if (n < 0 || n > 255)
            fail(vm, 5);
        text[0] = (char)n;
        push_text(vm, text, 1);
        break;
    case MB5_K_LEFT_S: case MB5_K_RIGHT_S:
        n = pop_integer(vm);
        s = pop_text(vm);
        if (n < 0) {
            fail(vm, 5);
            n = 0;
        }
        k = length_of(s) - n;
        push_cut(vm, s, keyword == MB5_K_RIGHT_S && k > 0 ? k : 0, n);
        break;
    case MB5_K_MID_S:
        n = count == 3 ? pop_integer(vm) : MAX_TEXT;
        k = pop_integer(vm);
        s = pop_text(vm);
        if (n < 0 || k < 1) {
            fail(vm, 5);
            n = 0;
            k = 1;
        }
        push_cut(vm, s, k - 1, n);
        break;
    case MB5_K_SPACE_S: case MB5_K_STRING_S:
        k = ' ';
        if (keyword == MB5_K_STRING_S) {
            if (vm->stack[vm->top - 1].type == '$') {
                s = pop_text(vm);
                if (!length_of(s))
                    fail(vm, 5);
                k = (unsigned char)chars(s)[0];
                drop_text(s);
            } else {
                k = pop_integer(vm);
            }
        }
        n = pop_integer(vm);
        if (n < 0 || k < 0 || k > 255) {
            fail(vm, 5);
            n = 0;
        }
        s = new_text(vm, NULL, n);
        if (s)
            memset(s->s, (int)k, (size_t)s->length);
        push(vm, '$')->u.s = s;
        break;
    case MB5_K_UCASE_S:
        s = pop_text(vm);
        push_text(vm, chars(s), length_of(s));
        drop_text(s);
        s = vm->stack[vm->top - 1].u.s;
        for (n = 0; s && n < s->length; n++)
            if (s->s[n] >= 'a' && s->s[n] <= 'z')
                s->s[n] -= 32;
        break;
    case MB5_K_LCASE_S:
        s = pop_text(vm);
        push_text(vm, chars(s), length_of(s));
        drop_text(s);
        s = vm->stack[vm->top - 1].u.s;
        for (n = 0; s && n < s->length; n++)
            if (s->s[n] >= 'A' && s->s[n] <= 'Z')
                s->s[n] += 32;
        break;
    case MB5_K_LTRIM_S: case MB5_K_RTRIM_S: case MB5_K_TRIM_S: {
        const char *from, *to;

        s = pop_text(vm);
        from = chars(s);
        to = from + length_of(s);
        while (keyword != MB5_K_RTRIM_S && from < to && (*from == ' ' || *from == '\t'))
            from++;
        while (keyword != MB5_K_LTRIM_S && from < to && (to[-1] == ' ' || to[-1] == '\t'))
            to--;
        push_text(vm, from, to - from);
        drop_text(s);
        break;
    }
    case MB5_K_STR_S: {
        struct value *v = pop(vm);
        n = number_text(vm, v, text + 1);
        text[0] = ' ';
        drop(v);
        push_text(vm, text + (text[1] == '-'), n + (text[1] != '-'));
        break;
    }
    case MB5_K_VAL:
        s = pop_text(vm);
        if (!read_number(chars(s), length_of(s), 0, &d))
            fail(vm, 6);
        drop_text(s);
        push_double(vm, d);
        break;
    case MB5_K_HEX_S: push_based(vm, 4); break;
    case MB5_K_OCT_S: push_based(vm, 3); break;
    case MB5_K_BIN_S: push_based(vm, 1); break;
    case MB5_K_MKI_S: case MB5_K_MKL_S: case MB5_K_MKS_S: case MB5_K_MKD_S:
        make_bytes(vm, keyword);
        break;
    case MB5_K_CVI: case MB5_K_CVL: case MB5_K_CVS: case MB5_K_CVD:
        from_bytes(vm, keyword);
        break;
    case MB5_K_INSTR:
        instr(vm, count);
        break;
    case MB5_K_RINSTR:
        rinstr(vm, count);
        break;
    case MB5_K_STARTSWITH: case MB5_K_ENDSWITH: {
        struct mb5_string *part = pop_text(vm);

        s = pop_text(vm);
        k = length_of(part);
        n = length_of(s) - k;
        push_integer(vm, n < 0 || memcmp(chars(s) + (keyword == MB5_K_ENDSWITH ? n : 0),
                                         chars(part), (size_t)k) ? 0 : -1);
        drop_text(s);
        drop_text(part);
        break;
    }
    case MB5_K_LPAD_S: case MB5_K_RPAD_S: case MB5_K_REPEAT_S: case MB5_K_REVERSE_S:
        fill_text(vm, keyword);
        break;
    case MB5_K_REPLACE_S:
        replace(vm);
        break;
    case MB5_K_FMT_S:
        format(vm, count);
        break;
    case MB5_K_SHL: case MB5_K_SHR:
        k = pop_integer(vm) & 63;                /* as the processor does it */
        n = pop_long(vm);
        if (keyword == MB5_K_SHL)
            n = k > 31 ? 0 : (int32_t)((uint32_t)n << k);
        else
            n = n < 0 ? ~(~n >> (k > 30 ? 31 : k)) : n >> (k > 30 ? 31 : k);
        push_long(vm, n);
        break;
    case MB5_K_ARG_S: {
        const char *word;

        n = pop_integer(vm);
        word = vm->host.argument ? vm->host.argument(vm->host.ctx, (int)n) : NULL;
        push_text(vm, word ? word : "", word ? (long)strlen(word) : 0);
        break;
    }
    case MB5_K_ARGCOUNT:
        for (n = 0; vm->host.argument && vm->host.argument(vm->host.ctx, (int)n + 1); n++)
            ;
        push_integer(vm, n);
        break;
    case MB5_K_DAY: {
        int year, month, day;

        vm->host.clock(vm->host.ctx, &year, &month, &day);
        if (month < 3) {                         /* the year starts in March */
            month += 12;
            year--;
        }
        push_integer(vm, (day + (13 * month + 3) / 5 + year + year / 4 - year / 100 +
                          year / 400 + 1) % 7);
        break;
    }
    case MB5_K_EOF: case MB5_K_LOC: case MB5_K_LOF:
        f = file_at(vm, pop_integer(vm));
        if (!f && vm->notes && keyword == MB5_K_EOF) {     /* or a loop would not end */
            push_integer(vm, -1);
            break;
        }
        if (f && (f->kind == 'S' || f->kind == 'L') && keyword != MB5_K_LOF)
            fail(vm, 54);
        else if (f && keyword == MB5_K_EOF && (f->mode == 'O' || f->mode == 'A'))
            fail(vm, 54);
        if (vm->hot.error)
            push_integer(vm, 0);
        else if (f->kind)                        /* LOF is always 0 */
            push_integer(vm, keyword == MB5_K_LOF ? 0
                           : keyword == MB5_K_LOC ? ready(vm, f) : f->kind == 'C' ? -!ready(vm, f) : 0);
        else if (keyword == MB5_K_EOF)
            push_integer(vm, -at_eof(f));
        else
            push_long(vm, keyword == MB5_K_LOC && f->at ? f->at : keyword == MB5_K_LOF ? f->size
                        : f->mode == 'R' ? f->last
                        : f->mode != 'I' ? (f->pos - f->start) / 128
                        : f->pos / 128 + 1 + (f->pos >= f->size && f->size % 128));
        break;
    case MB5_K_HANDLE:
        n = pop_integer(vm);
        f = n > 0 && n < CHANNELS ? vm->file[n] : NULL;
        push_long(vm, f && !f->kind ? vm->host.handle(vm->host.ctx, f->handle) : 0);
        break;
    case MB5_K_ERR:
        push_integer(vm, vm->err);
        if (vm->notes)
            vm->err = 0;
        break;
    case MB5_K_ERL: push_long(vm, vm->err_line); break;
    case MB5_K_POS: case MB5_K_LPOS:
        drop(pop(vm));
        push_integer(vm, vm->device[keyword == MB5_K_LPOS].column + 1);
        break;
    case MB5_K_TIMER:
        push_single(vm, vm->host.clock(vm->host.ctx, NULL, NULL, NULL));
        break;
    case MB5_K_DATE_S: case MB5_K_TIME_S:
        date_time(vm, keyword == MB5_K_DATE_S);
        break;
    case MB5_K_INKEY_S:
        n = vm->host.key(vm->host.ctx, 0);
        text[0] = (char)(n > 255 ? 0 : n);       /* special keys of a PC */
        text[1] = (char)n;
        push_text(vm, text, n > 255 ? 2 : n >= 0);
        break;
    case MB5_K_INPUT_S:
        input_text(vm, count);
        break;
    case MB5_K_CSRLIN:
        push_integer(vm, vm->host.console(vm->host.ctx, keyword, NULL, 0));
        break;
    case MB5_K_FRE:
        fre(vm, count == 2);
        break;
    case MB5_K_PEEK: case MB5_K_PEEKW: case MB5_K_PEEKL:
        peek(vm, keyword);
        break;
    case MB5_K_PTAB:                             /* only in PRINT (measured) */
        fail(vm, 2);
        break;
    case MB5_K_TRANSLATE_S:
        translate(vm);
        break;
    case MB5_K_MSGBOX: case MB5_K_INPUTBOX: case MB5_K_INPUTBOX_S: case MB5_K_FILEBOX_S:
        request(vm, keyword, count);
        break;
    case MB5_K_READ:
        read_port(vm, count);
        break;
    case MB5_K_SAY: case MB5_K_SCREEN:
    case MB5_K_POINT: case MB5_K_PMAP: case MB5_K_WINDOW: case MB5_K_MENU: case MB5_K_MOUSE:
    case MB5_K_STICK: case MB5_K_STRIG: case MB5_K_COLLISION:
    case MB5_K_CHIPSET: case MB5_K_POTX: case MB5_K_POTY: case MB5_K_SERIAL: case MB5_K_GADGET:
    case MB5_K_OBJECT_X: case MB5_K_OBJECT_Y: case MB5_K_OBJECT_VX:
    case MB5_K_OBJECT_VY:
        graphic_function(vm, keyword, count);
        break;
    case MB5_K_ALLOC:
        n = count > 1 ? pop_long(vm) : 7;
        k = pop_long(vm);
        push_long(vm, vm->hot.error || k < 1 ? 0 :
                  (int32_t)allocate(vm, k, n < 0 || n > 7 ? 7 : (int)n, 0));
        break;
    case MB5_K_BIND:
        bind(vm, count);
        break;
    case MB5_K_CSTR:
        n = pop_long(vm);
        if (!vm->hot.error && !memory_at(vm, (uint32_t)n, 1) && sizeof(void *) > 4)
            fail(vm, 5);
        if (vm->hot.error || !n)
            push_text(vm, "", 0);
        else
            push_text(vm, (const char *)memory_at(vm, (uint32_t)n, 1),
                      text_length(vm, (uint32_t)n, MAX_TEXT));
        break;
    case MB5_K_VARPTR: case MB5_K_SADD: case MB5_K_ADDRESS:
        address_of(vm, keyword);
        break;
    default:
        vm->hot.status = MB5_VM_UNSUPPORTED;
        vm->keyword = keyword;
        clear_stack(vm, vm->top - count);
        push_integer(vm, 0);
    }
}

/* ------------------------------------------------------------- calls --- */

/* ------------------------------------------------------------ events --- */

static int trap_number(int keyword)
{
    return keyword == MB5_K_BREAK ? 0 : keyword == MB5_K_TIMER ? 1
         : keyword == MB5_K_MENU ? 2 : keyword == MB5_K_MOUSE ? 3
         : keyword == MB5_K_COLLISION ? 4 : keyword == MB5_K_WINDOW ? 5
         : keyword == MB5_K_GADGET ? 6 : 7;
}

static void host_event(struct mb5_vm *vm, int keyword, double seconds)
{
    if (vm->host.event)
        vm->host.event(vm->host.ctx, keyword, seconds);
}

/* Something that waits can perhaps go on now. */
static void wake(struct mb5_vm *vm)
{
    if (vm->waiting)
        host_event(vm, 0, 0);
}

static void no_events(struct mb5_vm *vm)
{
    int i;

    host_event(vm, MB5_K_TIMER, 0);
    host_event(vm, MB5_K_WINDOW, 0);
    memset(vm->trap, 0, sizeof vm->trap);
    for (i = 0; i < MB5_EVENTS; i++) {
        vm->trap[i].target = -1;
        vm->trap[i].state = MB5_K_OFF;
    }
    vm->waiting = vm->breath = 0;
}

static void on_event(struct mb5_vm *vm, int keyword, long to)
{
    int jump = keyword & MB5_BY_GOTO;
    struct trap *t;
    double seconds = 0;

    keyword &= ~MB5_BY_GOTO;
    t = &vm->trap[trap_number(keyword)];
    if (keyword == MB5_K_TIMER) {
        seconds = pop_real(vm);
        if (!vm->hot.error && (seconds < 0 || seconds > 86400))   /* measured */
            fail(vm, 5);
    }
    if (to == MB5_NOWHERE)
        fail(vm, 8);
    if (vm->hot.error)
        return;
    t->target = to;
    t->jump = jump;
    if (to < 0)                                  /* GOSUB 0 */
        t->waiting = 0;
    /* The clock runs from here on, not from TIMER ON: 5 events of .5 s in 2.3 s
     * (measured). */
    if (keyword == MB5_K_TIMER)
        host_event(vm, keyword, to < 0 ? 0 : seconds < 0.02 ? 0.02 : seconds);
}

static void switch_event(struct mb5_vm *vm, int keyword, int state)
{
    struct trap *t = &vm->trap[trap_number(keyword)];

    t->state = state;
    t->on = vm->hot.stmt;
    if (state == MB5_K_OFF)
        t->waiting = 0;
    if (keyword == MB5_K_WINDOW)
        host_event(vm, keyword, state != MB5_K_OFF);
    wake(vm);
}

static struct frame *new_frame(struct mb5_vm *vm, enum frame_kind kind)
{
    struct frame *f;
    int room;

    if (vm->frames >= vm->frame_room) {
        room = vm->frame_room ? vm->frame_room * 2 : 32;
        f = vm->frames < FRAMES_MAX
          ? realloc(vm->frame, (size_t)room * sizeof *f) : NULL;
        if (!f) {
            fail(vm, 7);
            return NULL;
        }
        vm->frame = f;
        vm->frame_room = room;
    }
    f = &vm->frame[vm->frames++];
    memset(f, 0, sizeof *f);
    f->kind = kind;
    f->pc = vm->hot.pc;
    f->stmt = vm->hot.stmt;
    f->height = vm->top;
    return f;
}

static void back(struct mb5_vm *vm, const struct frame *f)
{
    vm->hot.pc = f->pc;
    vm->hot.stmt = f->stmt;
}

/* A reference to a local variable of this SUB follows it to saved, or back. */
static void *follow(const struct mb5_vm *vm, int sub, struct slot *saved, int there, void *p)
{
    uintptr_t at = (uintptr_t)p, slots = (uintptr_t)vm->hot.slot, kept = (uintptr_t)saved;
    const struct mb5_sub *s = &vm->p->sub[sub];
    const struct mb5_var *v;
    size_t n;
    int i;

    if (there) {
        if (at < slots || (n = (at - slots) / sizeof *saved) >= (size_t)vm->p->vars)
            return p;
        v = &vm->p->var[n];
        return v->scope != sub + 1 || !v->local ? p
             : (char *)&saved[v->local - 1] + (at - slots) % sizeof *saved;
    }
    if (at < kept || (n = (at - kept) / sizeof *saved) >= (size_t)s->locals)
        return p;
    for (i = s->first; i < s->to; i++) {
        if (i == s->first + s->params + (s->result >= 0) && i < s->from)
            i = s->from;
        if (i < s->to && vm->p->var[i].scope == sub + 1 && vm->p->var[i].local == (int)n + 1)
            return (char *)&vm->hot.slot[i] + (at - kept) % sizeof *saved;
    }
    return p;
}

/* All references to local variables of a SUB that are moved. Only what was
 * called by the last call of this SUB can have any. */
static void move_references(struct mb5_vm *vm, int sub, struct slot *saved, int there)
{
    const struct mb5_sub *s;
    struct frame *f;
    struct value *v;
    struct field *e;
    int i, k;

    for (i = 0; i < vm->top; i++) {
        v = &vm->stack[i];
        if (v->type == T_REF || v->type == T_ARRAY)
            v->u.p = follow(vm, sub, saved, there, v->u.p);
    }
    for (i = vm->frames - 1; i >= 0; i--) {
        f = &vm->frame[i];
        if (f->kind != F_SUB)
            continue;
        if (f->sub == sub)
            break;
        s = &vm->p->sub[f->sub];
        for (k = 0; k < s->params; k++) {
            struct slot *p = &vm->hot.slot[s->first + k];

            p->ref = follow(vm, sub, saved, there, p->ref);
            p = f->saved ? &f->saved[vm->p->var[s->first + k].local - 1] : p;
            p->ref = follow(vm, sub, saved, there, p->ref);
        }
    }
    for (i = 1; vm->fields && i < CHANNELS; i++)
        for (e = vm->file[i] ? vm->file[i]->field : NULL; e; e = e->next)
            e->variable = follow(vm, sub, saved, there, e->variable);
}

static void clear_slot(struct mb5_vm *vm, int i);

/* What a SUB does with its local variables: puts them aside, gets them back,
 * forgets them. */
enum { ASIDE, BACK, FORGET };

static void locals(struct mb5_vm *vm, int sub, struct slot *saved, int what)
{
    const struct mb5_sub *s = &vm->p->sub[sub];
    const struct mb5_var *v;
    struct slot *slot;
    int i;

    for (i = s->first; i < s->to; i++) {
        if (i == s->first + s->params + (s->result >= 0) && i < s->from)
            i = s->from;
        if (i >= s->to)
            break;
        v = &vm->p->var[i];
        if (v->scope != sub + 1 || !v->local)
            continue;
        slot = &vm->hot.slot[i];
        if (what == ASIDE) {
            saved[v->local - 1] = *slot;
            memset(slot, 0, sizeof *slot);
        } else if (what == BACK) {
            *slot = saved[v->local - 1];
        } else {
            if (v->type == '$' && !v->array)
                unfield(vm, &slot->u.s);
            clear_slot(vm, i);
        }
    }
}

/* At the end of a call. */
static void leave(struct mb5_vm *vm, const struct frame *f)
{
    if (!vm->p->sub[f->sub].again)
        return;
    locals(vm, f->sub, NULL, FORGET);
    if (f->saved) {
        locals(vm, f->sub, f->saved, BACK);
        move_references(vm, f->sub, f->saved, 0);
        free(f->saved);
    }
    if (f->value) {
        vm->hot.channel = f->channel;
        drop_text(vm->using);
        vm->using = f->using;
        vm->using_pos = f->using_pos;
        vm->using_any = f->using_any;
    }
}

static void pop_frame(struct mb5_vm *vm)
{
    const struct frame *f = &vm->frame[--vm->frames];

    if (f->kind == F_SUB) {
        vm->active[f->sub] = (char)f->again;
        leave(vm, f);
        wake(vm);
    }
    if (f->event) {
        vm->trap[f->event - 1].inside = 0;
        vm->breath = 1;
        wake(vm);
    }
}

/* ACE looks for events only in the lines from TIMER ON, MENU ON and so on up to the
 * label of ON ... GOTO. Without that the routine would interrupt itself. */
static int behind_goto(const struct mb5_vm *vm, const struct trap *t)
{
    return t->jump && t->on < t->target && vm->hot.stmt >= t->target;
}

/* At the start of a statement: what has happened, and is there a routine for
 * it? Only one event of a kind waits. In a SUB and after an error all of them
 * wait (SUB: measured). Between two routines the program gets one statement, or
 * it would stand still if a routine takes longer than the time of ON TIMER. */
static void events(struct mb5_vm *vm, int happened)
{
    struct trap *t;
    struct frame *f;
    int i, ready = 1;

    for (i = 0; i < MB5_EVENTS; i++) {
        if (!(happened & 1 << i))
            continue;
        t = &vm->trap[i];
        if (t->target >= 0 && t->state != MB5_K_OFF && !behind_goto(vm, t)) {
            t->waiting = vm->waiting = 1;
        } else if (1 << i == MB5_ON_BREAK) {
            vm->hot.status = MB5_VM_BREAK;
            return;
        }
    }
    for (i = 0; i < vm->frames; i++)
        if (vm->frame[i].kind != F_GOSUB)
            ready = 0;
    if (!ready || vm->handling)
        return;
    if (vm->breath) {
        vm->breath = 0;
        wake(vm);
        return;
    }
    vm->waiting = 0;
    for (i = 0; i < MB5_EVENTS; i++) {
        t = &vm->trap[i];
        if (!t->waiting)
            continue;
        if (behind_goto(vm, t)) {
            t->waiting = 0;
        } else if (ready && t->state == MB5_K_ON && t->jump) {
            while (vm->frames)
                pop_frame(vm);
            clear_stack(vm, 0);
            t->waiting = ready = 0;
            vm->hot.pc = t->target;
        } else if (ready && t->state == MB5_K_ON && !t->inside) {
            vm->hot.pc = vm->hot.stmt;           /* that one comes afterwards */
            f = new_frame(vm, F_GOSUB);
            if (!f)
                return;
            f->event = i + 1;
            t->inside = 1;
            t->waiting = ready = 0;
            vm->hot.pc = t->target;
        } else {
            vm->waiting = 1;
        }
    }
    if (!ready)
        wake(vm);
}

/* value: a FUNCTION in an expression */
static void call(struct mb5_vm *vm, int number, int count, int value);

/* ------------------------------- objects and addresses of SUBs in ACE --- */

/* The descriptor of an object: a hash, and the descriptor of the class it extends */
static uint32_t word_there(const struct mb5_vm *vm, uint32_t at)
{
    const unsigned char *p = at && !(at & 1) ? memory_at(vm, at, 4) : NULL;

    return p ? get_bytes(p, 4) : 0;
}

/* Distance from the class of this descriptor to the one with this hash, or -1 */
static int distance(const struct mb5_vm *vm, uint32_t at, uint32_t hash)
{
    int i;

    for (i = 0; at && i < 100; i++, at = word_there(vm, at + 4))
        if (word_there(vm, at) == hash)
            return i;
    return -1;
}

static void dispatch(struct mb5_vm *vm, const int32_t *c)
{
    const int32_t *end = c + 1 + c[0], *place = c + 4, *e, *best = NULL;
    int count = c[2], places = c[3], i, k = 0, least = 1000;
    uint32_t key[8];
    const struct value *v;

    for (i = 0; i < places; i++) {
        v = &vm->stack[vm->top - count + (place[i] & 255)];
        key[i] = (uint32_t)v->u.i;               /* CONVERT was there */
        if (place[i] & 256)
            key[i] = word_there(vm, key[i]);
    }
    for (e = place + places; e < end; e += places + 1) {
        for (i = 0; i < places; i++) {
            k = !(place[i] & 256) ? (key[i] == (uint32_t)e[i + 1] ? 0 : -1)
              : distance(vm, key[i], (uint32_t)e[i + 1]);
            if (k < 0 || (k && places > 1))      /* parents only with one place */
                break;
        }
        if (i == places && k < least) {
            least = k;
            best = e;
        }
    }
    if (best) {
        call(vm, best[0], count, c[1]);
        return;
    }
    out(vm, "NO APPLICABLE METHOD\n", 21);
    vm->hot.status = MB5_VM_END;
}

/* What @name and BIND return: two words, the number of values that are bound, and
 * for each of them its type and 8 bytes. */
#define MARK 0x4D423553UL

static long handle(struct mb5_vm *vm, long sub, int count)
{
    long at = (long)allocate(vm, 12 + 12L * count, 7, 1);
    unsigned char *p = at ? memory_at(vm, (uint32_t)at, 12) : NULL;

    if (!p) {
        fail(vm, 7);
        return 0;
    }
    set_bytes(p, 4, MARK);
    set_bytes(p + 4, 4, (uint32_t)sub);
    set_bytes(p + 8, 4, (uint32_t)count);
    return at;
}

/* The block of memory with this address, or NULL with error 5 */
static unsigned char *handle_at(struct mb5_vm *vm, uint32_t at)
{
    const struct block *b = vm->block;

    while (b && b->at != at)
        b = b->next;
    if (b && b->object && b->size >= 12 && get_bytes(b->memory, 4) == MARK)
        return b->memory;
    fail(vm, 5);
    return NULL;
}

static void bind(struct mb5_vm *vm, int count)
{
    struct value *v = &vm->stack[vm->top - count];
    long at = 0, text;
    unsigned char *p = v->type == '&' ? handle_at(vm, (uint32_t)v->u.i) : NULL, *to;
    uint64_t wide;
    uint32_t bits;
    long size;
    int i;

    if (p && get_bytes(p + 8, 4))                /* BIND of a closure */
        fail(vm, 5);
    if (!vm->hot.error && (at = handle(vm, (long)get_bytes(p + 4, 4), count - 1)) != 0) {
        to = memory_at(vm, (uint32_t)at, 12 + 12L * (count - 1)) + 12;
        for (i = 1; i < count; i++, to += 12) {
            v++;
            set_bytes(to, 4, (uint32_t)v->type);
            if (v->type == '#') {
                memcpy(&wide, &v->u.d, sizeof wide);
                set_bytes(to + 4, 4, (uint32_t)(wide >> 32));
                set_bytes(to + 8, 4, (uint32_t)wide);
            } else if (v->type == '!') {
                memcpy(&bits, &v->u.f, sizeof bits);
                set_bytes(to + 4, 4, bits);
            } else if (v->type == '$') {
                size = length_of(v->u.s);
                text = (long)allocate(vm, size + 1, 7, 1);
                if (!text) {
                    fail(vm, 7);
                    break;
                }
                memcpy(memory_at(vm, (uint32_t)text, size + 1), chars(v->u.s), (size_t)size);
                set_bytes(to + 4, 4, (uint32_t)text);
                set_bytes(to + 8, 4, (uint32_t)size);
            } else {
                set_bytes(to + 4, 4, (uint32_t)v->u.i);
            }
        }
    }
    clear_stack(vm, vm->top - count);
    push_long(vm, at);
}

static void invoke(struct mb5_vm *vm, int count, int value)
{
    struct value *v = &vm->stack[vm->top - count - 1];
    const unsigned char *p, *from;
    const struct mb5_sub *s;
    uint64_t wide;
    uint32_t bits;
    float f;
    double d;
    int i, bound, total, number;

    p = v->type == '&' ? handle_at(vm, (uint32_t)v->u.i) : NULL;
    if (!p) {
        fail(vm, 5);
        return;
    }
    number = (int)get_bytes(p + 4, 4);
    bound = (int)get_bytes(p + 8, 4);
    s = &vm->p->sub[number];
    total = bound + count;
    if (total != s->params || vm->top + bound >= STACK) {
        fail(vm, 37);
        return;
    }
    if (value && s->result < 0) {
        fail(vm, 13);
        return;
    }
    /* the values that are bound, then the arguments behind them once more */
    for (i = 0, from = p + 12; i < bound; i++, from += 12) {
        bits = get_bytes(from + 4, 4);
        switch (get_bytes(from, 4)) {
        case '$':
            push_text(vm, (const char *)memory_at(vm, bits, 1), (long)get_bytes(from + 8, 4));
            break;
        case '#':
            wide = (uint64_t)bits << 32 | get_bytes(from + 8, 4);
            memcpy(&d, &wide, sizeof d);
            push_double(vm, d);
            break;
        case '!':
            memcpy(&f, &bits, sizeof f);
            push(vm, '!')->u.f = f;
            break;
        case '&': push_long(vm, (int32_t)bits); break;
        default:  push_integer(vm, (int32_t)bits);
        }
    }
    {
        struct value all[MB5_OUTSIDE];
        int first = vm->top - total - 1;

        if (total > MB5_OUTSIDE) {
            fail(vm, 37);
            return;
        }
        memcpy(all, &vm->stack[first + 1 + count], (size_t)bound * sizeof *all);
        memcpy(all + bound, &vm->stack[first + 1], (size_t)count * sizeof *all);
        vm->top = first;
        for (i = 0; i < total; i++) {
            vm->stack[vm->top++] = all[i];
            if (!vm->p->var[s->first + i].array && all[i].type != T_REF)
                convert(vm, vm->p->var[s->first + i].type);
        }
        vm->stack[vm->top].type = T_NONE;
    }
    if (!vm->hot.error)
        call(vm, number, total, value);
}

static void call(struct mb5_vm *vm, int number, int count, int value)
{
    const struct mb5_sub *s = vm->p->sub + (number < 0 ? 0 : number);
    const struct mb5_var *var;
    struct value *v;
    struct slot *slot;
    struct frame *f;
    struct slot *saved = NULL;
    int i, again;

    if (number < 0) {
        fail(vm, 35);
        return;
    }
    if (count != s->params) {
        fail(vm, 37);
        return;
    }
    again = vm->active[number];
    if (again && !s->again) {
        fail(vm, 36);
        return;
    }
    /* numbers are not converted: s 1 for SUB s(x) is an error (measured) */
    for (i = 0; i < count; i++) {
        v = &vm->stack[vm->top - count + i];
        var = &vm->p->var[s->first + i];
        if (var->array ? v->type != T_ARRAY || v->to != var->type
                       : (v->type == T_REF ? v->to : v->type) != var->type) {
            fail(vm, 13);
            return;
        }
    }
    if (again && s->locals) {
        saved = malloc((size_t)s->locals * sizeof *saved);
        if (!saved) {
            fail(vm, 7);
            return;
        }
        locals(vm, number, saved, ASIDE);
        move_references(vm, number, saved, 1);
    }
    for (i = 0; i < count; i++) {
        v = &vm->stack[vm->top - count + i];
        slot = &vm->hot.slot[s->first + i];
        slot->ref = NULL;
        if (v->type == T_REF || v->type == T_ARRAY)
            slot->ref = v->u.p;
        else
            store(vm, vm->p->var[s->first + i].type, &slot->u, v);
        v->type = T_NONE;
    }
    vm->top -= count;
    f = new_frame(vm, F_SUB);
    if (!f) {
        if (s->again)
            locals(vm, number, NULL, FORGET);
        if (saved) {
            locals(vm, number, saved, BACK);
            move_references(vm, number, saved, 0);
            free(saved);
        }
        return;
    }
    f->sub = number;
    f->again = again;
    f->saved = saved;
    if (value) {
        f->value = 1;
        f->channel = vm->hot.channel;
        f->using = vm->using;
        f->using_pos = vm->using_pos;
        f->using_any = vm->using_any;
        vm->using = NULL;
    }
    vm->active[number] = 1;
    vm->hot.pc = s->pc;
}

static void end_sub(struct mb5_vm *vm)
{
    const struct frame *f;
    int i;

    while (vm->frames && vm->frame[vm->frames - 1].kind != F_SUB)
        pop_frame(vm);
    if (!vm->frames) {
        vm->hot.status = MB5_VM_END;
        return;
    }
    f = &vm->frame[vm->frames - 1];
    clear_stack(vm, f->height);
    if (f->value) {
        i = vm->p->sub[f->sub].result;
        load(vm, vm->p->var[i].type, address(vm, i));
    }
    back(vm, f);
    pop_frame(vm);
}

static void call_function(struct mb5_vm *vm, int number, int count)
{
    const struct mb5_sub *s;
    struct value *v;
    struct frame *f;
    int i;

    if (number < 0 || !vm->active[number]) {
        fail(vm, 18);
        return;
    }
    s = &vm->p->sub[number];
    if (count != s->params) {
        fail(vm, 2);                             /* measured */
        return;
    }
    for (i = count - 1; i >= 0; i--) {
        v = pop(vm);
        store(vm, vm->p->var[s->first + i].type, &vm->hot.slot[s->first + i].u, v);
    }
    f = new_frame(vm, F_FN);
    if (!f)
        return;
    f->sub = number;
    vm->hot.pc = s->pc;
}

static void do_return(struct mb5_vm *vm, long to)
{
    if (to == MB5_NOWHERE || !vm->frames ||
        vm->frame[vm->frames - 1].kind != F_GOSUB) {
        fail(vm, to == MB5_NOWHERE ? 8 : 3);
        return;
    }
    back(vm, &vm->frame[vm->frames - 1]);
    pop_frame(vm);
    if (to >= 0)
        vm->hot.pc = to;
}

static void on_jump(struct mb5_vm *vm, int gosub)
{
    const int32_t *code = vm->p->code + vm->hot.pc;
    long count = code[0], n = pop_integer(vm);

    vm->hot.pc += count + 1;
    if (n < 0 || n > 255)
        fail(vm, 5);
    if (vm->hot.error || n < 1 || n > count)
        return;
    if (code[n] == MB5_NOWHERE) {
        fail(vm, 8);
        return;
    }
    if (gosub && !new_frame(vm, F_GOSUB))
        return;
    vm->hot.pc = code[n];
}

/* ------------------------------------------------------------ errors --- */

static long line_number(const struct mb5_vm *vm, long pc)
{
    long number = 0;
    int i;

    for (i = 0; i < vm->p->numbers && vm->p->number[i].pc <= pc; i++)
        number = vm->p->number[i].number;
    return number;
}

/* Numbers ACE has for errors of AmigaDOS, or 0: not an error that is only noted. */
static int noted(int error)
{
    static const struct { short ours, ace; } numbers[] = {
        {52, 52}, {53, 205}, {54, 54}, {55, 202}, {57, 57}, {58, 203}, {61, 221}, {62, 62},
        {63, 63}, {64, 210}, {67, 67}, {68, 68}, {70, 223}, {74, 215}
    };
    unsigned i;

    if (error >= 300)
        return error;
    for (i = 0; i < sizeof numbers / sizeof *numbers; i++)
        if (numbers[i].ours == error)
            return numbers[i].ace;
    return 0;
}

/* ACE: the error is there for ERR and ON ERROR, the program goes on. */
static void note(struct mb5_vm *vm, int error)
{
    struct trap *t = &vm->trap[trap_number(MB5_K_ERROR)];

    vm->err = error;
    vm->err_line = line_number(vm, vm->hot.stmt);
    if (t->target >= 0 && t->state != MB5_K_OFF && !behind_goto(vm, t)) {
        t->waiting = vm->waiting = 1;
        vm->breath = 0;                          /* not one statement later */
        wake(vm);
    }
}

/* Returns 0 if the program has to end. */
static int handle_error(struct mb5_vm *vm)
{
    struct mb5_arg no_args[MB5_ARGS] = {{0}};
    int i;

    /* out of the functions that were being calculated */
    while (vm->frames && vm->frame[vm->frames - 1].kind == F_FN) {
        back(vm, &vm->frame[vm->frames - 1]);
        pop_frame(vm);
    }
    /* what the statement that called a FUNCTION has on the stack stays */
    for (i = vm->frames - 1; i >= 0 && vm->frame[i].kind != F_SUB; i--)
        ;
    clear_stack(vm, i < 0 ? 0 : vm->frame[i].height);
    if (vm->notes && (i = noted(vm->hot.error)) != 0 && vm->handler < 0) {
        vm->hot.error = 0;
        vm->hot.pc = vm->p->code[vm->hot.stmt + 2];
        note(vm, i);
        return 1;
    }
    vm->err = vm->hot.error < 0 ? 0 : vm->hot.error;
    vm->err_line = line_number(vm, vm->hot.stmt);
    if (vm->handler < 0 || vm->handling) {
        vm->hot.status = MB5_VM_ERROR;
        return 0;
    }
    vm->hot.error = 0;
    vm->err_stmt = vm->hot.stmt;
    vm->handling = 1;
    if (vm->host.graphic)                        /* the output window changes */
        vm->host.graphic(vm->host.ctx, MB5_K_ERROR, 0, no_args, 0);
    vm->hot.pc = vm->handler;
    return 1;
}

static void resume(struct mb5_vm *vm, long to)
{
    int i, sub;

    if (!vm->handling || to == MB5_NOWHERE) {
        fail(vm, vm->handling ? 8 : 20);
        return;
    }
    vm->handling = 0;
    vm->err = 0;
    if (to < 0) {
        vm->hot.pc = to == -1 ? vm->err_stmt : vm->p->code[vm->err_stmt + 2];
        return;
    }
    /* out of the SUBs the place does not belong to */
    for (i = vm->frames - 1; i >= 0; i--)
        if (vm->frame[i].kind == F_SUB) {
            sub = vm->frame[i].sub;
            if (to >= vm->p->sub[sub].pc && to < vm->p->sub[sub].end)
                break;
            clear_stack(vm, vm->frame[i].height);
            while (vm->frames > i)
                pop_frame(vm);
        }
    vm->hot.pc = to;
}

/* ---------------------------------------------------------- programs --- */

static void clear_slot(struct mb5_vm *vm, int i)
{
    const struct mb5_var *v = &vm->p->var[i];
    struct slot *s = &vm->hot.slot[i];

    if (v->array)
        free_array(vm, s->u.a);
    else if (v->type == '$')
        drop_text(s->u.s);
    memset(s, 0, sizeof *s);
}

static void clear_variables(struct mb5_vm *vm)
{
    int i;

    for (i = 0; vm->spare && i < vm->p->vars; i++) {
        free_array(vm, vm->spare[i]);
        vm->spare[i] = NULL;
    }
    for (i = 0; vm->p && i < vm->p->vars; i++)
        clear_slot(vm, i);
}

static void clear(struct mb5_vm *vm)
{
    close_all(vm);
    while (vm->frames)
        pop_frame(vm);
    clear_variables(vm);
    release(vm, 0, -1);
    memset(vm->active, 0, (size_t)vm->p->subs + 1);
    no_events(vm);
    vm->handler = -1;
    vm->handling = 0;
    vm->data = 0;
    vm->base = 0;
}

static int same_name(const char *a, const char *b)
{
    return a && b && !strcmp(a, b);
}

/* Compiled code looks at an array only as far as its own program makes that
 * necessary. One from another program may have a different lowest index or
 * number of dimensions: it goes to spare, where only the general code of the
 * interpreter finds it. */
static void hand_over(struct mb5_vm *vm, const struct mb5_program *p,
                      struct slot *slot, struct array **spare)
{
    struct array **at;
    const struct mb5_var *from, *to;
    int i, k;

    for (i = 0; i < vm->p->vars; i++) {
        from = &vm->p->var[i];
        if (from->scope || (!vm->chain.all && !from->common))
            continue;
        for (k = 0; k < p->vars; k++) {
            to = &p->var[k];
            if (!to->scope && to->type == from->type &&
                to->array == from->array && same_name(to->name, from->name)) {
                if (from->array && spare) {
                    at = address(vm, i);
                    if (*at && (!to->common || (*at)->base)) {
                        spare[k] = *at;
                        slot[k].ref = &spare[k];
                    } else {
                        slot[k].u.a = *at;
                    }
                    *at = NULL;
                    break;
                }
                slot[k] = vm->hot.slot[i];
                memset(&vm->hot.slot[i], 0, sizeof *slot);
                break;
            }
        }
    }
}

static void forget_chain(struct mb5_vm *vm)
{
    free(vm->chain.name);
    memset(&vm->chain, 0, sizeof vm->chain);
    vm->chained = 0;
}

static void free_constants(struct mb5_vm *vm)
{
    while (vm->constants)
        drop_text(vm->constant[--vm->constants]);
    free(vm->constant);
    vm->constant = NULL;
}

int mb5_vm_load(struct mb5_vm *vm, const struct mb5_program *p)
{
    struct slot *slot = calloc((size_t)p->vars + 1, sizeof *slot);
    char *active = calloc((size_t)p->subs + 1, 1);
    struct mb5_string **constant = calloc((size_t)p->texts + 1, sizeof *constant);
    struct field *e;
    int i, chained = vm->chained && !vm->chain.run, error = 0;
    struct array **spare = NULL;

    if (chained && vm->hot.native)
        spare = calloc((size_t)p->vars + 1, sizeof *spare);
    if (!slot || !active || !constant || (chained && vm->hot.native && !spare)) {
        free(slot);
        free(active);
        free(constant);
        free(spare);
        return 7;
    }
    if (vm->host.hook)
        vm->host.hook(vm->host.ctx, vm, -1, 0);
    if (chained)
        hand_over(vm, p, slot, spare);
    else if (!vm->chained || !vm->chain.files)
        close_all(vm);
    for (i = 1; i < CHANNELS; i++)               /* their variables are gone */
        while (vm->file[i] && (e = vm->file[i]->field) != NULL) {
            vm->file[i]->field = e->next;
            vm->file[i]->used = 0;
            free(e);
        }
    clear_stack(vm, 0);
    while (vm->frames)
        pop_frame(vm);
    clear_variables(vm);
    if (!chained)
        release(vm, 0, -1);
    free(vm->hot.slot);
    free(vm->active);
    free(vm->spare);
    vm->spare = spare;
    vm->frames = 0;
    vm->device[0].column = 0;
    vm->hot.slot = slot;
    vm->active = active;
    vm->p = p;
    free_constants(vm);
    vm->constant = constant;
    vm->constants = p->texts;
    vm->hot.pc = vm->hot.stmt = 0;
    vm->hot.code = p->code;
    vm->cont = -1;
    if (vm->chained && vm->chain.line) {
        for (i = 0; i < p->numbers && p->number[i].number != vm->chain.line; i++)
            ;
        if (i < p->numbers)
            vm->hot.pc = p->number[i].pc;
        else
            error = 8;
    }
    no_events(vm);
    vm->handler = -1;
    vm->handling = vm->err = vm->hot.error = vm->notes = 0;
    vm->data = 0;
    if (!chained || !vm->chain.merge)
        vm->base = 0;
    if (!chained)
        vm->pc = 0;
    vm->hot.channel = 0;
    forget_chain(vm);
    i = load_machine(vm, &p->machine);
    return i ? i : error;
}

/* A pointer into the old table of slots moves to the new one. */
static void *moved(void *p, const struct slot *old, int count, struct slot *to)
{
    uintptr_t at = (uintptr_t)p, from = (uintptr_t)old;

    if (at >= from && at < from + (size_t)count * sizeof *old)
        return (char *)to + (at - from);
    return p;
}

int mb5_vm_direct(struct mb5_vm *vm, const struct mb5_program *p)
{
    struct slot *slot = calloc((size_t)p->vars + 1, sizeof *slot);
    char *active = calloc((size_t)p->subs + 1, 1);
    struct mb5_string **constant = calloc((size_t)p->texts + 1, sizeof *constant);
    int i, k, vars = vm->p->vars;
    struct field *e;

    if (!slot || !active || !constant) {
        free(slot);
        free(active);
        free(constant);
        return 7;
    }
    memcpy(slot, vm->hot.slot, (size_t)vars * sizeof *slot);
    memcpy(active, vm->active, (size_t)vm->p->subs);
    for (i = 0; i < vars; i++)
        slot[i].ref = moved(slot[i].ref, vm->hot.slot, vars, slot);
    for (i = 0; i < vm->frames; i++)
        for (k = 0; vm->frame[i].saved && k < vm->p->sub[vm->frame[i].sub].locals; k++)
            vm->frame[i].saved[k].ref = moved(vm->frame[i].saved[k].ref, vm->hot.slot,
                                              vars, slot);
    for (i = 1; i < CHANNELS; i++)
        for (e = vm->file[i] ? vm->file[i]->field : NULL; e; e = e->next)
            e->variable = moved(e->variable, vm->hot.slot, vars, slot);
    free(vm->hot.slot);
    free(vm->active);
    vm->hot.slot = slot;
    vm->active = active;
    vm->p = p;
    free_constants(vm);
    vm->constant = constant;
    vm->constants = p->texts;
    vm->hot.code = p->code;
    vm->hot.pc = p->entry;
    return 0;
}

struct mb5_vm *mb5_vm_new(const struct mb5_host *host)
{
    struct mb5_vm *vm = calloc(1, sizeof *vm);

    if (vm) {
        vm->host = *host;
        vm->handler = -1;
        vm->random = 0x4FC752;
        vm->device[0].zone = vm->device[1].zone = ZONE;
    }
    return vm;
}

void mb5_vm_free(struct mb5_vm *vm)
{
    int i;

    if (!vm)
        return;
    if (vm->host.hook)
        vm->host.hook(vm->host.ctx, vm, -1, 0);
    clear_stack(vm, 0);
    close_all(vm);
    while (vm->frames)
        pop_frame(vm);
    clear_variables(vm);
    release(vm, 0, -1);
    drop_text(vm->using);
    for (i = 0; i < HELD; i++)
        drop_text(vm->held[i]);
    free(vm->hot.slot);
    free(vm->active);
    free(vm->spare);
    free(vm->frame);
    forget_chain(vm);
    free_constants(vm);
    free(vm);
}

void mb5_vm_native(struct mb5_vm *vm, const unsigned char *native,
                   const volatile unsigned char *signal)
{
    vm->hot.native = native;
    vm->hot.signal = signal;
}

void mb5_vm_raise(struct mb5_vm *vm, int error) { vm->hot.error = error; }
int mb5_vm_error(const struct mb5_vm *vm) { return vm->err; }
int mb5_vm_keyword(const struct mb5_vm *vm) { return vm->keyword; }
const struct mb5_chain *mb5_vm_chain(const struct mb5_vm *vm) { return &vm->chain; }
static long line_at(const struct mb5_vm *vm, long stmt)
{
    return stmt < vm->p->entry ? vm->p->code[stmt + 1] : 0;
}

static const char *file_of(const struct mb5_vm *vm, long line)
{
    long file = MB5_LINE_FILE(line);

    return file > 0 && file <= vm->p->files
         ? vm->p->text[vm->p->texts - vm->p->files + file - 1].s : NULL;
}

long mb5_vm_line(const struct mb5_vm *vm) { return line_at(vm, vm->hot.stmt); }

const char *mb5_vm_file(const struct mb5_vm *vm)
{
    return file_of(vm, mb5_vm_line(vm));
}

/* ---------------------------------------------------------- debugger --- */

static void look(struct mb5_vm *vm, enum mb5_why why)
{
    if (vm->hot.status < 0 && !vm->watch(vm->watcher, vm, why))
        vm->hot.status = MB5_VM_SYSTEM;
}

#ifndef MB5_COMPILED
void mb5_vm_watch(struct mb5_vm *vm, mb5_watch watch, void *ctx)
{
    vm->watch = watch;
    vm->watcher = ctx;
}

const struct mb5_program *mb5_vm_program(const struct mb5_vm *vm) { return vm->p; }
long mb5_vm_place(const struct mb5_vm *vm) { return vm->hot.stmt; }
int  mb5_vm_trace(const struct mb5_vm *vm) { return vm->trace; }
int  mb5_vm_depth(const struct mb5_vm *vm) { return vm->frames; }

int mb5_vm_call(const struct mb5_vm *vm, int n, struct mb5_call *call)
{
    static const char *const event[MB5_EVENTS] = {
        "BREAK", "TIMER", "MENU", "MOUSE", "COLLISION"
    };
    const struct frame *f;

    if (n < 0 || n >= vm->frames)
        return 0;
    f = &vm->frame[vm->frames - 1 - n];
    call->kind = f->event ? 3 : (int)f->kind;
    call->name = f->event ? event[f->event - 1]
               : f->kind == F_GOSUB ? NULL : vm->p->sub[f->sub].name;
    call->line = line_at(vm, f->stmt);
    call->file = file_of(vm, call->line);
    return 1;
}

int mb5_vm_scope(const struct mb5_vm *vm)
{
    int i;

    for (i = vm->frames - 1; i >= 0; i--)
        if (vm->frame[i].kind == F_SUB)
            return vm->frame[i].sub + 1;
    return 0;
}

/* Text that is cut at the end of its room. */
struct shown {
    char *s;
    long  used, size;
};

static void show(struct shown *to, const char *s, long length)
{
    for (; length > 0 && to->used < to->size - 1; length--, s++)
        to->s[to->used++] = (*s & 127) < 32 ? '.' : *s;
    to->s[to->used] = '\0';
}

static void show_value(struct shown *to, int type, const void *at)
{
    const struct mb5_string *t;
    struct value v;
    char number[64];

    if (type == '$') {
        t = *(struct mb5_string *const *)at;
        show(to, "\"", 1);
        if (t)
            show(to, t->s, t->length);
        show(to, "\"", 1);
        return;
    }
    memset(&v, 0, sizeof v);
    v.type = (char)type;
    switch (type) {
    case '%': v.u.i = *(const int16_t *)at; break;
    case '&': v.u.i = *(const int32_t *)at; break;
    case '!': v.u.f = *(const float *)at; break;
    default:  memcpy(&v.u.d, at, sizeof v.u.d);
    }
    show(to, number, number_text(NULL, &v, number));
}

void mb5_vm_show(const struct mb5_vm *vm, int var, char *name, long name_size,
                 char *value, long value_size)
{
    const struct mb5_var *v = &vm->p->var[var];
    struct shown n = {NULL, 0, 0}, to = {NULL, 0, 0};
    const struct array *a;
    char number[24], type = v->type;
    const void *at = address(vm, var);
    long i;

    n.s = name;
    n.size = name_size;
    to.s = value;
    to.size = value_size;
    show(&n, v->name, (long)strlen(v->name));
    if (type != '!')
        show(&n, &type, 1);
    *value = '\0';
    if (!v->array) {
        show_value(&to, type, at);
        return;
    }
    a = *(struct array *const *)at;
    show(&n, "(", 1);
    for (i = 0; a && i < a->dims; i++) {
        sprintf(number, i ? ",%ld" : "%ld", a->upper[i]);
        show(&n, number, (long)strlen(number));
    }
    show(&n, ")", 1);
    for (i = 0; a && i < a->count && to.used < to.size - 1; i++) {
        if (i)
            show(&to, ", ", 2);
        show_value(&to, type, a->data + (size_t)i * size_of(type));
    }
}
#endif

/* --------------------------------------------------------- main loop --- */

static void swap(struct mb5_vm *vm, int second)
{
    int ta, tb;
    void *b = pop_ref(vm, &tb), *a = pop_ref(vm, &ta);
    char keep[sizeof(double)];
    size_t size = size_of(ta);

    if (vm->hot.error)
        return;
    if (ta != tb) {
        fail(vm, 13);
        return;
    }
    if (second >= 0 && !vm->hot.slot[second].used && !vm->hot.slot[second].ref) {
        fail(vm, 5);                             /* measured */
        return;
    }
    memcpy(keep, a, size);
    memmove(a, b, size);
    memcpy(b, keep, size);
}

static void console(struct mb5_vm *vm, int keyword, int count)
{
    long arg[8];
    int i, error;

    for (i = count - 1; i >= 0; i--) {
        struct value *v = pop(vm);
        long n = v->type == T_NONE || v->type == '$' ? -1
               : whole(vm, v, 2147483647.0);
        if (n < 0 && v->type != T_NONE)
            n = -2;                              /* -1 is for one left out */
        drop(v);
        if (i < 8)
            arg[i] = n;
    }
    if (vm->hot.error)
        return;
    error = vm->host.console(vm->host.ctx, keyword, arg, count < 8 ? count : 8);
    if (error)
        fail(vm, error);
    if (keyword == MB5_K_CLS)
        vm->device[0].column = 0;
    else if (keyword == MB5_K_LOCATE && !error && count > 1 && arg[1] > 0)
        vm->device[0].column = arg[1] - 1;
}

static void file_command(struct mb5_vm *vm, int keyword, int count)
{
    struct mb5_string *b = count > 1 ? pop_text(vm) : NULL;
    struct mb5_string *a = count > 0 ? pop_text(vm) : NULL;
    int error;

    if (keyword == MB5_K_FILES && vm->device[0].column) {
        vm->hot.channel = 0;
        out(vm, "\n", 1);
    }
    if (!vm->hot.error) {
        error = vm->host.command(vm->host.ctx, keyword, count ? chars(a) : NULL,
                                 count > 1 ? chars(b) : NULL);
        if (error)
            fail(vm, error);
    }
    drop_text(a);
    drop_text(b);
}

static void chain_to(struct mb5_vm *vm, struct mb5_string *name)
{
    vm->chain.name = malloc((size_t)length_of(name) + 1);
    if (vm->chain.name)
        strcpy(vm->chain.name, chars(name));
    else
        fail(vm, 7);
    drop_text(name);
}

static void chain(struct mb5_vm *vm, const int32_t *c)
{
    const struct mb5_string *text = vm->p->text;
    struct mb5_string *name;
    long line = c[1] ? pop_long(vm) : 0;

    name = pop_text(vm);
    if (vm->hot.error) {
        drop_text(name);
        return;
    }
    forget_chain(vm);
    vm->chain.line = line;
    vm->chain.all = c[0] & 1;
    vm->chain.merge = c[0] >> 1;
    vm->chain.from = c[2] < 0 ? NULL : text[c[2]].s;
    vm->chain.to = c[3] < 0 ? NULL : text[c[3]].s;
    chain_to(vm, name);
    vm->chained = 1;
    vm->hot.status = MB5_VM_CHAIN;
}

/* LIST and others: the one who has the text does it. */
static void program_command(struct mb5_vm *vm, const int32_t *c)
{
    const struct mb5_string *text = vm->p->text;

    forget_chain(vm);
    vm->chain.command = c[0];
    vm->chain.dash = c[2];
    vm->chain.from = c[3] < 0 ? NULL : text[c[3]].s;
    vm->chain.to = c[4] < 0 ? NULL : text[c[4]].s;
    if (c[1])
        chain_to(vm, pop_text(vm));
    if (!vm->hot.error)
        vm->hot.status = MB5_VM_PROGRAM;
}

static void run(struct mb5_vm *vm, int count, int files)
{
    forget_chain(vm);
    vm->chain.run = 1;
    vm->chain.files = files;
    if (count && vm->stack[vm->top - 1].type == '$')
        chain_to(vm, pop_text(vm));
    else if (count)
        vm->chain.line = pop_long(vm);
    vm->chained = 1;
    if (!vm->hot.error)
        vm->hot.status = MB5_VM_CHAIN;
}

static void save(struct mb5_vm *vm, int format, int with_name)
{
    struct mb5_string *name = with_name ? pop_text(vm) : NULL;
    int error;

    if (!vm->hot.error) {
        error = vm->host.save(vm->host.ctx, with_name ? chars(name) : NULL,
                              format);
        if (error)
            fail(vm, error);
    }
    drop_text(name);
}

/* A jump; the label may be missing. */
static void jump(struct mb5_vm *vm, long to)
{
    if (to == MB5_NOWHERE)
        fail(vm, 8);
    else
        vm->hot.pc = to;
}

void mb5_vm_step(struct mb5_vm *vm)
{
    const int32_t *c = vm->p->code + vm->hot.pc;
    int op = MB5_OPERATION(*c++);
    const struct mb5_var *var = vm->p->var;
    struct value *v;
    struct mb5_string *s;
    void *at;
    long a, b;
    int type;

    vm->hot.pc++;
    switch (op) {
    case MB5_C_END:
        vm->hot.status = MB5_VM_END;
        break;
    case MB5_C_STMT:
        vm->hot.stmt = vm->hot.pc - 1;
        vm->hot.channel = 0;
        vm->hot.pc += 2;
        a = vm->host.poll(vm->host.ctx);
        if ((a || vm->waiting) && !vm->thread)
            events(vm, (int)a);
        /* unless the routine of an event comes first */
        if (vm->watch && vm->hot.pc == vm->hot.stmt + 3)
            look(vm, MB5_AT_STATEMENT);
        break;
    case MB5_C_TRACE:
        vm->hot.pc++;
        vm->trace = c[0];
        break;
    case MB5_C_JUMP:
        jump(vm, c[0]);
        break;
    case MB5_C_JFALSE:
        vm->hot.pc = pop_real(vm) != 0 ? vm->hot.pc + 1 : c[0];
        break;
    case MB5_C_GOSUB:
        vm->hot.pc++;
        if (c[0] == MB5_NOWHERE)
            fail(vm, 8);
        else if (new_frame(vm, F_GOSUB))
            vm->hot.pc = c[0];
        break;
    case MB5_C_RETURN:
        do_return(vm, c[0]);
        break;
    case MB5_C_ONGOTO: case MB5_C_ONGOSUB:
        on_jump(vm, op == MB5_C_ONGOSUB);
        break;
    case MB5_C_ONERROR:
        vm->hot.pc++;
        if (c[0] == MB5_NOWHERE) {
            fail(vm, 8);
            break;
        }
        vm->handler = c[0];
        if (c[0] < 0 && vm->handling) {          /* not solved after all */
            vm->handling = 0;
            fail(vm, vm->err);
        }
        break;
    case MB5_C_NOTED:
        vm->notes = 1;
        break;
    case MB5_C_ONEVENT:
        vm->hot.pc += 2;
        on_event(vm, c[0], c[1]);
        break;
    case MB5_C_EVENT:
        vm->hot.pc += 2;
        switch_event(vm, c[0], c[1]);
        break;
    case MB5_C_RESUME:
        resume(vm, c[0]);
        wake(vm);
        break;
    case MB5_C_ERROR:
        a = pop_integer(vm);
        fail(vm, a < 0 ? 5 : a ? (int)a : -1);       /* measured */
        break;
    case MB5_C_STOP:
        if (vm->watch)
            look(vm, MB5_AT_STOP);
        else
            vm->hot.status = MB5_VM_STOP;
        break;
    case MB5_C_CONT:
        if (vm->cont < 0)
            fail(vm, 17);
        else
            vm->hot.pc = vm->cont;
        break;
    case MB5_C_SYSTEM:
        vm->hot.status = MB5_VM_SYSTEM;
        break;
    case MB5_C_CALL:
        vm->hot.pc += 2;
        call(vm, c[0], c[1], 0);
        break;
    case MB5_C_CALLF:
        vm->hot.pc += 2;
        call(vm, c[0], c[1], 1);
        break;
    case MB5_C_ENDSUB:
        end_sub(vm);
        break;
    case MB5_C_DEFFN:
        vm->active[c[0]] = 1;
        vm->hot.pc = c[1];
        break;
    case MB5_C_FN:
        vm->hot.pc += 2;
        call_function(vm, c[0], c[1]);
        break;
    case MB5_C_ENDFN:
        back(vm, &vm->frame[vm->frames - 1]);
        pop_frame(vm);
        break;
    case MB5_C_FORTEST: {
        double d, limit, by;
        load(vm, var[c[0]].type, address(vm, c[0]));
        d = pop_real(vm);
        load(vm, var[c[1]].type, address(vm, c[1]));
        limit = pop_real(vm);
        load(vm, var[c[2]].type, address(vm, c[2]));
        by = pop_real(vm);
        vm->hot.pc = (by < 0 ? d < limit : d > limit) ? c[3] : vm->hot.pc + 4;
        break;
    }
    case MB5_C_FORNEXT:
        load(vm, var[c[0]].type, address(vm, c[0]));
        load(vm, var[c[1]].type, address(vm, c[1]));
        calculate(vm, MB5_C_ADD);
        v = pop(vm);
        store(vm, var[c[0]].type, address(vm, c[0]), v);
        vm->hot.pc = c[2];
        break;
    case MB5_C_UNSUPPORTED:
        vm->hot.status = MB5_VM_UNSUPPORTED;
        vm->keyword = c[0];
        break;
    case MB5_C_INTEGER:
        vm->hot.pc++;
        push_integer(vm, c[0]);
        break;
    case MB5_C_LONG:
        vm->hot.pc++;
        push_long(vm, c[0]);
        break;
    case MB5_C_SINGLE: {
        uint32_t bits = (uint32_t)c[0];
        vm->hot.pc++;
        memcpy(&push(vm, '!')->u.f, &bits, sizeof bits);
        break;
    }
    case MB5_C_DOUBLE: {
        uint64_t bits = (uint64_t)(uint32_t)c[0] << 32 | (uint32_t)c[1];
        vm->hot.pc += 2;
        memcpy(&push(vm, '#')->u.d, &bits, sizeof bits);
        break;
    }
    case MB5_C_TEXT:
        vm->hot.pc++;
        s = vm->constant[c[0]];
        if (!s)
            s = vm->constant[c[0]] = new_text(vm, vm->p->text[c[0]].s,
                                              vm->p->text[c[0]].length);
        if (s)
            s->refs++;
        push(vm, '$')->u.s = s;
        break;
    case MB5_C_NONE:
        push(vm, T_NONE);
        break;
    case MB5_C_LOAD:
        vm->hot.pc++;
        load(vm, var[c[0]].type, address(vm, c[0]));
        break;
    case MB5_C_STORE:
        vm->hot.pc++;
        vm->hot.slot[c[0]].used = 1;
        v = pop(vm);
        store(vm, var[c[0]].type, address(vm, c[0]), v);
        break;
    case MB5_C_REF: case MB5_C_REFARRAY:
        vm->hot.pc++;
        v = push(vm, op == MB5_C_REF ? T_REF : T_ARRAY);
        if (MB5_OPERATION(vm->p->code[vm->hot.pc]) != MB5_C_SWAP)
            vm->hot.slot[c[0]].used = 1;
        v->to = var[c[0]].type;
        v->u.p = address(vm, c[0]);
        break;
    case MB5_C_ELEMENT:
        vm->hot.pc += 2;
        at = element(vm, c[0], c[1]);
        if (at)
            load(vm, var[c[0]].type, at);
        break;
    case MB5_C_REFELEMENT:
        vm->hot.pc += 2;
        at = element(vm, c[0], c[1]);
        v = push(vm, T_REF);
        v->to = var[c[0]].type;
        v->u.p = at;
        break;
    case MB5_C_ASSIGN: {
        struct value keep = *pop(vm);
        at = pop_ref(vm, &type);
        if (at)
            store(vm, type, at, &keep);
        else
            drop(&keep);
        break;
    }
    case MB5_C_CONVERT:
        vm->hot.pc++;
        convert(vm, c[0]);
        break;
    case MB5_C_NEG:
        negate(vm);
        break;
    case MB5_C_ADD: case MB5_C_SUB: case MB5_C_MUL: case MB5_C_DIV:
    case MB5_C_POWER:
        calculate(vm, op);
        break;
    case MB5_C_INTDIV:
        int_divide(vm);
        break;
    case MB5_C_MOD:
        modulo(vm);
        break;
    case MB5_C_EQ: case MB5_C_NE: case MB5_C_LT: case MB5_C_GT: case MB5_C_LE:
    case MB5_C_GE:
        compare(vm, op);
        break;
    case MB5_C_WIDEMOD:
        wide_modulo(vm);
        break;
    case MB5_C_WIDENOT:
        if (vm->stack[vm->top - 1].type == '%')
            push_integer(vm, ~pop_integer(vm));
        else
            push_long(vm, ~pop_long(vm));
        break;
    case MB5_C_NOT:                      /* 16 bits only, NOT 100000 fails */
        push_integer(vm, ~pop_integer(vm));
        break;
    case MB5_C_AND: case MB5_C_OR: case MB5_C_XOR:
    case MB5_C_EQV: case MB5_C_IMP:
        logic(vm, op);
        break;
    case MB5_C_FUNCTION:
        vm->hot.pc += 2;
        function(vm, c[0], c[1]);
        break;
    case MB5_C_BOUND:
        vm->hot.pc += 3;
        bound(vm, c[0], c[1], c[2]);
        break;
    case MB5_C_ONCE:
        vm->hot.pc++;
        vm->once = c[0];
        break;
    case MB5_C_DIM: case MB5_C_DIMTO:
        vm->hot.pc += 2;
        dim(vm, c[0], c[1], op == MB5_C_DIMTO);
        break;
    case MB5_C_VIEW:
        vm->hot.pc += 2;
        view(vm, c[0], c[1]);
        break;
    case MB5_C_FIXED:
        vm->hot.pc++;
        fixed(vm, c[0]);
        break;
    case MB5_C_ERASE:
        vm->hot.pc++;
        erase(vm, c[0]);
        break;
    case MB5_C_BASE:
        vm->hot.pc++;
        if (vm->base != c[0] && any_array(vm))
            fail(vm, 10);
        else
            vm->base = c[0];
        break;
    case MB5_C_SWAP:
        vm->hot.pc++;
        swap(vm, c[0]);
        break;
    case MB5_C_CLEAR:
        vm->hot.pc++;
        if (c[0] && vm->top >= c[0] && vm->stack[vm->top - c[0]].type != '$') {
            clear_stack(vm, vm->top - c[0] + 1);
            a = pop_long(vm);
            if (a >= 1024)
                vm->room = a;
        }
        clear_stack(vm, 0);
        clear(vm);
        break;
    case MB5_C_LSET:
        vm->hot.pc++;
        lset(vm, c[0]);
        break;
    case MB5_C_MID:
        vm->hot.pc++;
        mid_assign(vm, c[0]);
        break;
    case MB5_C_READ:
        read_data(vm);
        break;
    case MB5_C_RESTORE:
        vm->hot.pc++;
        if (c[0] == MB5_NOWHERE)
            fail(vm, 8);
        else
            vm->data = c[0];
        break;
    case MB5_C_RANDOMIZE:
        vm->hot.pc++;
        a = c[0] == 2 ? ask_seed(vm) : c[0] == 3 ? pop_long(vm) : c[0] ? pop_integer(vm)
                 : (long)vm->host.clock(vm->host.ctx, NULL, NULL, NULL);
        if (!vm->hot.error)
            vm->random = c[0] == 3 ? (uint32_t)a & 0xFFFFFF       /* ACE: all of it */
                       : (vm->random & 0xFF0000) | ((uint32_t)a & 0xFFFF);
        break;
    case MB5_C_CHANNEL:
        a = pop_integer(vm);
        if (a != -1)
            file_at(vm, a);
        vm->hot.channel = vm->hot.error ? 0 : (int)a;
        break;
    case MB5_C_PRINT:
        print(vm);
        break;
    case MB5_C_COMMA:
        comma(vm);
        break;
    case MB5_C_TAB:
        tab(vm);
        break;
    case MB5_C_SPC:
        spc(vm);
        break;
    case MB5_C_NEWLINE:
        out(vm, "\n", 1);
        break;
    case MB5_C_USING:
        s = pop_text(vm);
        drop_text(vm->using);
        vm->using = s;
        vm->using_pos = 0;
        vm->using_any = 0;
        break;
    case MB5_C_PRINTUSING:
        print_using(vm);
        break;
    case MB5_C_ENDUSING:
        /* the text behind the last field */
        mb5_using_next(chars(vm->using), length_of(vm->using), &vm->using_pos,
                       out, vm);
        break;
    case MB5_C_WRITE:
        vm->hot.pc++;
        write_value(vm, c[0]);
        break;
    case MB5_C_INPUT:
        vm->hot.pc += 2;
        input_line(vm, c[0], c[1]);
        vm->keyword = c[1];
        break;
    case MB5_C_ITEM:
        vm->hot.pc += 2;
        input_item(vm, c[0], c[1], vm->keyword == 1);
        break;
    case MB5_C_FILEITEM:
        vm->hot.pc++;
        file_item(vm, c[0]);
        break;
    case MB5_C_OPEN:
        vm->hot.pc += 2;
        b = c[1] ? pop_integer(vm) : 128;
        a = pop_integer(vm);
        s = pop_text(vm);
        open_file(vm, s, c[0], a, b);
        drop_text(s);
        break;
    case MB5_C_OPENMODE: {
        struct mb5_string *mode;
        vm->hot.pc++;
        b = c[0] ? pop_integer(vm) : 128;
        s = pop_text(vm);
        a = pop_integer(vm);
        mode = pop_text(vm);
        type = chars(mode)[0] & 0xDF;
        if (type != 'I' && type != 'O' && type != 'A' && type != 'R')
            fail(vm, 54);
        open_file(vm, s, type, a, b);
        drop_text(s);
        drop_text(mode);
        break;
    }
    case MB5_C_CLOSE:
        vm->hot.pc++;
        if (!c[0])
            close_all(vm);
        for (a = c[0]; a > 0; a--) {
            b = pop_integer(vm);
            if (b < 1 || b >= CHANNELS)
                fail(vm, 52);
            else if (close_file(vm, (int)b))
                fail(vm, 57);
        }
        break;
    case MB5_C_FIELD:
        vm->hot.pc++;
        field(vm, c[0]);
        break;
    case MB5_C_GETPUT:
        vm->hot.pc += 2;
        get_put(vm, c[0], c[1]);
        break;
    case MB5_C_FILECOMMAND:
        vm->hot.pc += 2;
        file_command(vm, c[0], c[1]);
        break;
    case MB5_C_WIDTH:
        vm->hot.pc++;
        set_width(vm, c[0]);
        break;
    case MB5_C_FETCH:
        vm->hot.pc += 3;
        fetch(vm, c[0], c[1], c[2]);
        break;
    case MB5_C_PUTAT:
        vm->hot.pc += 3;
        put_at(vm, c[0], c[1], c[2]);
        break;
    case MB5_C_PLACE:
        vm->hot.pc += 3;
        place(vm, c[0], c[1], c[2]);
        break;
    case MB5_C_ISA:
        vm->hot.pc++;
        a = pop_long(vm);
        push_integer(vm, -(!vm->hot.error &&
                           distance(vm, word_there(vm, (uint32_t)a), (uint32_t)c[0]) >= 0));
        break;
    case MB5_C_DISPATCH:
        vm->hot.pc += 1 + c[0];
        dispatch(vm, c);
        break;
    case MB5_C_HANDLE:
        vm->hot.pc++;
        a = pop_long(vm);
        push_long(vm, a ? a : handle(vm, c[0], 0));
        break;
    case MB5_C_HOOK:
        vm->hot.pc += 2;
        a = pop_long(vm);
        if (!a) {
            void *at = vm->host.hook && !vm->thread
                     ? vm->host.hook(vm->host.ctx, vm, c[0], c[1]) : NULL;

            a = (long)(uintptr_t)at;
            if (!at)
                fail(vm, 7);
        }
        push_long(vm, a);
        break;
    case MB5_C_LEAVE:
        vm->hot.status = MB5_VM_LEFT;
        break;
    case MB5_C_INVOKE:
        vm->hot.pc += 2;
        invoke(vm, c[0], c[1]);
        break;
    case MB5_C_OBJECT:
        vm->hot.pc++;
        object(vm, c[0]);
        break;
    case MB5_C_RECORD:
        vm->hot.pc += 3;
        record(vm, c[0], c[1], c[2]);
        break;
    case MB5_C_POKE:
        vm->hot.pc++;
        poke(vm, c[0]);
        break;
    case MB5_C_GRAPHIC:
        vm->hot.pc += 3;
        graphic(vm, c[0], c[1], c[2]);
        break;
    case MB5_C_OUTSIDE:
        vm->hot.pc += 4;
        outside(vm, c);
        break;
    case MB5_C_MACHINE:
        vm->hot.pc++;
        push_long(vm, (int32_t)(vm->machine + (uint32_t)c[0]));
        break;
    case MB5_C_NATIVE:
        vm->hot.pc += 3;
        native(vm, c[0], c[1], c[2]);
        break;
    case MB5_C_ASSEM:
        vm->hot.pc += 1 + c[0];
        assembled(vm, c);
        break;
    case MB5_C_CONSOLE:
        vm->hot.pc += 2;
        console(vm, c[0], c[1]);
        break;
    case MB5_C_CHAIN:
        vm->hot.pc += 4;
        chain(vm, c);
        break;
    case MB5_C_RUN:
        vm->hot.pc += 2;
        run(vm, c[0], c[1]);
        break;
    case MB5_C_PROGRAM:
        vm->hot.pc += 5;
        program_command(vm, c);
        break;
    case MB5_C_SAVE:
        vm->hot.pc += 2;
        save(vm, c[0], c[1]);
        break;
    default:
        fail(vm, 51);
    }
}

#ifndef MB5_COMPILED             /* set for the runtime of compiled programs */
void mb5_enter(struct mb5_vm *vm, const void *place)
{
    (void)place;
    fail(vm, 51);
}
#endif

static void go_on(struct mb5_vm *vm)
{
    while (vm->hot.status < 0) {
        if (vm->hot.native)
            mb5_enter(vm, vm->hot.native + MB5_PLACE(vm->hot.code[vm->hot.pc]));
        else
            mb5_vm_step(vm);
        if (vm->hot.error && vm->hot.status < 0)
            handle_error(vm);
    }
}

long mb5_vm_enter(struct mb5_vm *vm, long pc, const long *arg)
{
    struct mb5_hot was = vm->hot;
    long value = 0;
    int i;

    if (was.status >= 0)                         /* the program is ending */
        return 0;
    vm->hot.error = 0;
    for (i = 0; arg && i < 3; i++)
        push_long(vm, arg[i]);
    vm->hot.pc = (int32_t)pc;
    go_on(vm);
    if (vm->hot.status == MB5_VM_LEFT) {
        if (arg)
            value = pop_long(vm);
        vm->hot.pc = was.pc;
        vm->hot.stmt = was.stmt;
        vm->hot.error = was.error;
        vm->hot.channel = was.channel;
        vm->hot.status = -1;
    }
    vm->hot.sp = was.sp;
    return value;
}

/* What one task has for itself */
struct mb5_thread {
    struct mb5_hot     hot;
    struct mb5_host    host;
    struct value       stack[STACK];
    int                top;
    struct frame      *frame;
    int                frames, frame_room;
    int                keyword, handling, notes, thread;
    long               handler;
    struct mb5_string *using;
    long               using_pos;
    int                using_any;
    mb5_watch          watch;
};

struct mb5_thread *mb5_thread_new(const struct mb5_vm *vm, const struct mb5_host *host,
                                  const volatile unsigned char *signal)
{
    struct mb5_thread *t = calloc(1, sizeof *t);

    if (t) {
        t->hot = vm->hot;
        t->hot.signal = signal;
        t->hot.status = -1;
        t->hot.error = 0;
        t->hot.channel = 0;
        t->host = *host;
        t->handler = -1;
        t->thread = 1;
    }
    return t;
}

void mb5_thread_free(struct mb5_vm *vm, struct mb5_thread *t)
{
    (void)vm;
    while (t->top > 0)
        drop(&t->stack[--t->top]);
    while (t->frames > 0)
        free(t->frame[--t->frames].saved);       /* numbers; texts are not for tasks */
    free(t->frame);
    free(t);
}

#define PARTS \
    PART(hot) PART(host) PART(top) PART(frame) PART(frames) PART(frame_room) \
    PART(keyword) PART(handling) PART(notes) PART(thread) PART(handler) PART(using) \
    PART(using_pos) PART(using_any) PART(watch)

void mb5_vm_switch(struct mb5_vm *vm, struct mb5_thread *from, struct mb5_thread *to)
{
#define PART(x) from->x = vm->x;
    PARTS
#undef PART
    memcpy(from->stack, vm->stack, (size_t)vm->top * sizeof *vm->stack);
#define PART(x) vm->x = to->x;
    PARTS
#undef PART
    memcpy(vm->stack, to->stack, (size_t)vm->top * sizeof *vm->stack);
}

void mb5_vm_blame(const struct mb5_vm *vm, struct mb5_thread *to)
{
    if (vm->hot.status == MB5_VM_ERROR || vm->hot.status == MB5_VM_UNSUPPORTED) {
        to->hot.error = vm->hot.status == MB5_VM_ERROR ? vm->err : 73;
        to->hot.stmt = vm->hot.stmt;
    }
}

enum mb5_vm_status mb5_vm_run(struct mb5_vm *vm)
{
    vm->hot.status = -1;
    if (vm->hot.error)                           /* mb5_vm_raise() */
        handle_error(vm);
    go_on(vm);
    if (vm->watch && (vm->hot.status == MB5_VM_ERROR ||
                      vm->hot.status == MB5_VM_UNSUPPORTED))
        vm->watch(vm->watcher, vm, MB5_AT_ERROR);
    vm->hot.error = 0;
    if (vm->hot.stmt < vm->p->entry)
        vm->cont = vm->hot.status == MB5_VM_STOP ? vm->hot.pc
                 : vm->hot.status == MB5_VM_BREAK ? vm->hot.stmt : -1;
    return (enum mb5_vm_status)vm->hot.status;
}

/* ------------------------------------------------------------- texts --- */

const char *mb5_runtime_text(int error)
{
    static const struct { int number; const char *text; } texts[] = {
        {1, "NEXT without FOR"}, {2, "Syntax error"}, {3, "RETURN without GOSUB"}, {4, "Out of DATA"},
        {5, "Illegal function call"}, {6, "Overflow"}, {7, "Out of memory"},
        {8, "Undefined label"}, {9, "Subscript out of range"},
        {10, "Duplicate definition"}, {11, "Division by zero"},
        {12, "Illegal direct"}, {13, "Type mismatch"}, {14, "Out of heap space"},
        {15, "String too long"}, {16, "String formula too complex"},
        {17, "Can't continue"}, {18, "Undefined user function"}, {19, "No RESUME"},
        {20, "RESUME without error"}, {22, "Missing operand"},
        {23, "Line buffer overflow"}, {26, "FOR without NEXT"},
        {29, "WHILE without WEND"}, {30, "WEND without WHILE"},
        {35, "Undefined subprogram"}, {36, "Subprogram already in use"},
        {37, "Argument count mismatch"}, {38, "Undefined array"},
        {49, "Unknown volume"}, {50, "FIELD overflow"}, {51, "Internal error"},
        {52, "Bad file number"}, {53, "File not found"},
        {54, "Bad file mode"}, {55, "File already open"},
        {57, "Device I/O error"}, {58, "File already exists"},
        {61, "Disk full"}, {62, "Input past end"},
        {63, "Bad record number"}, {64, "Bad file name"},
        {67, "Too many files"}, {68, "Device unavailable"},
        {70, "Permission denied"}, {73, "Advanced feature"},
        {74, "Rename across disks"}, {77, "Deadlock"},
        {300, "Cannot open the serial port"}, {301, "Cannot close the serial port"},
        {302, "Cannot read from the serial port"}, {303, "Cannot write to the serial port"},
        {304, "No serial port with this number"}, {400, "Cannot open the message channel"},
        {401, "Cannot close the message channel"}, {402, "No message"},
        {403, "Cannot write to the message channel"},
        {404, "Cannot wait for the message channel"}, {405, "No message channel with this number"}
    };
    unsigned i;

    for (i = 0; i < sizeof texts / sizeof *texts; i++)
        if (texts[i].number == error)
            return texts[i].text;
    return "Unprintable error";
}
