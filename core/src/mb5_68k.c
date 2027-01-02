/*
 * MUIBasic5 - compiler: 68k code from intermediate code. See mb5_native.h.
 *
 * Every operation gets code. The general way (-O0) is to call mb5_vm_step()
 * for it. All code can run anywhere: jumps are relative, everything else goes
 * through a5 (struct mb5_vm), a4 and a3 (see runtime/amiga/enter.s), a2 (the
 * variables) and a6 (the byte that tells about Ctrl-C).
 *
 * -O1: operations with numbers that leave nothing on the stack of the
 * interpreter form a region. Its fast code works in registers, SINGLE and
 * DOUBLE with the routines of runtime/amiga/arith.S. Where the result would
 * need another type, or is an error, the fast code branches to the general
 * code of the same operations, always before it has changed a variable. So
 * both ways give the same results. The general code of the regions stands
 * behind the program.
 */
#include <math.h>
#include <stdlib.h>
#include <string.h>
#include "mb5_image.h"
#include "mb5_lex.h"
#include "mb5_native.h"

/* Offsets in struct array of mb5_vm.c on the Amiga, checked there. */
enum { ARRAY_DIMS = 2, ARRAY_BASE = 6, ARRAY_UPPER = 10, ARRAY_DATA = 18 };

enum { TARGET = 1, POLL = 2 };           /* marks of an operation */
/* of a variable; ONCE: a limit or step that is set in one place only */
enum { SWAPPED = 1, PARAMETER = 2, CHECK_DIMS = 4, ONCE = 8, KNOWN = 16 };

struct detour {                          /* general code of a region */
    long from, to;
    long stmt;                           /* to be noted first, or -1 */
    int  poll;                           /* only the STMT operation itself */
    int  random;                         /* RND has to be taken back */
};

struct entry {                           /* of the stack in fast code */
    enum { CONSTANT, VARIABLE, REGISTER, ADDRESS } kind;
    char type;
    long value;                          /* or the variable; bits of a SINGLE,
                                            or the upper half of a DOUBLE */
    long low;                            /* its lower half */
    int  reg;                            /* DOUBLE: and the next one */
};

struct comp {
    const struct mb5_program *p;
    const struct mb5_target  *target;
    struct mb5_image          out;       /* 68k code */
    long                     *place;     /* of every operation; from the last
                                            round while there is a next one */
    long                     *slow;      /* of the general code of a region */
    unsigned char            *mark;      /* TARGET, POLL */
    unsigned char            *var;       /* SWAPPED ... */
    int                      *dims;      /* of an array, as it is used */
    struct entry             *known;     /* value of a variable with KNOWN */
    struct detour            *detour;
    int                       detours;
    int                       base;      /* OPTION BASE is used */
    int                       first;     /* round: all jumps are long */
    long                     *last;      /* place[] and slow[] of the last round */
    long                      here;      /* operation that emit() is at */
    long                      shift;     /* so much further back was its place in the
                                            last round; code ahead will move, too */
    struct jump {
        unsigned char size;              /* JUMP_ in the last round */
        unsigned char least;             /* must not get shorter than this */
    }                        *jump;
    long                      jumps, jump_room;
    /* region */
    struct entry              stack[6];
    int                       top;
    unsigned                  used;      /* registers */
    long                      start;     /* of the region */
    int                       changed;   /* a variable: no way back */
    int                       random;    /* RND was there */
    int                       bad;       /* not possible as fast code */
    int                       windows;   /* the program uses windows or events */
    int                       events;    /* ON TIMER and others: a test for
                                            Ctrl-C can end in a jump */
};

int mb5_operands(const int32_t *code)
{
#define OP(name, operands) operands,
    static const signed char count[] = {
#include "mb5_ops.def"
    };
#undef OP
    int n = count[MB5_OPERATION(*code)];

    return n < 0 ? (int)code[1] + 1 : n;
}

static long behind(const struct comp *c, long pc)
{
    return pc + 1 + mb5_operands(c->p->code + pc);
}

/* ------------------------------------------------------- instructions --- */

static void word(struct comp *c, unsigned w)
{
    unsigned char two[2];

    two[0] = (unsigned char)(w >> 8);
    two[1] = (unsigned char)w;
    mb5_image_bytes(&c->out, two, 2);
}

static void address(struct comp *c, long n)
{
    mb5_image_long(&c->out, n);
}

/* move.l #n,dr */
static void set(struct comp *c, int r, long n)
{
    if (n >= -128 && n <= 127) {
        word(c, 0x7000 | (unsigned)r << 9 | ((unsigned)n & 0xFF));
    } else {
        word(c, 0x203C | (unsigned)r << 9);
        address(c, n);
    }
}

enum { ALWAYS = 0, NEVER = 1, HI = 2, LS = 3, CC = 4, CS = 5, NE = 6, EQ = 7,
       VC = 8, VS = 9, GE = 12, LT = 13, GT = 14, LE = 15 };

enum { JUMP_SHORT, JUMP_WORD, JUMP_LONG };

/* A jump of 2 bytes cannot go to the place right behind itself. A jump that had
 * to get longer again never gets shorter later, otherwise the sizes could change
 * for ever.
 * The jumps are counted; from the second round on they are always the same. */
static int jump_size(struct comp *c, long distance)
{
    long n = c->jumps++, room;
    struct jump *jump;
    int size;

    if (c->first)
        return JUMP_LONG;
    if (n >= c->jump_room) {
        room = n * 2 + 256;
        jump = realloc(c->jump, (size_t)room * sizeof *jump);
        if (!jump) {
            c->out.failed = 1;
            return JUMP_LONG;
        }
        for (c->jump = jump; c->jump_room < room; c->jump_room++) {
            jump[c->jump_room].size = JUMP_LONG;
            jump[c->jump_room].least = JUMP_SHORT;
        }
    }
    jump = &c->jump[n];
    size = distance && distance >= -128 && distance <= 127 ? JUMP_SHORT
         : distance >= -32768 && distance <= 32767 ? JUMP_WORD : JUMP_LONG;
    if (size > jump->size && size > jump->least)
        jump->least = (unsigned char)size;
    if (size < jump->least)
        size = jump->least;
    jump->size = (unsigned char)size;
    return size;
}

/* Jump to a place in the 68k code. */
static void branch_to(struct comp *c, int condition, long place)
{
    long distance = place - (c->out.size + 2);
    int size = jump_size(c, distance);

    if (size == JUMP_SHORT) {
        word(c, 0x6000 | (unsigned)condition << 8 | ((unsigned)distance & 0xFF));
        return;
    }
    if (size == JUMP_WORD) {
        word(c, 0x6000 | (unsigned)condition << 8);
        word(c, (unsigned)distance & 0xFFFF);
        return;
    }
    if (condition != ALWAYS)
        word(c, 0x6000 | (unsigned)(condition ^ 1) << 8 | 10);   /* over it */
    word(c, 0x203C);                             /* move.l #distance,d0 */
    address(c, place - (c->out.size + 6));
    word(c, 0x4EFB);                             /* jmp 0(pc,d0.l) */
    word(c, 0x0800);
}

static void branch(struct comp *c, int condition, long pc)
{
    branch_to(c, condition, pc > c->here ? c->last[pc] - c->shift : c->place[pc]);
}

/* To the general code, which comes behind all of the fast code. */
static void branch_slow(struct comp *c, int condition, long pc)
{
    branch_to(c, condition, c->slow[pc] - c->shift);
}

/* -------------------------------------------------- the general way --- */

static void step(struct comp *c, long pc)
{
    set(c, 0, pc);
    word(c, 0x4E94);                             /* jsr (a4) */
}

static void step_and_jump(struct comp *c, long pc)
{
    set(c, 0, pc);
    word(c, 0x4ED3);                             /* jmp (a3) */
}

static void note_statement(struct comp *c, long pc)
{
    word(c, 0x2B7C);                             /* move.l #pc,STMT(a5) */
    address(c, pc);
    word(c, MB5_HOT_STMT);
    word(c, 0x42AD);                             /* clr.l CHANNEL(a5) */
    word(c, MB5_HOT_CHANNEL);
}

static void statement(struct comp *c, long pc)
{
    note_statement(c, pc);
    if (c->target->level && !(c->mark[pc] & POLL))
        return;
    if (c->events) {                             /* it calls step(), too */
        step_and_jump(c, pc);
        return;
    }
    if (c->windows) {                            /* a closed window, SLEEP, INPUT */
        word(c, 0x0816);                         /* btst #WAKE,(a6) */
        word(c, MB5_WAKE_BIT);
        word(c, 0x6606);                         /* bne step() */
    }
    word(c, 0x0816);                             /* btst #BREAK,(a6) */
    word(c, MB5_BREAK_BIT);
    word(c, 0x6700 | (pc >= -128 && pc <= 127 ? 4 : 8));   /* beq over step() */
    step(c, pc);
}

/* Returns 1 if the code does not go on behind itself. */
static int operation(struct comp *c, long pc)
{
    const int32_t *code = c->p->code + pc;

    switch (MB5_OPERATION(*code)) {
    case MB5_C_STMT:
        statement(c, pc);
        return 0;
    case MB5_C_JUMP:
        if (code[1] >= 0)
            branch(c, ALWAYS, code[1]);
        else
            step_and_jump(c, pc);
        return 1;
    case MB5_C_END: case MB5_C_STOP: case MB5_C_SYSTEM: case MB5_C_JFALSE:
    case MB5_C_GOSUB: case MB5_C_RETURN: case MB5_C_ONGOTO: case MB5_C_ONGOSUB:
    case MB5_C_RESUME: case MB5_C_CONT: case MB5_C_CALL: case MB5_C_CALLF:
    case MB5_C_DISPATCH: case MB5_C_INVOKE:
    case MB5_C_ENDSUB:
    case MB5_C_DEFFN: case MB5_C_FN: case MB5_C_ENDFN: case MB5_C_FORTEST:
    case MB5_C_FORNEXT: case MB5_C_ITEM: case MB5_C_ERROR:
        step_and_jump(c, pc);
        return 1;
    default:
        step(c, pc);
        return 0;
    }
}

/* ------------------------------------------------ registers and stack --- */

enum {
#define CALL(name, routine) CALL_##name,
#include "mb5_calls.def"
#undef CALL
    CALLS
};

static int is_whole(int type) { return type == '%' || type == '&'; }
static int is_real(int type) { return type == '!' || type == '#'; }

/* Size bits of most instructions. */
static unsigned size_bits(int type) { return type == '%' ? 0x40 : 0x80; }

/* To the general code. */
static void leave(struct comp *c, int condition)
{
    if (c->changed)
        c->bad = 1;
    branch_slow(c, condition, c->start);
}

static int new_register(struct comp *c)
{
    int r;

    for (r = 2; r < 8; r++)
        if (!(c->used & 1U << r)) {
            c->used |= 1U << r;
            return r;
        }
    c->bad = 1;
    return 2;
}

static int new_pair(struct comp *c)
{
    int r;

    for (r = 2; r < 8; r += 2)
        if (!(c->used & 3U << r)) {
            c->used |= 3U << r;
            return r;
        }
    c->bad = 1;
    return 2;
}

static void free_entry(struct comp *c, const struct entry *e)
{
    if (e->kind == REGISTER || e->kind == ADDRESS)
        c->used &= ~((e->kind == REGISTER && e->type == '#' ? 3U : 1U) << e->reg);
}

/* A routine of the runtime. */
static void call(struct comp *c, int routine)
{
    word(c, 0x4EAC);                             /* jsr d16(a4) */
    word(c, (unsigned)(6 * (routine - CALLS)) & 0xFFFF);
}

static void push_entry(struct comp *c, const struct entry *e)
{
    if (c->top >= 6)
        c->bad = 1;
    else
        c->stack[c->top++] = *e;
}

static void push(struct comp *c, int kind, int type, long value, int reg)
{
    struct entry e;

    e.kind = kind;
    e.type = (char)type;
    e.value = value;
    e.low = 0;
    e.reg = reg;
    push_entry(c, &e);
}

static struct entry pop(struct comp *c)
{
    static const struct entry none = {CONSTANT, '%', 0, 0, 0};

    if (!c->top) {
        c->bad = 1;
        return none;
    }
    return c->stack[--c->top];
}

/* The address of a parameter of a SUB to a0; needs d0. */
static void parameter(struct comp *c, long v)
{
    long offset = v * MB5_SLOT_SIZE;

    word(c, 0x41EA);                             /* lea VALUE(a2),a0 */
    word(c, (unsigned)offset + MB5_SLOT_VALUE);
    word(c, 0x202A);                             /* move.l REF(a2),d0 */
    word(c, (unsigned)offset);
    word(c, 0x6702);                             /* beq over it */
    word(c, 0x2040);                             /* move.l d0,a0 */
}

/* Instruction with the operand e as its source, in the size of its type, but
 * not for DOUBLE. A parameter of a SUB needs a0 and d0. */
static void with_source(struct comp *c, unsigned instruction, const struct entry *e)
{
    long offset;

    switch (e->kind) {
    case REGISTER: case ADDRESS:
        word(c, instruction | (unsigned)e->reg);
        break;
    case CONSTANT:
        word(c, instruction | 0x3C);
        if (e->type == '%')
            word(c, (unsigned)e->value & 0xFFFF);
        else
            address(c, e->value);
        break;
    case VARIABLE:
        offset = e->value * MB5_SLOT_SIZE;
        if (c->var[e->value] & PARAMETER) {
            parameter(c, e->value);
            word(c, instruction | 0x10);
        } else {
            word(c, instruction | 0x2A);
            word(c, (unsigned)offset + MB5_SLOT_VALUE);
        }
    }
}

/* A DOUBLE to dr and the next one, or for r = 8 to a0 and a1. */
static void move_double(struct comp *c, const struct entry *e, int r)
{
    unsigned high = r == 8 ? 0x2040 : 0x2000 | (unsigned)r << 9;
    unsigned low = high + 0x0200, offset;

    switch (e->kind) {
    case REGISTER: case ADDRESS:
        word(c, high | (unsigned)e->reg);
        word(c, low | (unsigned)(e->reg + 1));
        break;
    case CONSTANT:
        if (r == 8) {
            word(c, high | 0x3C);
            address(c, e->value);
            word(c, low | 0x3C);
            address(c, e->low);
        } else {
            set(c, r, e->value);
            set(c, r + 1, e->low);
        }
        break;
    case VARIABLE:
        if (c->var[e->value] & PARAMETER) {
            parameter(c, e->value);
            word(c, low | 0x28);                 /* move.l 4(a0),low */
            word(c, 4);
            word(c, high | 0x10);
        } else {
            offset = (unsigned)(e->value * MB5_SLOT_SIZE) + MB5_SLOT_VALUE;
            word(c, high | 0x2A);
            word(c, offset);
            word(c, low | 0x2A);
            word(c, offset + 4);
        }
    }
}

static void to_register(struct comp *c, struct entry *e)
{
    int r;

    if (e->kind == REGISTER)
        return;
    if (e->type == '#') {
        r = new_pair(c);
        move_double(c, e, r);
        e->kind = REGISTER;
        e->reg = r;
        return;
    }
    r = new_register(c);
    if (e->kind == CONSTANT && e->value >= -128 && e->value <= 127)
        set(c, r, e->value);
    else
        with_source(c, (e->type == '%' ? 0x3000 : 0x2000) | (unsigned)r << 9, e);
    e->kind = REGISTER;
    e->reg = r;
}

/* INTEGER to LONG */
static void widen(struct comp *c, struct entry *e)
{
    if (e->type == '&')
        return;
    if (e->kind != CONSTANT) {
        to_register(c, e);
        word(c, 0x48C0 | (unsigned)e->reg);      /* ext.l */
    }
    e->type = '&';
}

/* Is the number in register r an INTEGER? Otherwise out of here. */
static void check_integer(struct comp *c, int r)
{
    word(c, 0x3000 | (unsigned)r);               /* move.w dr,d0 */
    word(c, 0x48C0);                             /* ext.l d0 */
    word(c, 0xB080 | (unsigned)r);               /* cmp.l dr,d0 */
    leave(c, NE);
}

static void narrow(struct comp *c, struct entry *e)
{
    if (e->type == '%')
        return;
    if (e->kind == CONSTANT) {
        if (e->value < -32768 || e->value > 32767)
            c->bad = 1;
    } else {
        to_register(c, e);
        check_integer(c, e->reg);
    }
    e->type = '%';
}

/* ------------------------------------------------------- conversions --- */

static double real_of(const struct entry *e)
{
    uint32_t n;
    uint64_t l;
    float f;
    double d;

    if (is_whole(e->type))
        return (double)e->value;
    if (e->type == '!') {
        n = (uint32_t)e->value;
        memcpy(&f, &n, sizeof f);
        return f;
    }
    l = (uint64_t)(uint32_t)e->value << 32 | (uint32_t)e->low;
    memcpy(&d, &l, sizeof d);
    return d;
}

/* A constant gets another type, if the result is a usual number. */
static void convert_constant(struct comp *c, struct entry *e, int type)
{
    double d = real_of(e), r;
    uint32_t n;
    uint64_t l;
    float f;

    if (is_whole(type)) {
        r = floor(d + .5);
        if (r - d == .5 && fmod(r, 2) != 0)
            r -= 1;
        if (!(fabs(r) <= (type == '%' ? 32767.0 : 2147483647.0))) {
            c->bad = 1;
            r = 0;
        }
        e->value = (long)r;
    } else if (type == '!') {
        if (d && !(fabs(d) < 3.4e38 && fabs(d) > 1.2e-38)) {
            c->bad = 1;
            d = 0;
        }
        f = (float)d;
        memcpy(&n, &f, sizeof n);
        e->value = (int32_t)n;
    } else {
        memcpy(&l, &d, sizeof l);
        e->value = (int32_t)(uint32_t)(l >> 32);
        e->low = (int32_t)(uint32_t)l;
    }
    e->type = (char)type;
}

/* e to d0 or d0/d1, an INTEGER as LONG */
static void to_first(struct comp *c, const struct entry *e)
{
    if (e->type == '#') {
        move_double(c, e, 0);
    } else {
        with_source(c, e->type == '%' ? 0x3000 : 0x2000, e);
        if (e->type == '%')
            word(c, 0x48C0);                     /* ext.l d0 */
    }
    free_entry(c, e);
}

/* The result of a routine, from d0 or d0/d1. */
static struct entry result(struct comp *c, int type)
{
    struct entry e;

    e.kind = REGISTER;
    e.type = (char)type;
    e.value = e.low = 0;
    e.reg = type == '#' ? new_pair(c) : new_register(c);
    word(c, 0x2000 | (unsigned)e.reg << 9);      /* move.l d0,dr */
    if (type == '#')
        word(c, 0x2001 | (unsigned)(e.reg + 1) << 9);
    return e;
}

static void convert(struct comp *c, struct entry *e, int type)
{
    int from = e->type, routine;

    if (from == type)
        return;
    if (e->kind == ADDRESS || from == '$' || type == '$') {
        c->bad = 1;
        return;
    }
    if (e->kind == CONSTANT) {
        convert_constant(c, e, type);
        return;
    }
    if (is_whole(from) && is_whole(type)) {
        if (type == '%')
            narrow(c, e);
        else
            widen(c, e);
        return;
    }
    to_first(c, e);
    if (is_whole(type))
        routine = from == '!' ? CALL_S_TO_L : CALL_D_TO_L;
    else if (type == '!')
        routine = from == '#' ? CALL_D_TO_S : CALL_L_TO_S;
    else
        routine = from == '!' ? CALL_S_TO_D : CALL_L_TO_D;
    call(c, routine);
    if (!is_whole(from))
        leave(c, CS);
    *e = result(c, is_whole(type) ? '&' : type);
    if (type == '%')
        narrow(c, e);
}

/* Operands of an operation with whole numbers. */
static void same_size(struct comp *c, struct entry *a, struct entry *b)
{
    if (a->type != b->type || !is_whole(a->type)) {
        convert(c, a, '&');
        convert(c, b, '&');
    }
}

/* ------------------------------------------------------ calculations --- */

static void push_register(struct comp *c, const struct entry *e)
{
    push(c, REGISTER, e->type, 0, e->reg);
}

/* Type both operands are converted to, as in mb5_vm.c. */
static int common_type(int a, int b)
{
    if (a == '#' || b == '#' || (a == '&' && b == '!') || (a == '!' && b == '&'))
        return '#';
    return a == '!' || b == '!' ? '!' : a == '&' || b == '&' ? '&' : '%';
}

/* Both SINGLE or both DOUBLE: a to d0 (/d1), b to d1 (a0/a1). */
static void to_both(struct comp *c, struct entry *a, struct entry *b)
{
    if (a->kind == VARIABLE && c->var[a->value] & PARAMETER)
        to_register(c, a);                       /* would need d0 and a0 */
    if (b->type == '#')
        move_double(c, b, 8);
    else if (b->kind == CONSTANT)
        set(c, 1, b->value);
    else
        with_source(c, 0x2200, b);               /* move.l b,d1 */
    free_entry(c, b);
    to_first(c, a);
}

/* + - * / ^ with SINGLE and DOUBLE */
static void calculate(struct comp *c, int op)
{
    struct entry b = pop(c), a = pop(c);
    int type = common_type(a.type, b.type), routine, with;

    if (type == '%')
        type = '!';
    else if (type == '&')
        type = '#';
    with = op == MB5_C_POWER ? '#' : type;
    convert(c, &a, with);
    convert(c, &b, with);
    if (c->bad)
        return;
    to_both(c, &a, &b);
    switch (op) {
    case MB5_C_ADD: routine = CALL_S_ADD; break;
    case MB5_C_SUB: routine = CALL_S_SUB; break;
    case MB5_C_MUL: routine = CALL_S_MUL; break;
    case MB5_C_DIV: routine = CALL_S_DIV; break;
    default:        routine = CALL_POWER;
    }
    if (with == '#' && op != MB5_C_POWER)
        routine += CALL_D_ADD - CALL_S_ADD;
    call(c, routine);
    leave(c, CS);
    a = result(c, with);
    convert(c, &a, type);
    push_entry(c, &a);
}

static int both_whole(const struct comp *c)
{
    return c->top >= 2 && is_whole(c->stack[c->top - 1].type) &&
           is_whole(c->stack[c->top - 2].type);
}

/* SINGLE and DOUBLE */
static void change_sign(struct comp *c)
{
    struct entry e = pop(c);

    if (e.kind == CONSTANT) {
        if (e.value)
            e.value = (int32_t)((uint32_t)e.value ^ 0x80000000U);
    } else {
        to_register(c, &e);
        word(c, 0x4A80 | (unsigned)e.reg);       /* tst.l dr */
        word(c, 0x6704);                         /* beq over it: no -0 */
        word(c, 0x0840 | (unsigned)e.reg);       /* bchg #31,dr */
        word(c, 31);
    }
    push_entry(c, &e);
}

static void function(struct comp *c, int keyword, int count)
{
    struct entry e;
    int type;

    if (keyword == MB5_K_RND) {
        if (count) {
            e = pop(c);
            if (e.kind != CONSTANT || !(real_of(&e) > 0)) {
                c->bad = 1;
                return;
            }
        }
        c->random = 1;
        call(c, CALL_RANDOM);
        e = result(c, '#');
        push_entry(c, &e);
        return;
    }
    if (count != 1) {
        c->bad = 1;
        return;
    }
    e = pop(c);
    type = e.type;
    if (e.kind == ADDRESS || type == '$') {
        c->bad = 1;
        return;
    }
    switch (keyword) {
    case MB5_K_CINT: convert(c, &e, '%'); break;
    case MB5_K_CLNG: convert(c, &e, '&'); break;
    case MB5_K_CSNG: convert(c, &e, '!'); break;
    case MB5_K_CDBL: convert(c, &e, '#'); break;
    case MB5_K_ABS:
        to_register(c, &e);
        if (is_whole(type)) {
            word(c, 0x4A00 | size_bits(type) | (unsigned)e.reg);   /* tst */
            word(c, 0x6A02);                     /* bpl over it */
            word(c, 0x4400 | size_bits(type) | (unsigned)e.reg);   /* neg */
            leave(c, VS);
        } else {
            word(c, 0x0880 | (unsigned)e.reg);   /* bclr #31,dr */
            word(c, 31);
        }
        break;
    case MB5_K_INT: case MB5_K_FIX:
        if (is_whole(type))
            break;
        to_first(c, &e);
        if (type == '!') {
            call(c, keyword == MB5_K_INT ? CALL_S_INT : CALL_S_FIX);
        } else {
            word(c, 0x307C);                     /* move.w #keyword,a0 */
            word(c, (unsigned)keyword);
            call(c, CALL_MATH);
        }
        e = result(c, type);
        break;
    case MB5_K_SIN: case MB5_K_COS: case MB5_K_TAN: case MB5_K_ATN:
    case MB5_K_EXP: case MB5_K_LOG: case MB5_K_SQR: case MB5_K_SGN:
        convert(c, &e, '#');
        if (c->bad)
            break;
        to_first(c, &e);
        word(c, 0x207C);                         /* move.l #keyword,a0 */
        address(c, keyword | (type == '#' ? 0x10000L : 0));
        call(c, CALL_MATH);
        leave(c, CS);
        e = result(c, '#');
        if (keyword == MB5_K_SGN)
            convert(c, &e, '%');
        else if (type != '#')
            convert(c, &e, '!');
        break;
    default:
        c->bad = 1;
    }
    push_entry(c, &e);
}

/* Nothing behind this leaves: RND need not be taken back any more. */
static void keep_random(struct comp *c)
{
    if (c->random) {
        word(c, 0x42AD);                         /* clr.l UNDO(a5) */
        word(c, MB5_HOT_UNDO);
    }
}

static void sum(struct comp *c, int op)
{
    struct entry b = pop(c), a = pop(c), t;

    same_size(c, &a, &b);
    if (op == MB5_C_ADD && a.kind != REGISTER && b.kind == REGISTER) {
        t = a;
        a = b;
        b = t;
    }
    to_register(c, &a);
    if (b.kind == CONSTANT && b.value >= 1 && b.value <= 8)
        word(c, (op == MB5_C_ADD ? 0x5000 : 0x5100) | ((unsigned)b.value & 7) << 9 |
                size_bits(a.type) | (unsigned)a.reg);              /* addq */
    else
        with_source(c, (op == MB5_C_ADD ? 0xD000 : 0x9000) |
                       (unsigned)a.reg << 9 | size_bits(a.type), &b);
    leave(c, VS);
    free_entry(c, &b);
    push_register(c, &a);
}

static void times(struct comp *c)
{
    struct entry b = pop(c), a = pop(c), t;

    same_size(c, &a, &b);
    if (a.kind != REGISTER && b.kind == REGISTER) {
        t = a;
        a = b;
        b = t;
    }
    to_register(c, &a);
    if (a.type == '&' && c->target->cpu != MB5_68000) {
        with_source(c, 0x2000, &b);              /* move.l b,d0 */
        word(c, 0x4C00);                         /* muls.l d0,da */
        word(c, (unsigned)a.reg << 12 | 0x0800);
        leave(c, VS);
    } else {
        int wide = a.type == '&';

        if (wide) {                              /* only if both are small */
            to_register(c, &b);
            check_integer(c, a.reg);
            check_integer(c, b.reg);
        }
        with_source(c, 0xC1C0 | (unsigned)a.reg << 9, &b);         /* muls.w */
        if (!wide)
            check_integer(c, a.reg);
    }
    free_entry(c, &b);
    push_register(c, &a);
}

/* \ and MOD */
static void divide(struct comp *c, int modulo)
{
    struct entry b = pop(c), a = pop(c);
    int wide;

    if (modulo) {
        convert(c, &a, '%');
        convert(c, &b, '%');
    } else {
        same_size(c, &a, &b);
    }
    wide = a.type == '&';
    to_register(c, &a);
    if (b.kind == CONSTANT ? !b.value : 1) {
        to_register(c, &b);
        word(c, 0x4A00 | size_bits(b.type) | (unsigned)b.reg);     /* tst */
        leave(c, EQ);
    }
    if (wide && (b.kind != CONSTANT || b.value == -1)) {
        /* -2147483648 \ -1: not every emulator reports the overflow */
        with_source(c, 0x2000, &b);              /* move.l b,d0 */
        word(c, 0x5280);                         /* addq.l #1,d0 */
        leave(c, EQ);
    }
    if (wide && c->target->cpu != MB5_68000) {
        with_source(c, 0x2000, &b);              /* move.l b,d0 */
        word(c, 0x4C40);                         /* divs.l d0,da */
        word(c, (unsigned)a.reg << 12 | 0x0800 | (unsigned)a.reg);
        leave(c, VS);
    } else {
        if (wide) {
            to_register(c, &b);
            check_integer(c, b.reg);
        } else {
            word(c, 0x48C0 | (unsigned)a.reg);   /* ext.l */
        }
        with_source(c, 0x81C0 | (unsigned)a.reg << 9, &b);         /* divs.w */
        leave(c, VS);
        if (modulo)
            word(c, 0x4840 | (unsigned)a.reg);   /* swap */
        else if (wide)
            word(c, 0x48C0 | (unsigned)a.reg);
    }
    free_entry(c, &b);
    push_register(c, &a);
}

/* MOD with at least one LONG. The 68000 leaves it to the interpreter. */
static void wide_modulo(struct comp *c)
{
    struct entry b = pop(c), a = pop(c);
    int rest;

    if (c->target->cpu == MB5_68000) {
        c->bad = 1;
        return;
    }
    convert(c, &a, '&');
    convert(c, &b, '&');
    to_register(c, &a);
    to_register(c, &b);
    word(c, 0x4A80 | (unsigned)b.reg);           /* tst.l */
    leave(c, EQ);
    with_source(c, 0x2000, &b);                  /* move.l b,d0 */
    word(c, 0x5280);                             /* addq.l #1,d0: see divide() */
    leave(c, EQ);
    rest = new_register(c);
    word(c, 0x4C40 | (unsigned)b.reg);           /* divsl.l db,dr:da */
    word(c, (unsigned)a.reg << 12 | 0x0800 | (unsigned)rest);
    free_entry(c, &b);
    c->used &= ~(1U << a.reg);
    push(c, REGISTER, '&', 0, rest);
}

static void logic(struct comp *c, int op)
{
    struct entry b = pop(c), a = pop(c);
    unsigned size;

    same_size(c, &a, &b);
    size = size_bits(a.type);
    to_register(c, &a);
    switch (op) {
    case MB5_C_AND:
        with_source(c, 0xC000 | (unsigned)a.reg << 9 | size, &b);
        break;
    case MB5_C_IMP:                              /* NOT a OR b */
        word(c, 0x4600 | size | (unsigned)a.reg);
        /* fall through */
    case MB5_C_OR:
        with_source(c, 0x8000 | (unsigned)a.reg << 9 | size, &b);
        break;
    default:
        to_register(c, &b);
        word(c, 0xB100 | (unsigned)b.reg << 9 | size | (unsigned)a.reg);  /* eor */
        if (op == MB5_C_EQV)
            word(c, 0x4600 | size | (unsigned)a.reg);
    }
    free_entry(c, &b);
    push_register(c, &a);
}

static int condition_of(int op)
{
    switch (op) {
    case MB5_C_EQ: return EQ;
    case MB5_C_NE: return NE;
    case MB5_C_LT: return LT;
    case MB5_C_GT: return GT;
    case MB5_C_LE: return LE;
    }
    return GE;
}

/* last: of its region */
static void compare(struct comp *c, int last)
{
    struct entry b = pop(c), a = pop(c);
    int type = common_type(a.type, b.type);

    if (is_real(type)) {
        convert(c, &a, type);
        convert(c, &b, type);
        if (c->bad)
            return;
        if (last)
            keep_random(c);
        to_both(c, &a, &b);
        call(c, type == '!' ? CALL_S_CMP : CALL_D_CMP);
        return;
    }
    same_size(c, &a, &b);
    to_register(c, &a);
    if (last)
        keep_random(c);
    if (b.kind == CONSTANT && !b.value)
        word(c, 0x4A00 | size_bits(a.type) | (unsigned)a.reg);     /* tst */
    else
        with_source(c, 0xB000 | (unsigned)a.reg << 9 | size_bits(a.type), &b);
    free_entry(c, &a);
    free_entry(c, &b);
}

/* ------------------------------------------------ variables and arrays --- */

static int fast_variable(const struct comp *c, long v)
{
    return c->p->var[v].type != '$' &&
           v * MB5_SLOT_SIZE + MB5_SLOT_VALUE <= 32767;
}

/* move e to the variable, which has the same type */
static void move_to_variable(struct comp *c, struct entry *e, long v)
{
    long offset = v * MB5_SLOT_SIZE;
    unsigned move = e->type == '%' ? 0x3000 : 0x2000;

    if (c->var[v] & PARAMETER) {
        to_register(c, e);
        parameter(c, v);
        if (e->type == '#') {
            word(c, 0x20C0 | (unsigned)e->reg);  /* move.l dr,(a0)+ */
            word(c, 0x2080 | (unsigned)(e->reg + 1));
        } else {
            word(c, move | 0x0080 | (unsigned)e->reg);
        }
    } else if (e->type == '#') {
        to_register(c, e);
        word(c, 0x2540 | (unsigned)e->reg);      /* move.l dr,VALUE(a2) */
        word(c, (unsigned)offset + MB5_SLOT_VALUE);
        word(c, 0x2540 | (unsigned)(e->reg + 1));
        word(c, (unsigned)offset + MB5_SLOT_VALUE + 4);
    } else {
        if (e->kind == VARIABLE && c->var[e->value] & PARAMETER)
            to_register(c, e);
        if (e->kind == CONSTANT && !e->value)
            word(c, 0x422A | size_bits(e->type));                  /* clr */
        else
            with_source(c, move | 0x0540, e);
        word(c, (unsigned)offset + MB5_SLOT_VALUE);
    }
    c->changed = 1;
}

static void store(struct comp *c, long v)
{
    struct entry e = pop(c);
    int i;

    if (!fast_variable(c, v) || e.kind == ADDRESS) {
        c->bad = 1;
        return;
    }
    if (!c->bad && c->var[v] & ONCE && e.kind == CONSTANT) {
        convert_constant(c, &e, c->p->var[v].type);
        if (c->bad)
            return;
        c->known[v] = e;
        c->var[v] |= KNOWN;
    }
    convert(c, &e, c->p->var[v].type);
    for (i = 0; i < c->top; i++)                 /* their old values count */
        if (c->stack[i].kind == VARIABLE)
            to_register(c, &c->stack[i]);
    if (c->var[v] & SWAPPED) {
        word(c, 0x257C);                         /* move.l #1,USED(a2) */
        address(c, 1);
        word(c, (unsigned)(v * MB5_SLOT_SIZE + 4));
    }
    move_to_variable(c, &e, v);
    free_entry(c, &e);
    keep_random(c);
}

/* The indexes on the stack become the address in a0. Returns a register that
 * was theirs and is still in use. */
static int element(struct comp *c, const int32_t *code)
{
    struct entry i[3];
    long v = code[1];
    int dims = (int)code[2], k, type = c->p->var[v].type;
    unsigned r, sum = 0;

    if (dims < 1 || dims > 3 || dims > c->top || !fast_variable(c, v) ||
        c->var[v] & PARAMETER) {
        c->bad = 1;
        return 2;
    }
    for (k = dims - 1; k >= 0; k--) {
        i[k] = pop(c);
        convert(c, &i[k], '&');
        to_register(c, &i[k]);
    }
    word(c, 0x202A);                             /* move.l array(a2),d0 */
    word(c, (unsigned)(v * MB5_SLOT_SIZE) + MB5_SLOT_VALUE);
    leave(c, EQ);
    word(c, 0x2040);                             /* move.l d0,a0 */
    if (c->var[v] & CHECK_DIMS) {
        word(c, 0x0CA8);                         /* cmp.l #dims,DIMS(a0) */
        address(c, dims);
        word(c, ARRAY_DIMS);
        leave(c, NE);
    }
    word(c, 0x2268);                             /* move.l UPPER(a0),a1 */
    word(c, ARRAY_UPPER);
    for (k = dims - 1; k >= 0; k--) {            /* the first one runs fastest */
        r = (unsigned)i[k].reg;
        word(c, (k ? 0xB0A9 : 0xB091) | r << 9); /* cmp.l 4k(a1),dr */
        if (k)
            word(c, (unsigned)k * 4);
        if (c->base) {
            leave(c, GT);
            word(c, 0x90A8 | r << 9);            /* sub.l BASE(a0),dr */
            word(c, ARRAY_BASE);
            leave(c, LT);
        } else {
            leave(c, HI);                        /* finds negative ones, too */
        }
        if (k == dims - 1) {
            sum = r;
            continue;
        }
        word(c, k ? 0x2029 : 0x2011);            /* move.l 4k(a1),d0 */
        if (k)
            word(c, (unsigned)k * 4);
        word(c, 0x5280);                         /* addq.l #1,d0 */
        if (c->base) {
            word(c, 0x90A8);                     /* sub.l BASE(a0),d0 */
            word(c, ARRAY_BASE);
        }
        if (c->target->cpu != MB5_68000) {
            word(c, 0x4C00);                     /* muls.l d0,sum */
            word(c, sum << 12 | 0x0800);
        } else {
            word(c, 0x0C80);                     /* cmp.l #65536,d0 */
            address(c, 65536);
            leave(c, CC);
            word(c, 0x0C80 | sum);
            address(c, 65536);
            leave(c, CC);
            word(c, 0xC0C0 | sum << 9);          /* mulu d0,sum */
        }
        word(c, 0xD080 | sum << 9 | r);          /* add.l dr,sum */
        free_entry(c, &i[k]);
    }
    if (type == '%')
        word(c, 0xD080 | sum << 9 | sum);        /* add.l sum,sum */
    else
        word(c, (type == '#' ? 0xE788 : 0xE588) | sum);            /* lsl.l */
    word(c, 0x2068);                             /* move.l DATA(a0),a0 */
    word(c, ARRAY_DATA);
    word(c, 0xD1C0 | sum);                       /* add.l sum,a0 */
    return (int)sum;
}

static void assign(struct comp *c)
{
    struct entry e = pop(c), to = pop(c);
    unsigned move;

    if (to.kind != ADDRESS || e.kind == ADDRESS) {
        c->bad = 1;
        return;
    }
    convert(c, &e, to.type);
    if (e.type == '#')
        to_register(c, &e);
    if (e.kind == VARIABLE && c->var[e.value] & PARAMETER)
        to_register(c, &e);
    move = e.type == '%' ? 0x3000 : 0x2000;
    word(c, 0x2040 | (unsigned)to.reg);          /* move.l dt,a0 */
    if (e.type == '#') {
        word(c, 0x20C0 | (unsigned)e.reg);       /* move.l dr,(a0)+ */
        word(c, 0x2080 | (unsigned)(e.reg + 1));
    } else if (e.kind == CONSTANT && !e.value) {
        word(c, 0x4210 | size_bits(e.type));     /* clr (a0) */
    } else {
        with_source(c, move | 0x0080, &e);
    }
    c->changed = 1;
    free_entry(c, &e);
    free_entry(c, &to);
    keep_random(c);
}

/* -------------------------------------------------------------- loops --- */

static struct entry variable(const struct comp *c, long v)
{
    struct entry e;

    if (c->var[v] & KNOWN)
        return c->known[v];
    e.type = c->p->var[v].type;
    e.reg = 0;
    e.kind = VARIABLE;
    e.value = v;
    e.low = 0;
    return e;
}

static int fast_loop(const struct comp *c, const int32_t *test)
{
    int type = c->p->var[test[1]].type;

    return fast_variable(c, test[1]) && fast_variable(c, test[2]) &&
           fast_variable(c, test[3]) && c->p->var[test[2]].type == type &&
           c->p->var[test[3]].type == type;
}

/* Like loop_test() for SINGLE and DOUBLE; v is the loop variable. */
static void real_loop_test(struct comp *c, const int32_t *test, struct entry v,
                           long body, long next)
{
    struct entry limit = variable(c, test[2]), by = variable(c, test[3]);
    int over = by.kind == CONSTANT && real_of(&by) < 0 ? LT : GT;
    int is_single = v.type == '!';

    to_both(c, &v, &limit);
    if (by.kind == CONSTANT) {
        call(c, is_single ? CALL_S_CMP : CALL_D_CMP);
    } else {
        word(c, 0x242A);                         /* move.l step,d2 */
        word(c, (unsigned)(test[3] * MB5_SLOT_SIZE) + MB5_SLOT_VALUE);
        call(c, is_single ? CALL_S_LOOP : CALL_D_LOOP);
    }
    if (next == body) {
        branch(c, over, test[4]);
        return;
    }
    branch(c, over == GT ? LE : GE, body);
    if (next != test[4])
        branch(c, ALWAYS, test[4]);
}

static void real_loop_end(struct comp *c, const int32_t *test, long body, long next)
{
    struct entry v = variable(c, test[1]), by = variable(c, test[3]);
    int type = v.type;

    to_both(c, &v, &by);
    call(c, type == '!' ? CALL_S_ADD : CALL_D_ADD);
    leave(c, CS);
    v = result(c, type);
    move_to_variable(c, &v, test[1]);
    real_loop_test(c, test, v, body, next);
}

/* The loop variable is in d1: out of the loop, or into it. */
static void loop_test(struct comp *c, const int32_t *test, long body, long next)
{
    struct entry limit = variable(c, test[2]), by = variable(c, test[3]);
    unsigned size = size_bits(limit.type);

    if (by.kind == CONSTANT) {
        with_source(c, 0xB200 | size, &limit);   /* cmp limit,d1 */
        if (next == body) {
            branch(c, by.value < 0 ? LT : GT, test[4]);
            return;
        }
        branch(c, by.value < 0 ? GE : LE, body);
        if (next != test[4])
            branch(c, ALWAYS, test[4]);
        return;
    }
    /* d1 and the limit change places for a negative step */
    with_source(c, limit.type == '%' ? 0x3400 : 0x2400, &limit);   /* ,d2 */
    with_source(c, limit.type == '%' ? 0x3000 : 0x2000, &by);      /* ,d0 */
    word(c, 0x6C02);                             /* bge over it */
    word(c, 0xC342);                             /* exg d1,d2 */
    word(c, 0xB202 | size);                      /* cmp d2,d1 */
    branch(c, GT, test[4]);
    if (next != body)
        branch(c, ALWAYS, body);
}

static void loop_start(struct comp *c, long pc)
{
    const int32_t *code = c->p->code + pc;
    struct entry v;

    if (!fast_loop(c, code)) {
        c->bad = 1;
        return;
    }
    v = variable(c, code[1]);
    if (is_real(v.type)) {
        real_loop_test(c, code, v, behind(c, pc), behind(c, pc));
        return;
    }
    with_source(c, v.type == '%' ? 0x3200 : 0x2200, &v);           /* ,d1 */
    loop_test(c, code, behind(c, pc), behind(c, pc));
}

static void loop_end(struct comp *c, long pc)
{
    const int32_t *code = c->p->code + pc, *test = c->p->code + code[3];
    struct entry v, by;

    if (MB5_OPERATION(*test) != MB5_C_FORTEST || test[1] != code[1] ||
        test[3] != code[2] || !fast_loop(c, test)) {
        c->bad = 1;
        return;
    }
    v = variable(c, code[1]);
    if (is_real(v.type)) {
        real_loop_end(c, test, behind(c, code[3]), behind(c, pc));
        return;
    }
    by = variable(c, code[2]);
    with_source(c, v.type == '%' ? 0x3200 : 0x2200, &v);           /* ,d1 */
    if (by.kind == CONSTANT && by.value >= 1 && by.value <= 8)
        word(c, 0x5001 | ((unsigned)by.value & 7) << 9 | size_bits(v.type));
    else
        with_source(c, 0xD200 | size_bits(v.type), &by);           /* add ,d1 */
    leave(c, VS);
    v.kind = REGISTER;
    v.reg = 1;
    move_to_variable(c, &v, code[1]);
    loop_test(c, test, behind(c, code[3]), behind(c, pc));
}

/* ------------------------------------------------------------ regions --- */

/* One operation as fast code. Returns the place behind it. */
static long fast(struct comp *c, long pc)
{
    const int32_t *code = c->p->code + pc;
    int op = MB5_OPERATION(*code), r, next_op, fused;
    long next = behind(c, pc);
    struct entry e;

    switch (op) {
    case MB5_C_INTEGER: case MB5_C_LONG:
        push(c, CONSTANT, op == MB5_C_INTEGER ? '%' : '&', code[1], 0);
        break;
    case MB5_C_SINGLE:
        push(c, CONSTANT, '!', code[1], 0);
        break;
    case MB5_C_DOUBLE:
        push(c, CONSTANT, '#', code[1], 0);
        c->stack[c->top - 1].low = code[2];
        break;
    case MB5_C_FUNCTION:
        function(c, (int)code[1], (int)code[2]);
        break;
    case MB5_C_LOAD:
        if (fast_variable(c, code[1]))
            push(c, VARIABLE, c->p->var[code[1]].type, code[1], 0);
        else
            c->bad = 1;
        break;
    case MB5_C_STORE:
        store(c, code[1]);
        break;
    case MB5_C_ELEMENT:
        r = element(c, code);
        e.type = c->p->var[code[1]].type;
        if (e.type == '#') {
            c->used &= ~(1U << r);
            r = new_pair(c);
            word(c, 0x2018 | (unsigned)r << 9);  /* move.l (a0)+,dr */
            word(c, 0x2010 | (unsigned)(r + 1) << 9);
            push(c, REGISTER, '#', 0, r);
            break;
        }
        word(c, (e.type == '%' ? 0x3010 : 0x2010) | (unsigned)r << 9);
        push(c, REGISTER, e.type, 0, r);
        break;
    case MB5_C_REFELEMENT:
        r = element(c, code);
        word(c, 0x2008 | (unsigned)r << 9);      /* move.l a0,dr */
        push(c, ADDRESS, c->p->var[code[1]].type, 0, r);
        break;
    case MB5_C_ASSIGN:
        assign(c);
        break;
    case MB5_C_CONVERT:
        e = pop(c);
        if (e.kind == ADDRESS)
            c->bad = 1;
        else
            convert(c, &e, (int)code[1]);
        push_entry(c, &e);
        break;
    case MB5_C_NEG:
        if (c->top && is_real(c->stack[c->top - 1].type)) {
            change_sign(c);
            break;
        }
        e = pop(c);
        if (e.kind == CONSTANT && e.value > -32768) {
            push(c, CONSTANT, e.type, -e.value, 0);
            break;
        }
        to_register(c, &e);
        word(c, 0x4400 | size_bits(e.type) | (unsigned)e.reg);
        leave(c, VS);
        push_register(c, &e);
        break;
    case MB5_C_NOT:
        e = pop(c);
        convert(c, &e, '%');
        to_register(c, &e);
        word(c, 0x4640 | (unsigned)e.reg);
        push_register(c, &e);
        break;
    case MB5_C_ADD: case MB5_C_SUB:
        if (both_whole(c))
            sum(c, op);
        else
            calculate(c, op);
        break;
    case MB5_C_MUL:
        if (both_whole(c))
            times(c);
        else
            calculate(c, op);
        break;
    case MB5_C_DIV: case MB5_C_POWER:
        calculate(c, op);
        break;
    case MB5_C_INTDIV: case MB5_C_MOD:
        divide(c, op == MB5_C_MOD);
        break;
    case MB5_C_WIDEMOD:
        if (c->top >= 2 && c->stack[c->top - 1].type == '%' &&
            c->stack[c->top - 2].type == '%')
            divide(c, 1);
        else
            wide_modulo(c);
        break;
    case MB5_C_WIDENOT:
        e = pop(c);
        if (e.type != '%')
            convert(c, &e, '&');
        to_register(c, &e);
        word(c, (e.type == '%' ? 0x4640 : 0x4680) | (unsigned)e.reg);
        push_register(c, &e);
        break;
    case MB5_C_AND: case MB5_C_OR: case MB5_C_XOR: case MB5_C_EQV: case MB5_C_IMP:
        logic(c, op);
        break;
    case MB5_C_EQ: case MB5_C_NE: case MB5_C_LT: case MB5_C_GT: case MB5_C_LE:
    case MB5_C_GE:
        next_op = next < c->p->size ? MB5_OPERATION(c->p->code[next]) : -1;
        fused = next_op == MB5_C_JFALSE && c->top == 2 &&
                !(c->mark[next] & TARGET);
        compare(c, fused);
        if (fused) {
            branch(c, condition_of(op) ^ 1, c->p->code[next + 1]);
            return behind(c, next);
        }
        /* the registers of the operands are free again, and unchanged yet */
        r = new_register(c);
        word(c, 0x50C0 | (unsigned)condition_of(op) << 8 | (unsigned)r);
        word(c, 0x4880 | (unsigned)r);           /* ext.w */
        push(c, REGISTER, '%', 0, r);
        break;
    case MB5_C_JFALSE:
        e = pop(c);
        if (e.kind == ADDRESS || c->top) {
            c->bad = 1;
            break;
        }
        to_register(c, &e);
        keep_random(c);
        if (is_real(e.type)) {                   /* without the sign */
            word(c, 0xD080 | (unsigned)e.reg << 9 | (unsigned)e.reg);
            if (e.type == '#')
                word(c, 0x8080 | (unsigned)e.reg << 9 | (unsigned)(e.reg + 1));
        } else {
            word(c, 0x4A00 | size_bits(e.type) | (unsigned)e.reg);
        }
        branch(c, EQ, code[1]);
        free_entry(c, &e);
        break;
    case MB5_C_JUMP:
        if (c->top || code[1] < 0)
            c->bad = 1;
        else
            branch(c, ALWAYS, code[1]);
        break;
    case MB5_C_FORTEST:
        loop_start(c, pc);
        break;
    case MB5_C_FORNEXT:
        loop_end(c, pc);
        break;
    default:
        c->bad = 1;
    }
    return next;
}

static void add_detour(struct comp *c, long from, long to, long stmt, int poll)
{
    struct detour *d = &c->detour[c->detours++];

    d->from = from;
    d->to = to;
    d->stmt = stmt;
    d->poll = poll;
    d->random = c->random;
}

/* Fast code from pc on. Returns where it ends, or pc if there is none. */
static long region(struct comp *c, long pc, long stmt)
{
    long size = c->out.size, next = pc;

    c->top = 0;
    c->used = 0;
    c->start = pc;
    c->changed = 0;
    c->random = 0;
    c->bad = 0;
    do {
        next = fast(c, next);
        if (c->top && (next >= c->p->size || c->mark[next] & TARGET))
            c->bad = 1;
    } while (!c->bad && c->top);
    if (c->bad) {
        c->out.size = size;
        return pc;
    }
    c->place[pc] = size;
    add_detour(c, pc, next, stmt, 0);
    return next;
}

/* A whole statement as fast code: it is only noted as the running one when it
 * leaves that. Returns where it ends, or pc. */
static long fast_statement(struct comp *c, long pc)
{
    long size = c->out.size, next = behind(c, pc), end;
    int detours = c->detours;

    if (c->mark[pc] & POLL) {
        word(c, 0x0816);                         /* btst #BREAK,(a6) */
        word(c, MB5_BREAK_BIT);
        branch_slow(c, NE, pc);
        if (c->windows) {                        /* see runtime/amiga/screen.c */
            word(c, 0x0816);                     /* btst #WAKE,(a6) */
            word(c, MB5_WAKE_BIT);
            branch_slow(c, NE, pc);
        }
        add_detour(c, pc, next, -1, 1);
    }
    while (next < c->p->size && MB5_OPERATION(c->p->code[next]) != MB5_C_STMT &&
           MB5_OPERATION(c->p->code[next]) != MB5_C_END) {
        end = region(c, next, pc);
        if (end == next) {
            c->out.size = size;
            c->detours = detours;
            return pc;
        }
        next = end;
    }
    c->place[pc] = size;
    return next;
}

static void detours(struct comp *c)
{
    const struct detour *d;
    long pc;
    int i, gone;

    for (i = 0; i < c->detours; i++) {
        d = &c->detour[i];
        c->slow[d->from] = c->out.size;
        gone = 0;
        if (d->poll && c->events) {
            step_and_jump(c, d->from);
            continue;
        } else if (d->poll) {
            step(c, d->from);
        } else {
            if (d->stmt >= 0)
                note_statement(c, d->stmt);
            if (d->random)
                call(c, CALL_NOT_RANDOM);
            for (pc = d->from; pc < d->to; pc = behind(c, pc)) {
                if (pc != d->from)
                    c->place[pc] = c->out.size;
                gone = operation(c, pc);
            }
        }
        if (!gone)
            /* behind the test for Ctrl-C comes the first region */
            branch(c, ALWAYS, d->to);
    }
}

/* ---------------------------------------------------- the whole program --- */

static void mark(struct comp *c, long from, long to, int always)
{
    if (to >= 0 && to < c->p->size)
        c->mark[to] |= (unsigned char)(TARGET | (always || to <= from ? POLL : 0));
}

/* Collects what the fast code has to know about jumps and variables. */
static void look(struct comp *c)
{
    const struct mb5_program *p = c->p;
    const int32_t *code;
    unsigned char *writes = calloc((size_t)p->vars + 1, 1);
    long pc, i;
    int op, clear = 0;

    if (!writes) {
        c->out.failed = 1;
        return;
    }
    for (i = 0; i < p->subs; i++) {
        mark(c, 0, p->sub[i].pc, 1);
        for (pc = 0; pc < p->sub[i].params; pc++)
            c->var[p->sub[i].first + pc] |= PARAMETER;
    }
    for (i = 0; i < p->vars; i++)
        if (p->var[i].common)
            c->var[i] |= CHECK_DIMS;
    for (pc = 0; pc < p->size; pc = behind(c, pc)) {
        code = p->code + pc;
        op = MB5_OPERATION(*code);
        switch (op) {
        case MB5_C_JUMP: case MB5_C_JFALSE:
            mark(c, pc, code[1], 0);
            break;
        case MB5_C_GOSUB: case MB5_C_RETURN: case MB5_C_ONERROR: case MB5_C_RESUME:
            mark(c, pc, code[1], 1);
            break;
        case MB5_C_GRAPHIC:
            c->windows = 1;
            break;
        case MB5_C_ONEVENT:
            c->windows = c->events = 1;
            mark(c, pc, code[2], 1);
            /* the routine for an error comes at once, not at the next jump */
            for (i = 0; (code[1] & ~MB5_BY_GOTO) == MB5_K_ERROR && i < p->size; i = behind(c, i))
                if (MB5_OPERATION(p->code[i]) == MB5_C_STMT)
                    c->mark[i] |= POLL;
            break;
        case MB5_C_HOOK:                         /* other tasks get their turn */
            c->windows = c->events = 1;
            mark(c, pc, code[1], 1);
            break;
        case MB5_C_ONGOTO: case MB5_C_ONGOSUB:
            for (i = 0; i < code[1]; i++)
                mark(c, pc, code[2 + i], 1);
            break;
        case MB5_C_DEFFN:
            mark(c, pc, code[2], 1);
            break;
        case MB5_C_FORTEST:
            mark(c, pc, code[4], 0);
            mark(c, pc, pc, 1);
            mark(c, pc, behind(c, pc), 1);
            break;
        case MB5_C_FORNEXT:
            mark(c, pc, code[3], 1);
            if (writes[code[1]] < 2)
                writes[code[1]]++;
            break;
        case MB5_C_ITEM:
            mark(c, pc, code[2], 1);
            break;
        case MB5_C_STORE:
            if (writes[code[1]] < 2)
                writes[code[1]]++;
            break;
        case MB5_C_REF:
            writes[code[1]] = 2;
            break;
        case MB5_C_ASSEM:
            for (i = 3; i < code[1]; i += 3)
                writes[code[i + 2]] = 2;
            break;
        case MB5_C_REFARRAY:
            c->var[code[1]] |= CHECK_DIMS;
            break;
        case MB5_C_DIMTO:
            c->base = 1;
            /* fall through */
        case MB5_C_DIM: case MB5_C_VIEW: case MB5_C_ELEMENT: case MB5_C_REFELEMENT:
            if (!c->dims[code[1]])
                c->dims[code[1]] = (int)code[2];
            else if (c->dims[code[1]] != code[2])
                c->var[code[1]] |= CHECK_DIMS;
            break;
        case MB5_C_BASE:
            c->base = 1;
            break;
        case MB5_C_SWAP:
            if (code[1] >= 0)
                c->var[code[1]] |= SWAPPED;
            break;
        case MB5_C_CLEAR:
            clear = 1;
            break;
        }
    }
    /* limits and steps of loops: set once, in front of the loop */
    for (pc = 0; pc < p->size && !clear; pc = behind(c, pc)) {
        code = p->code + pc;
        if (MB5_OPERATION(*code) == MB5_C_FORTEST)
            for (i = 2; i <= 3; i++)
                if (writes[code[i]] == 1)
                    c->var[code[i]] |= ONCE;
    }
    free(writes);
}

static void emit(struct comp *c)
{
    const struct mb5_program *p = c->p;
    long pc, next;

    c->out.size = 0;
    c->detours = 0;
    c->jumps = 0;
    for (pc = 0; pc < p->size && !c->out.failed; pc = next) {
        next = pc;
        c->here = pc;
        /* not place[pc]: a statement that was tried as fast code has changed it */
        c->shift = c->first ? 0 : c->last[pc] - c->out.size;
        if (c->target->level)
            next = MB5_OPERATION(p->code[pc]) == MB5_C_STMT
                 ? fast_statement(c, pc) : region(c, pc, -1);
        if (next != pc)
            continue;
        c->place[pc] = c->out.size;
        operation(c, pc);
        next = behind(c, pc);
    }
    c->shift = 0;                                /* now all places are new */
    c->here = p->size;
    if (!c->out.failed)
        detours(c);
}

int mb5_compile(const struct mb5_program *p, const struct mb5_target *target,
                struct mb5_image *image)
{
    struct comp c;
    long pc, code, native, *last;
    size_t room = (size_t)p->size + 1, vars = (size_t)p->vars + 1;
    int good;

    memset(&c, 0, sizeof c);
    memset(image, 0, sizeof *image);
    c.p = p;
    c.target = target;
    c.place = calloc(room, sizeof *c.place);
    c.slow = calloc(room, sizeof *c.slow);
    c.mark = calloc(room, 1);
    c.var = calloc(vars, 1);
    c.dims = calloc(vars, sizeof *c.dims);
    c.known = calloc(vars, sizeof *c.known);
    c.detour = calloc(room, sizeof *c.detour);
    c.last = last = calloc(room, 2 * sizeof *last);
    good = last && c.place && c.slow && c.mark && c.var && c.dims && c.known && c.detour;
    if (good) {
        look(&c);
        /* Jumps get shorter from round to round until no place changes. Then every
         * shift was 0, so all distances are right. The size
         * of all is not enough: one can get shorter and another one longer. */
        for (c.first = 1; !c.out.failed; c.first = 0) {
            emit(&c);
            if (!c.first && !memcmp(last, c.place, room * sizeof *last) &&
                !memcmp(last + room, c.slow, room * sizeof *last))
                break;
            memcpy(last, c.place, room * sizeof *last);
            memcpy(last + room, c.slow, room * sizeof *last);
        }
        code = mb5_image_start(image, p, target->cpu != MB5_68000);
        native = image->size;
        for (pc = 0; pc < p->size; pc = behind(&c, pc))
            mb5_image_place(image, code, pc, c.place[pc]);
        mb5_image_bytes(image, c.out.data, c.out.size);
        mb5_image_end(image, native);
        good = !c.out.failed && !image->failed;
    }
    free(c.out.data);
    free(c.place);
    free(c.slow);
    free(c.mark);
    free(c.var);
    free(c.dims);
    free(c.known);
    free(c.detour);
    free(c.jump);
    free(last);
    return good;
}
