/*
 * MUIBasic5 - compiler: 68k code from intermediate code. See mb5_native.h.
 *
 * Every operation gets code. The general way is to call mb5_vm_step() for it.
 * All code can run anywhere: jumps are relative, everything else goes through
 * a5 (struct mb5_vm), a4 and a3 (see runtime/amiga/enter.s).
 */
#include <stdlib.h>
#include <string.h>
#include "mb5_image.h"
#include "mb5_native.h"

struct comp {
    const struct mb5_program *p;
    const struct mb5_target  *target;
    struct mb5_image          out;       /* 68k code */
    long                     *place;     /* of every operation; from the last
                                            round while there is a next one */
    int                       first;     /* round: all jumps are long */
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

/* move.l #n,d0 */
static void set_d0(struct comp *c, long n)
{
    if (n >= -128 && n <= 127) {
        word(c, 0x7000 | ((unsigned)n & 0xFF));
    } else {
        word(c, 0x203C);
        address(c, n);
    }
}

enum { ALWAYS = 0, NEVER = 1, HI = 2, LS = 3, CC = 4, CS = 5, NE = 6, EQ = 7,
       GE = 12, LT = 13, GT = 14, LE = 15 };

/* Jump to an operation. */
static void branch(struct comp *c, int condition, long pc)
{
    long distance = c->place[pc] - (c->out.size + 2);

    if (!c->first && distance >= -32768 && distance <= 32767) {
        word(c, 0x6000 | (unsigned)condition << 8);
        word(c, (unsigned)distance & 0xFFFF);
        return;
    }
    if (condition != ALWAYS)
        word(c, 0x6000 | (unsigned)(condition ^ 1) << 8 | 10);   /* over it */
    word(c, 0x203C);                             /* move.l #distance,d0 */
    address(c, c->place[pc] - (c->out.size + 6));
    word(c, 0x4EFB);                             /* jmp 0(pc,d0.l) */
    word(c, 0x0800);
}

/* -------------------------------------------------------- operations --- */

static void step(struct comp *c, long pc)
{
    set_d0(c, pc);
    word(c, 0x4E94);                             /* jsr (a4) */
}

static void step_and_jump(struct comp *c, long pc)
{
    set_d0(c, pc);
    word(c, 0x4ED3);                             /* jmp (a3) */
}

static void statement(struct comp *c, long pc)
{
    word(c, 0x2B7C);                             /* move.l #pc,STMT(a5) */
    address(c, pc);
    word(c, MB5_HOT_STMT);
    word(c, 0x42AD);                             /* clr.l CHANNEL(a5) */
    word(c, MB5_HOT_CHANNEL);
    word(c, 0x206D);                             /* move.l SIGNAL(a5),a0 */
    word(c, MB5_HOT_SIGNAL);
    word(c, 0x0810);                             /* btst #4,(a0) */
    word(c, 4);
    word(c, 0x6700 | (pc >= -128 && pc <= 127 ? 4 : 8));   /* beq over step() */
    step(c, pc);
}

static void operation(struct comp *c, long pc)
{
    const int32_t *code = c->p->code + pc;

    switch (MB5_OPERATION(*code)) {
    case MB5_C_STMT:
        statement(c, pc);
        break;
    case MB5_C_JUMP:
        if (code[1] >= 0)
            branch(c, ALWAYS, code[1]);
        else
            step_and_jump(c, pc);
        break;
    case MB5_C_END: case MB5_C_STOP: case MB5_C_SYSTEM: case MB5_C_JFALSE:
    case MB5_C_GOSUB: case MB5_C_RETURN: case MB5_C_ONGOTO: case MB5_C_ONGOSUB:
    case MB5_C_RESUME: case MB5_C_CONT: case MB5_C_CALL: case MB5_C_ENDSUB:
    case MB5_C_DEFFN: case MB5_C_FN: case MB5_C_ENDFN: case MB5_C_FORTEST:
    case MB5_C_FORNEXT: case MB5_C_ITEM: case MB5_C_ERROR:
        step_and_jump(c, pc);
        break;
    default:
        step(c, pc);
    }
}

int mb5_compile(const struct mb5_program *p, const struct mb5_target *target,
                struct mb5_image *image)
{
    struct comp c;
    long pc, size = 0, code, native;

    memset(&c, 0, sizeof c);
    memset(image, 0, sizeof *image);
    c.p = p;
    c.target = target;
    c.place = calloc((size_t)p->size + 1, sizeof *c.place);
    if (!c.place)
        return 0;
    /* jumps get shorter from round to round until nothing changes */
    for (c.first = 1; ; c.first = 0) {
        c.out.size = 0;
        for (pc = 0; pc < p->size && !c.out.failed;
             pc += 1 + mb5_operands(p->code + pc)) {
            c.place[pc] = c.out.size;
            operation(&c, pc);
        }
        if (c.out.failed || (!c.first && c.out.size == size))
            break;
        size = c.out.size;
    }
    code = mb5_image_start(image, p);
    native = image->size;
    for (pc = 0; pc < p->size; pc += 1 + mb5_operands(p->code + pc))
        mb5_image_place(image, code, pc, c.place[pc]);
    mb5_image_bytes(image, c.out.data, c.out.size);
    mb5_image_end(image, native);
    if (c.out.failed)
        image->failed = 1;
    free(c.out.data);
    free(c.place);
    return !image->failed;
}
