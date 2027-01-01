/*
 * MUIBasic5 - compiler: 68k code from intermediate code. See mb5_native.h.
 *
 * Every operation gets code. The general way (-O0) is to call mb5_vm_step()
 * for it. All code can run anywhere: jumps are relative, everything else goes
 * through a5 (struct mb5_vm), a4 and a3 (see runtime/amiga/enter.s), a2 (the
 * variables) and a6 (the byte that tells about Ctrl-C).
 *
 * -O1: operations with whole numbers that leave nothing on the stack of the
 * interpreter form a region. Its fast code works in registers. Where the
 * result would not be a whole number of the same type, or an error, the fast
 * code branches to the general code of the same operations, always before it
 * has changed a variable. So both ways give the same results. The general
 * code of the regions stands behind the program.
 */
#include <stdlib.h>
#include <string.h>
#include "mb5_image.h"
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
};

struct entry {                           /* of the stack in fast code */
    enum { CONSTANT, VARIABLE, REGISTER, ADDRESS } kind;
    char type;
    long value;                          /* or the variable */
    int  reg;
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
    long                     *known;     /* value of a variable with KNOWN */
    struct detour            *detour;
    int                       detours;
    int                       base;      /* OPTION BASE is used */
    int                       first;     /* round: all jumps are long */
    unsigned char            *wide;      /* jumps that must not get shorter */
    long                      jumps, wide_room;
    /* region */
    struct entry              stack[6];
    int                       top;
    unsigned                  used;      /* registers */
    long                      start;     /* of the region */
    int                       changed;   /* a variable: no way back */
    int                       bad;       /* not possible as fast code */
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

/* A jump of 2 bytes cannot go to the place right behind itself. Such a one
 * stays longer in all later rounds, otherwise its size would change for ever.
 * The jumps are counted; from the second round on they are always the same. */
static int may_be_short(struct comp *c, long distance)
{
    long n = c->jumps++, room;
    unsigned char *wide;

    if (c->first || distance < -128 || distance > 127)
        return 0;
    if (n >= c->wide_room) {
        room = n * 2 + 256;
        wide = realloc(c->wide, (size_t)room);
        if (!wide) {
            c->out.failed = 1;
            return 0;
        }
        memset(wide + c->wide_room, 0, (size_t)(room - c->wide_room));
        c->wide = wide;
        c->wide_room = room;
    }
    if (!distance)
        c->wide[n] = 1;
    return !c->wide[n];
}

/* Jump to a place in the 68k code. */
static void branch_to(struct comp *c, int condition, long place)
{
    long distance = place - (c->out.size + 2);

    if (may_be_short(c, distance)) {
        word(c, 0x6000 | (unsigned)condition << 8 | ((unsigned)distance & 0xFF));
        return;
    }
    if (!c->first && distance >= -32768 && distance <= 32767) {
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
    branch_to(c, condition, c->place[pc]);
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
    word(c, 0x0816);                             /* btst #4,(a6) */
    word(c, 4);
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
    case MB5_C_RESUME: case MB5_C_CONT: case MB5_C_CALL: case MB5_C_ENDSUB:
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

static int is_whole(int type) { return type == '%' || type == '&'; }

/* Size bits of most instructions. */
static unsigned size_bits(int type) { return type == '%' ? 0x40 : 0x80; }

/* To the general code. */
static void leave(struct comp *c, int condition)
{
    if (c->changed)
        c->bad = 1;
    branch_to(c, condition, c->slow[c->start]);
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

static void free_entry(struct comp *c, const struct entry *e)
{
    if (e->kind == REGISTER || e->kind == ADDRESS)
        c->used &= ~(1U << e->reg);
}

static void push(struct comp *c, int kind, int type, long value, int reg)
{
    struct entry *e;

    if (c->top >= 6) {
        c->bad = 1;
        return;
    }
    e = &c->stack[c->top++];
    e->kind = kind;
    e->type = (char)type;
    e->value = value;
    e->reg = reg;
}

static struct entry pop(struct comp *c)
{
    static const struct entry none = {CONSTANT, '%', 0, 0};

    if (!c->top) {
        c->bad = 1;
        return none;
    }
    return c->stack[--c->top];
}

/* Instruction with the operand e as its source, in the size of its type. A
 * parameter of a SUB needs a0 and d0. */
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
            word(c, 0x41EA);                     /* lea VALUE(a2),a0 */
            word(c, (unsigned)offset + MB5_SLOT_VALUE);
            word(c, 0x202A);                     /* move.l REF(a2),d0 */
            word(c, (unsigned)offset);
            word(c, 0x6702);                     /* beq over it */
            word(c, 0x2040);                     /* move.l d0,a0 */
            word(c, instruction | 0x10);
        } else {
            word(c, instruction | 0x2A);
            word(c, (unsigned)offset + MB5_SLOT_VALUE);
        }
    }
}

static void to_register(struct comp *c, struct entry *e)
{
    int r;

    if (e->kind == REGISTER)
        return;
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

static void same_size(struct comp *c, struct entry *a, struct entry *b)
{
    if (a->type != b->type) {
        widen(c, a);
        widen(c, b);
    }
}

/* ------------------------------------------------------ calculations --- */

static void push_register(struct comp *c, const struct entry *e)
{
    push(c, REGISTER, e->type, 0, e->reg);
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
        narrow(c, &a);
        narrow(c, &b);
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

static void compare(struct comp *c)
{
    struct entry b = pop(c), a = pop(c);

    same_size(c, &a, &b);
    to_register(c, &a);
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
    return is_whole(c->p->var[v].type) &&
           v * MB5_SLOT_SIZE + MB5_SLOT_VALUE <= 32767;
}

/* move e to the variable, which has the same type */
static void move_to_variable(struct comp *c, struct entry *e, long v)
{
    long offset = v * MB5_SLOT_SIZE;
    unsigned move = e->type == '%' ? 0x3000 : 0x2000;

    if (c->var[v] & PARAMETER) {
        to_register(c, e);
        word(c, 0x41EA);                         /* lea VALUE(a2),a0 */
        word(c, (unsigned)offset + MB5_SLOT_VALUE);
        word(c, 0x202A);                         /* move.l REF(a2),d0 */
        word(c, (unsigned)offset);
        word(c, 0x6702);
        word(c, 0x2040);                         /* move.l d0,a0 */
        word(c, move | 0x0080 | (unsigned)e->reg);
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
        c->known[v] = e.value;
        c->var[v] |= KNOWN;
    }
    if (c->p->var[v].type == '%')
        narrow(c, &e);
    else
        widen(c, &e);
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
}

/* The index on the stack becomes the address in a0. Returns its register. */
static int element(struct comp *c, const int32_t *code)
{
    struct entry i = pop(c);
    long v = code[1];
    unsigned r;

    if (code[2] != 1 || !fast_variable(c, v) || c->var[v] & PARAMETER) {
        c->bad = 1;
        return 2;
    }
    widen(c, &i);
    to_register(c, &i);
    r = (unsigned)i.reg;
    word(c, 0x202A);                             /* move.l array(a2),d0 */
    word(c, (unsigned)(v * MB5_SLOT_SIZE) + MB5_SLOT_VALUE);
    leave(c, EQ);
    word(c, 0x2040);                             /* move.l d0,a0 */
    if (c->var[v] & CHECK_DIMS) {
        word(c, 0x0CA8);                         /* cmp.l #1,DIMS(a0) */
        address(c, 1);
        word(c, ARRAY_DIMS);
        leave(c, NE);
    }
    word(c, 0x2268);                             /* move.l UPPER(a0),a1 */
    word(c, ARRAY_UPPER);
    word(c, 0xB091 | r << 9);                    /* cmp.l (a1),dr */
    if (c->base) {
        leave(c, GT);
        word(c, 0x90A8 | r << 9);                /* sub.l BASE(a0),dr */
        word(c, ARRAY_BASE);
        leave(c, LT);
    } else {
        leave(c, HI);                            /* finds negative ones, too */
    }
    word(c, 0xD080 | r << 9 | r);                /* add.l dr,dr */
    if (c->p->var[v].type == '&')
        word(c, 0xD080 | r << 9 | r);
    word(c, 0x2068);                             /* move.l DATA(a0),a0 */
    word(c, ARRAY_DATA);
    word(c, 0xD1C0 | r);                         /* add.l dr,a0 */
    return i.reg;
}

static void assign(struct comp *c)
{
    struct entry e = pop(c), to = pop(c);
    unsigned move;

    if (to.kind != ADDRESS || e.kind == ADDRESS) {
        c->bad = 1;
        return;
    }
    if (to.type == '%')
        narrow(c, &e);
    else
        widen(c, &e);
    if (e.kind == VARIABLE && c->var[e.value] & PARAMETER)
        to_register(c, &e);
    move = e.type == '%' ? 0x3000 : 0x2000;
    word(c, 0x2040 | (unsigned)to.reg);          /* move.l dt,a0 */
    if (e.kind == CONSTANT && !e.value)
        word(c, 0x4210 | size_bits(e.type));     /* clr (a0) */
    else
        with_source(c, move | 0x0080, &e);
    c->changed = 1;
    free_entry(c, &e);
    free_entry(c, &to);
}

/* -------------------------------------------------------------- loops --- */

static struct entry variable(const struct comp *c, long v)
{
    struct entry e;

    e.type = c->p->var[v].type;
    e.reg = 0;
    e.kind = c->var[v] & KNOWN ? CONSTANT : VARIABLE;
    e.value = c->var[v] & KNOWN ? c->known[v] : v;
    return e;
}

static int fast_loop(const struct comp *c, const int32_t *test)
{
    int type = c->p->var[test[1]].type;

    return fast_variable(c, test[1]) && fast_variable(c, test[2]) &&
           fast_variable(c, test[3]) && c->p->var[test[2]].type == type &&
           c->p->var[test[3]].type == type;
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
    int op = MB5_OPERATION(*code), r, next_op;
    long next = behind(c, pc);
    struct entry e;

    switch (op) {
    case MB5_C_INTEGER: case MB5_C_LONG:
        push(c, CONSTANT, op == MB5_C_INTEGER ? '%' : '&', code[1], 0);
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
        if (e.kind == ADDRESS || !is_whole(code[1]))
            c->bad = 1;
        else if (code[1] == '%')
            narrow(c, &e);
        else
            widen(c, &e);
        push(c, e.kind, e.type, e.value, e.reg);
        break;
    case MB5_C_NEG:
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
        narrow(c, &e);
        to_register(c, &e);
        word(c, 0x4640 | (unsigned)e.reg);
        push_register(c, &e);
        break;
    case MB5_C_ADD: case MB5_C_SUB:
        sum(c, op);
        break;
    case MB5_C_MUL:
        times(c);
        break;
    case MB5_C_INTDIV: case MB5_C_MOD:
        divide(c, op == MB5_C_MOD);
        break;
    case MB5_C_AND: case MB5_C_OR: case MB5_C_XOR: case MB5_C_EQV: case MB5_C_IMP:
        logic(c, op);
        break;
    case MB5_C_EQ: case MB5_C_NE: case MB5_C_LT: case MB5_C_GT: case MB5_C_LE:
    case MB5_C_GE:
        compare(c);
        next_op = next < c->p->size ? MB5_OPERATION(c->p->code[next]) : -1;
        if (next_op == MB5_C_JFALSE && !c->top && !(c->mark[next] & TARGET)) {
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
        word(c, 0x4A00 | size_bits(e.type) | (unsigned)e.reg);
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
}

/* Fast code from pc on. Returns where it ends, or pc if there is none. */
static long region(struct comp *c, long pc, long stmt)
{
    long size = c->out.size, next = pc;

    c->top = 0;
    c->used = 0;
    c->start = pc;
    c->changed = 0;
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
        word(c, 0x0816);                         /* btst #4,(a6) */
        word(c, 4);
        branch_to(c, NE, c->slow[pc]);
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
        if (d->poll) {
            step(c, d->from);
        } else {
            if (d->stmt >= 0)
                note_statement(c, d->stmt);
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
        case MB5_C_REFARRAY:
            c->var[code[1]] |= CHECK_DIMS;
            break;
        case MB5_C_DIM: case MB5_C_ELEMENT: case MB5_C_REFELEMENT:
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
                if (writes[code[i]] == 1 && is_whole(p->var[code[i]].type))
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
        if (c->target->level)
            next = MB5_OPERATION(p->code[pc]) == MB5_C_STMT
                 ? fast_statement(c, pc) : region(c, pc, -1);
        if (next != pc)
            continue;
        c->place[pc] = c->out.size;
        operation(c, pc);
        next = behind(c, pc);
    }
    if (!c->out.failed)
        detours(c);
}

int mb5_compile(const struct mb5_program *p, const struct mb5_target *target,
                struct mb5_image *image)
{
    struct comp c;
    long pc, size = -1, code, native;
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
    good = c.place && c.slow && c.mark && c.var && c.dims && c.known && c.detour;
    if (good) {
        look(&c);
        /* jumps get shorter from round to round until nothing changes */
        for (c.first = 1; !c.out.failed; c.first = 0) {
            emit(&c);
            if (!c.first && c.out.size == size)
                break;
            size = c.out.size;
        }
        code = mb5_image_start(image, p);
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
    free(c.wide);
    return good;
}
