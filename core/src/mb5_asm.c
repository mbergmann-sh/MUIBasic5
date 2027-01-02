/*
 * MUIBasic5 - a small assembler for ASSEM ... END ASSEM: the syntax of Motorola
 * as vasm and A68k know it, 68000 to 68060 and the FPU. It makes what is written,
 * and only chooses the size of a branch and of a small absolute address.
 */
#include <ctype.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include "mb5_asm.h"

/* kinds of operands, as bits */
enum {
    DN = 1, AN = 2, IND = 4, POST = 8, PRE = 16, DISP = 32, INDEX = 64,
    ABSW = 128, ABSL = 256, PCD = 512, PCX = 1024, IMM = 2048,
    LIST = 4096, SR = 8192, CCR = 16384, USP = 32768, CONTROL = 65536,
    PAIR = 131072, FPN = 262144, FPLIST = 524288, FPC = 1048576
};
#define EA_ALL     (DN | AN | IND | POST | PRE | DISP | INDEX | ABSW | ABSL | PCD | PCX | IMM)
#define EA_DATA    (EA_ALL & ~AN)
#define EA_MEMORY  (EA_ALL & ~(DN | AN))
#define EA_CONTROL (IND | DISP | INDEX | ABSW | ABSL | PCD | PCX)
#define EA_ALTER   (EA_ALL & ~(PCD | PCX | IMM))
#define DATA_ALTER (EA_ALTER & ~AN)
#define MEM_ALTER  (EA_ALTER & ~(DN | AN))

struct value {
    long v;
    int  base;                                   /* 0 number, 1 place, 2 name elsewhere */
    int  symbol;
    int  open;                                   /* not known yet in this round */
};

struct operand {
    long         kind;
    int          reg;
    int          full;                           /* long form of the 68020 */
    int          has_base, has_index, index, index_long, scale;
    int          indirect;                       /* 1: index inside, 2: behind */
    int          has_od;
    struct value v, od;
    int          bd_size;                        /* 0: as needed, 1 .w, 2 .l */
    unsigned     list;                           /* of registers, bit 0 is D0 */
    int          second;                         /* of a pair */
    int          fields;                         /* {offset:width} */
    unsigned     field;
    const char  *s, *e;                          /* the text */
};

struct as {
    struct mb5_machine *m;
    const char *s, *e;                           /* rest of the line */
    int         line, cpu, fpu;
    int         round, last, moved;
    int         failed;
    long        start;                           /* of the command, for * */
    char        scope[MB5_ASM_NAME];             /* label before .local */
    unsigned char *branch;                       /* sizes: 0 short, 1 word, 2 long */
    int         branches, branch_room, branch_at;
    int         skip;                            /* depth of IF that are not taken */
    int         ifs;
};

/* ------------------------------------------------------------ machine --- */

void mb5_machine_free(struct mb5_machine *m)
{
    free(m->data);
    free(m->symbol);
    free(m->ref);
    free(m->reloc);
    memset(m, 0, sizeof *m);
}

static int fail(struct mb5_machine *m, int line, const char *why, const char *what, long n)
{
    if (!*m->message) {
        m->line = line;
        snprintf(m->message, sizeof m->message, "%s%s%.*s", why, n ? ": " : "", (int)n, what);
    }
    return 0;
}

/* One more: room for it. */
static void *grow(struct mb5_machine *m, void *p, int *room, int used, size_t size)
{
    void *more;
    int n = *room * 2 + 32;

    if (used < *room)
        return p;
    more = realloc(p, (size_t)n * size);
    if (!more) {
        m->failed = 1;
        fail(m, 0, "no memory", "", 0);
        return NULL;
    }
    *room = n;
    return more;
}

int mb5_symbol_find(const struct mb5_machine *m, const char *name)
{
    int i;

    for (i = 0; i < m->symbols; i++)
        if (!strcmp(m->symbol[i].name, name))
            return i;
    return -1;
}

int mb5_symbol_make(struct mb5_machine *m, const char *name)
{
    struct mb5_symbol *s;
    int i = mb5_symbol_find(m, name);

    if (i >= 0)
        return i;
    s = grow(m, m->symbol, &m->symbol_room, m->symbols, sizeof *s);
    if (!s)
        return -1;
    m->symbol = s;
    s += m->symbols;
    memset(s, 0, sizeof *s);
    snprintf(s->name, sizeof s->name, "%s", name);
    return m->symbols++;
}

static int room_for(struct mb5_machine *m, long size)
{
    unsigned char *more;
    long room;

    if (m->size + size <= m->room)
        return 1;
    room = (m->size + size) * 2 + 256;
    more = realloc(m->data, (size_t)room);
    if (!more) {
        m->failed = 1;
        return fail(m, 0, "no memory", "", 0);
    }
    m->data = more;
    m->room = room;
    return 1;
}

int mb5_machine_zeros(struct mb5_machine *m, long size)
{
    size += -(m->size + size) & 3;
    if (size < 0 || size > 0x1000000)
        return fail(m, 0, "too much memory", "", 0);
    if (!room_for(m, size))
        return 0;
    if (size)
        memset(m->data + m->size, 0, (size_t)size);
    m->size += size;
    return 1;
}

int mb5_machine_ref(struct mb5_machine *m, long at, int symbol, long add, int kind, int line)
{
    struct mb5_ref *r = grow(m, m->ref, &m->ref_room, m->refs, sizeof *r);

    if (!r)
        return 0;
    m->ref = r;
    r += m->refs++;
    r->at = at;
    r->symbol = symbol;
    r->add = add;
    r->kind = kind;
    r->line = line;
    return 1;
}

/* ------------------------------------------------------------- output --- */

static void error(struct as *a, const char *why)
{
    const char *e = a->e;

    if (!a->failed) {
        while (e > a->s && isspace((unsigned char)e[-1]))
            e--;
        fail(a->m, a->line, why, a->s, e - a->s > 60 ? 60 : (long)(e - a->s));
    }
    a->failed = 1;
}

static void byte(struct as *a, long n)
{
    if (room_for(a->m, 1))
        a->m->data[a->m->size++] = (unsigned char)n;
    else
        a->failed = 1;
}

static void word(struct as *a, long n)
{
    byte(a, n >> 8);
    byte(a, n);
}

static void longword(struct as *a, long n)
{
    word(a, n >> 16);
    word(a, n);
}

/* A value in 1, 2 or 4 bytes. */
static void put(struct as *a, const struct value *v, int size)
{
    long at = a->m->size;
    static const long least[] = {0, -128, -32768, 0, 0}, most[] = {0, 255, 65535, 0, 0};

    if (a->last && v->base && !(v->base == 1 && size != 4)) {
        if (!mb5_machine_ref(a->m, at, v->base == 1 ? -1 : v->symbol, v->v,
                             size == 4 ? MB5_REF_32 : size == 2 ? MB5_REF_16 : MB5_REF_8, a->line))
            a->failed = 1;
    } else if (a->last && v->base) {
        error(a, "an address needs 32 bits");
    } else if (a->last && size < 4 && (v->v < least[size] || v->v > most[size])) {
        error(a, "the number is too large");
    }
    if (size == 4)
        longword(a, v->v);
    else if (size == 2)
        word(a, v->v);
    else
        byte(a, v->v);
}

/* The distance from place from to v, in size bytes. */
static void put_distance(struct as *a, const struct value *v, long from, int size)
{
    long d = v->v - from;

    if (v->base == 2) {
        if (a->last && !mb5_machine_ref(a->m, a->m->size, v->symbol, v->v + a->m->size - from,
                                        size == 4 ? MB5_REF_PC32 : size == 2 ? MB5_REF_PC16
                                                                 : MB5_REF_PC8, a->line))
            a->failed = 1;
        d = 0;
    } else if (a->last && !v->base) {
        error(a, "this is no place in the program");
    } else if (a->last && ((size == 2 && (d < -32768 || d > 32767)) ||
                           (size == 1 && (d < -128 || d > 127)))) {
        error(a, "it is too far away");
    }
    if (size == 4)
        longword(a, d);
    else if (size == 2)
        word(a, d);
    else
        byte(a, d);
}

/* -------------------------------------------------------- expressions --- */

static int letter(int c)
{
    return isalnum(c) || c == '_' || c == '$' || c == '@' || c == '.' || c >= 128;
}

static void expression(struct as *a, struct value *v, int level);

static int same(const char *s, long n, const char *word)
{
    long i;

    for (i = 0; i < n && word[i]; i++)
        if (tolower((unsigned char)s[i]) != word[i])
            return 0;
    return i == n && !word[i];
}

/* The name at s with n letters as it is in the table; local ones get the label
 * before them in front. */
static int full_name(struct as *a, const char *s, long n, char *to)
{
    int local = *s == '.' || s[n - 1] == '$';
    size_t k = local ? strlen(a->scope) : 0;

    if (k + (size_t)n + 2 > MB5_ASM_NAME)
        return 0;
    if (local) {
        memcpy(to, a->scope, k);
        to[k++] = ' ';
    }
    memcpy(to + k, s, (size_t)n);
    to[k + (size_t)n] = '\0';
    return 1;
}

static long name_length(const char *s, const char *e)
{
    const char *p = s;

    while (p < e && letter((unsigned char)*p) && !(p > s && *p == '.'))
        p++;
    return (long)(p - s);
}

static void number(struct as *a, struct value *v, int radix)
{
    const char *s = a->s;
    unsigned long n = 0;
    int c;

    for (; a->s < a->e; a->s++) {
        c = tolower((unsigned char)*a->s);
        c = c >= 'a' && c <= 'f' ? c - 'a' + 10 : isdigit(c) ? c - '0' : 99;
        if (c >= radix)
            break;
        n = (n * (unsigned long)radix + (unsigned long)c) & 0xFFFFFFFFUL;
    }
    if (a->s == s)
        error(a, "a number is missing");
    v->v = (long)(int)(unsigned)n;
}

static void factor(struct as *a, struct value *v)
{
    char name[MB5_ASM_NAME], quote;
    struct mb5_symbol *s;
    const char *p;
    long n;
    int c = a->s < a->e ? (unsigned char)*a->s : 0;

    memset(v, 0, sizeof *v);
    if (c == '(') {
        a->s++;
        expression(a, v, 0);
        if (a->s < a->e && *a->s == ')')
            a->s++;
        else
            error(a, ") is missing");
    } else if (c == '-' || c == '~' || c == '!' || c == '+') {
        a->s++;
        factor(a, v);
        if (v->base && c != '+')
            error(a, "not possible with an address");
        v->v = c == '-' ? -v->v : c == '~' ? ~v->v : c == '!' ? !v->v : v->v;
    } else if (c == '$') {
        a->s++;
        number(a, v, 16);
    } else if (c == '%') {
        a->s++;
        number(a, v, 2);
    } else if (c == '@' && a->s + 1 < a->e && isdigit((unsigned char)a->s[1])) {
        a->s++;
        number(a, v, 8);
    } else if (c == '\'' || c == '"') {
        quote = *a->s++;
        for (n = 0; a->s < a->e; a->s++, n++) {
            if (*a->s == quote) {
                if (a->s + 1 >= a->e || a->s[1] != quote)
                    break;
                a->s++;                          /* two stand for one */
            }
            v->v = (long)(int)((unsigned)v->v << 8 | (unsigned char)*a->s);
        }
        if (a->s < a->e && *a->s == quote)
            a->s++;
        if (n > 4)
            error(a, "the text is too long");
    } else if (c == '*') {
        a->s++;
        v->v = a->start;
        v->base = 1;
    } else if (isdigit(c)) {
        for (p = a->s; p < a->e && isdigit((unsigned char)*p); p++)
            ;
        if (p < a->e && *p == '$')
            goto name;
        if (c == '0' && p < a->e && (*p == 'x' || *p == 'X')) {
            a->s = p + 1;
            number(a, v, 16);
        } else {
            number(a, v, 10);
        }
    } else if (letter(c)) {
name:
        n = name_length(a->s, a->e);
        if (!full_name(a, a->s, n, name)) {
            error(a, "the name is too long");
            return;
        }
        v->symbol = mb5_symbol_make(a->m, name);
        if (v->symbol < 0) {
            a->failed = 1;
            return;
        }
        s = &a->m->symbol[v->symbol];
        if (s->state == MB5_SYM_UNKNOWN) {
            v->base = 2;
            v->open = !a->last;
            if (a->last && strchr(name, ' '))
                error(a, "this label does not exist");
        } else {
            v->v = s->value;
            v->base = s->state == MB5_SYM_PLACE;
        }
        a->s += n;
    } else {
        error(a, "an operand is missing");
    }
}

/* level 0 | ! ^, 1 &, 2 << >>, 3 + -, 4 * / %, as far as they are needed */
static void expression(struct as *a, struct value *v, int level)
{
    struct value w;
    int op, wide;

    if (level == 5) {
        factor(a, v);
        return;
    }
    expression(a, v, level + 1);
    while (!a->failed && a->s < a->e) {
        op = *a->s;
        wide = a->s + 1 < a->e && a->s[1] == op;
        if (!(level == 0 ? op == '|' || op == '!' || op == '^' : level == 1 ? op == '&'
              : level == 2 ? (op == '<' || op == '>') && wide : level == 3 ? op == '+' || op == '-'
              : op == '*' || op == '/' || op == '%'))
            return;
        a->s += 1 + (level == 2 || (level == 4 && op == '/' && wide));
        if (level == 4 && op == '/' && wide)
            op = '%';
        expression(a, &w, level + 1);
        v->open |= w.open;
        if (op == '+' && !(v->base && w.base)) {
            if (w.base) {
                v->base = w.base;
                v->symbol = w.symbol;
            }
            v->v += w.v;
        } else if (op == '-' && !w.base) {
            v->v -= w.v;
        } else if (op == '-' && v->base == 1 && w.base == 1) {
            v->v -= w.v;
            v->base = 0;
        } else if (v->base || w.base) {
            if (a->last || !(v->open || w.open))
                error(a, "not possible with an address");
            v->base = 0;
        } else {
            switch (op) {
            case '|': case '!': v->v |= w.v; break;
            case '^': v->v ^= w.v; break;
            case '&': v->v &= w.v; break;
            case '<': v->v = (long)(int)((unsigned)v->v << (w.v & 31)); break;
            case '>': v->v = (long)((unsigned)v->v >> (w.v & 31)); break;
            case '*': v->v *= w.v; break;
            default:
                if (!w.v) {
                    if (a->last || !w.open)
                        error(a, "division by 0");
                    break;
                }
                v->v = op == '/' ? v->v / w.v : v->v % w.v;
            }
        }
        v->v = (long)(int)(unsigned)v->v;
    }
}

/* A number that has to be known at once. */
static long constant(struct as *a)
{
    struct value v;

    expression(a, &v, 0);
    if (v.base && !a->failed)
        error(a, "the value must be known before");
    return v.v;
}

/* ----------------------------------------------------------- operands --- */

/* D0 to D7 are 0 to 7, A0 to A7 8 to 15, FP0 to FP7 16 to 23, PC 24; -1: none */
static int reg_at(const char *s, long n)
{
    int c = tolower((unsigned char)*s);

    if (n == 2 && (c == 'd' || c == 'a') && s[1] >= '0' && s[1] <= '7')
        return s[1] - '0' + (c == 'a' ? 8 : 0);
    if (same(s, n, "sp"))
        return 15;
    if (same(s, n, "pc"))
        return 24;
    if (n == 3 && c == 'f' && tolower((unsigned char)s[1]) == 'p' && s[2] >= '0' && s[2] <= '7')
        return s[2] - '0' + 16;
    return -1;
}

static int take_reg(struct as *a)
{
    long n = a->s < a->e ? name_length(a->s, a->e) : 0;
    int r = n ? reg_at(a->s, n) : -1;

    if (r >= 0)
        a->s += n;
    return r;
}

static int take(struct as *a, int c)
{
    if (a->s < a->e && *a->s == c) {
        a->s++;
        return 1;
    }
    return 0;
}

/* .w or .l: 1 or 2, otherwise 0 */
static int take_size(struct as *a)
{
    int c;

    if (a->s + 1 >= a->e || *a->s != '.' || (a->s + 2 < a->e && letter((unsigned char)a->s[2])))
        return 0;
    c = tolower((unsigned char)a->s[1]);
    if (c != 'w' && c != 'l')
        return 0;
    a->s += 2;
    return c == 'w' ? 1 : 2;
}

static void take_index(struct as *a, struct operand *o, int r)
{
    int scale;

    o->has_index = 1;
    o->index = r;
    o->index_long = take_size(a) == 2;
    if (take(a, '*')) {
        scale = a->s < a->e ? *a->s++ - '0' : 0;
        o->scale = scale == 1 ? 0 : scale == 2 ? 1 : scale == 4 ? 2 : scale == 8 ? 3 : -1;
        if (o->scale < 0)
            error(a, "only *1, *2, *4 and *8");
        if (o->scale > 0 && !a->cpu)
            error(a, "the 68000 cannot do this");
    }
}

/* What stands in ( ) or [ ]: numbers and registers in any order. */
static void inside(struct as *a, struct operand *o, int end)
{
    const char *s;
    int r;

    do {
        if (take(a, '[')) {
            o->full = 1;
            o->indirect = 2;
            inside(a, o, ']');
            if (o->has_index)
                o->indirect = 1;
            continue;
        }
        s = a->s;
        r = take_reg(a);
        if (r >= 0 && r < 16 && a->s < a->e && (*a->s == '*' || (*a->s == '.' && r < 16))) {
            take_index(a, o, r);
        } else if (r == 24 || (r >= 8 && r < 16 && !o->has_base)) {
            o->has_base = 1;
            o->reg = r;
        } else if (r >= 0 && r < 16) {
            take_index(a, o, r);
        } else if (r < 0) {
            a->s = s;
            if (o->indirect && end == ')') {
                expression(a, &o->od, 0);
                o->has_od = take_size(a);
                if (!o->has_od)
                    o->has_od = o->od.base || o->od.v < -32768 || o->od.v > 32767 ? 2 : 1;
            } else {
                expression(a, &o->v, 0);
                o->bd_size = take_size(a);
            }
        } else {
            error(a, "this register is not possible here");
        }
    } while (!a->failed && take(a, ','));
    if (!a->failed && !take(a, end))
        error(a, "a bracket is missing");
}

/* d0-d3/a0 or fp0-fp2 or a single register */
static void registers(struct as *a, struct operand *o)
{
    int from, to, r, fp = -1;

    do {
        from = to = take_reg(a);
        if (take(a, '-'))
            to = take_reg(a);
        if (from < 0 || to < from || to > 23 || (fp >= 0 && fp != (from > 15)) ||
            (from > 15) != (to > 15)) {
            error(a, "this is no list of registers");
            return;
        }
        fp = from > 15;
        for (r = from; r <= to; r++)
            o->list |= 1u << (fp ? r - 16 : r);
    } while (take(a, '/'));
    o->kind = fp ? FPLIST : LIST;
}

static void field_part(struct as *a, struct operand *o, int shift)
{
    int r = take_reg(a);
    long n;

    if (r >= 0 && r < 8) {
        o->field |= (unsigned)(r | 32) << shift;
    } else {
        n = constant(a);
        if (n < 0 || n > 32)
            error(a, "the number is too large");
        o->field |= (unsigned)(n & 31) << shift;
    }
}

static void operand(struct as *a, struct operand *o)
{
    static const struct { const char *name; int code; } control[] = {
        {"sfc", 0}, {"dfc", 1}, {"cacr", 2}, {"tc", 3}, {"itt0", 4}, {"itt1", 5}, {"dtt0", 6},
        {"dtt1", 7}, {"buscr", 8}, {"vbr", 0x801}, {"caar", 0x802}, {"msp", 0x803},
        {"isp", 0x804}, {"mmusr", 0x805}, {"urp", 0x806}, {"srp", 0x807}, {"pcr", 0x808}
    };
    const char *s = a->s, *p;
    long n;
    int r;
    size_t i;

    memset(o, 0, sizeof *o);
    o->s = s;
    if (take(a, '#')) {
        o->kind = IMM;
        o->v.symbol = -1;
        for (p = a->s, n = 0; p < a->e && *p != ','; p++)
            n |= *p == '.' && p > a->s && isdigit((unsigned char)p[-1]);
        if (n)                                   /* a number for the FPU, see there */
            a->s = p;
        else
            expression(a, &o->v, 0);
        o->e = a->s;
        return;
    }
    if (take(a, '-')) {
        if (take(a, '(')) {
            r = take_reg(a);
            if (r >= 8 && r < 16 && a->s < a->e && *a->s == ')') {
                a->s++;
                o->kind = PRE;
                o->reg = r - 8;
                goto done;
            }
        }
        a->s = s;
    }
    n = a->s < a->e ? name_length(a->s, a->e) : 0;
    if (n) {
        r = reg_at(a->s, n);
        if (r >= 0 && r < 24) {
            p = a->s + n;
            if (p < a->e && (*p == '-' || *p == '/')) {
                registers(a, o);
                goto done;
            }
            a->s = p;
            o->kind = r < 8 ? DN : r < 16 ? AN : FPN;
            o->reg = r & 7;
            o->list = 1u << (r < 16 ? r : r - 16);
            if (take(a, ':')) {
                r = take_reg(a);
                if (o->kind == AN || r < 0 || (r > 7) != (o->kind == FPN) || (r > 7 && r < 16))
                    error(a, "this is no pair of registers");
                o->kind |= PAIR;
                o->second = r & 7;
            }
            goto done;
        }
        o->kind = same(a->s, n, "sr") ? SR : same(a->s, n, "ccr") ? CCR : same(a->s, n, "usp") ? USP
                : same(a->s, n, "fpcr") || same(a->s, n, "fpsr") || same(a->s, n, "fpiar") ? FPC : 0;
        if (o->kind == FPC)
            o->reg = same(a->s, n, "fpcr") ? 4 : same(a->s, n, "fpsr") ? 2 : 1;
        for (i = 0; !o->kind && i < sizeof control / sizeof *control; i++)
            if (same(a->s, n, control[i].name) && mb5_symbol_find(a->m, control[i].name) < 0) {
                o->kind = CONTROL;
                o->reg = control[i].code;
            }
        if (o->kind) {
            a->s += n;
            goto done;
        }
    }
    /* ( may start an expression: (1+2)(a0) */
    p = a->s;
    if (take(a, '(')) {
        n = a->s < a->e ? name_length(a->s, a->e) : 0;
        if (!(n && reg_at(a->s, n) >= 0) && !(a->s < a->e && *a->s == '[')) {
            for (n = 1; a->s < a->e && n; a->s++) {
                n += *a->s == '(' ? 1 : *a->s == ')' ? -1 : 0;
                if (n == 1 && *a->s == ',')
                    break;
            }
            if (!n) {
                a->s = p;
                goto number;
            }
            a->s = p + 1;
        }
        inside(a, o, ')');
    } else {
number:
        expression(a, &o->v, 0);
        o->bd_size = take_size(a);
        if (!a->failed && take(a, '(')) {
            inside(a, o, ')');
        } else {
            n = o->bd_size;
            o->kind = n == 1 || (!n && !o->v.base && o->v.v >= -32768 && o->v.v <= 32767) ? ABSW : ABSL;
            goto done;
        }
    }
    if (a->failed)
        return;
    if (!o->has_base && !o->has_index && !o->indirect) {        /* (4).w */
        n = take_size(a);
        o->kind = n == 1 ? ABSW : ABSL;
        goto done;
    }
    if (!o->has_base)
        o->full = 1;
    if (take(a, '+')) {
        if (o->reg < 8 || o->reg > 15 || o->has_index || o->v.v || o->v.base || o->full)
            error(a, "only (An)+ is possible");
        o->kind = POST;
        o->reg -= 8;
        goto done;
    }
    if (o->has_base && !o->has_index && !o->full) {
        if (!o->v.base && !o->v.open && !o->v.v && o->reg != 24 && a->s[-1] == ')' &&
            s + 1 < a->e && *s == '(' && reg_at(s + 1, name_length(s + 1, a->e)) >= 0)
            o->kind = IND;
        else
            o->kind = o->reg == 24 ? PCD : DISP;
        if (o->v.base != 2 && o->kind == DISP && a->cpu &&
            (o->bd_size == 2 || o->v.base || o->v.v < -32768 || o->v.v > 32767)) {
            o->kind = INDEX;
            o->full = 1;
        }
    } else {
        o->kind = o->reg == 24 ? PCX : INDEX;
        if (o->bd_size || (!o->v.base && !o->v.open && (o->v.v < -128 || o->v.v > 127)))
            o->full = 1;
    }
    if (o->full && !a->cpu)
        error(a, "the 68000 cannot do this");
    o->reg &= 7;
done:
    o->e = a->s;
    if (take(a, '{')) {
        o->fields = 1;
        field_part(a, o, 6);
        if (!take(a, ':'))
            error(a, ": is missing");
        field_part(a, o, 0);
        if (!take(a, '}'))
            error(a, "} is missing");
        o->e = a->s;
    }
}

/* The 6 bits for the opcode */
static unsigned ea_bits(const struct operand *o)
{
    switch (o->kind) {
    case DN:    return (unsigned)o->reg;
    case AN:    return 8u | (unsigned)o->reg;
    case IND:   return 16u | (unsigned)o->reg;
    case POST:  return 24u | (unsigned)o->reg;
    case PRE:   return 32u | (unsigned)o->reg;
    case DISP:  return 40u | (unsigned)o->reg;
    case INDEX: return 48u | (unsigned)o->reg;
    case ABSW:  return 56;
    case ABSL:  return 57;
    case PCD:   return 58;
    case PCX:   return 59;
    default:    return 60;
    }
}

/* The words behind the opcode; size of a constant in bytes */
static void ea_words(struct as *a, const struct operand *o, int size)
{
    struct value v = o->v;
    long from = a->m->size;
    unsigned w;
    int bd;

    switch (o->kind) {
    case DISP:
        if (v.base == 1 && a->last)
            error(a, "an address is not possible here");
        if (v.base != 2 && a->last && (v.v < -32768 || v.v > 32767))
            error(a, "the number is too large");
        put(a, &v, 2);
        break;
    case ABSW:
        if (v.base == 1)
            error(a, "an address needs 32 bits");
        put(a, &v, 2);
        break;
    case ABSL:
        put(a, &v, 4);
        break;
    case PCD:
        put_distance(a, &v, from, 2);
        break;
    case IMM:
        if (size == 1)
            byte(a, 0);
        put(a, &v, size);
        break;
    case INDEX: case PCX:
        w = o->has_index ? (unsigned)o->index << 12 | (unsigned)o->index_long << 11 |
                           (unsigned)o->scale << 9 : 0;
        if (!o->full) {
            byte(a, (long)(w >> 8));
            if (o->kind == PCX)
                put_distance(a, &v, from, 1);
            else {
                if (a->last && !v.base && (v.v < -128 || v.v > 127))
                    error(a, "the number is too large");
                put(a, &v, 1);
            }
            break;
        }
        w |= 0x100;
        if (!o->has_base)
            w |= 0x80;
        if (!o->has_index)
            w |= 0x40;
        bd = o->bd_size ? o->bd_size
             : v.base ? 2 : !v.v && !v.open ? 0 : v.v < -32768 || v.v > 32767 ? 2 : 1;
        if (o->kind == PCX && !o->bd_size)
            bd = 1;
        w |= (unsigned)(bd + 1) << 4;
        if (o->indirect)
            w |= (unsigned)(o->has_od + 1) | (o->indirect == 2 && o->has_index ? 4 : 0);
        word(a, (long)w);
        if (bd) {
            if (o->kind == PCX)
                put_distance(a, &v, from, bd * 2);
            else
                put(a, &v, bd * 2);
        }
        if (o->has_od)
            put(a, &o->od, o->has_od * 2);
        break;
    default:
        break;
    }
}

/* ----------------------------------------------------------- commands --- */

enum how {
    H_NONE, H_ARITH, H_EOR, H_ADDA, H_IMM, H_QUICK, H_X, H_CMP, H_CMPM, H_ONE, H_SHIFT, H_BIT,
    H_MOVE, H_MOVEQ, H_MOVEM, H_MOVEP, H_MOVEC, H_LEA, H_PEA, H_JUMP, H_LINK, H_UNLK, H_SWAP,
    H_EXT, H_EXTB, H_EXG, H_MUL, H_DIV, H_DIVL, H_CHK, H_TRAP, H_STOP, H_RTD, H_FIELD, H_BRA, H_DB, H_S,
    H_TRAPCC, H_MOVE16, H_TAS, H_BCD, H_PACK, H_CAS, H_CHK2, H_MOVES, H_CACHE
};
enum { B = 1, W = 2, L = 4, BWL = 7, WL = 6 };

static const struct command {
    const char *name;
    unsigned char how, sizes;                    /* 0: has none */
    unsigned short code;
    unsigned char cpu;
} commands[] = {
    {"nop", H_NONE, 0, 0x4E71, 0}, {"rts", H_NONE, 0, 0x4E75, 0}, {"rte", H_NONE, 0, 0x4E73, 0},
    {"rtr", H_NONE, 0, 0x4E77, 0}, {"reset", H_NONE, 0, 0x4E70, 0},
    {"trapv", H_NONE, 0, 0x4E76, 0}, {"illegal", H_NONE, 0, 0x4AFC, 0},
    {"add", H_ARITH, BWL, 0xD000, 0}, {"sub", H_ARITH, BWL, 0x9000, 0},
    {"and", H_ARITH, BWL, 0xC000, 0}, {"or", H_ARITH, BWL, 0x8000, 0},
    {"cmp", H_CMP, BWL, 0xB000, 0}, {"eor", H_EOR, BWL, 0xB100, 0},
    {"adda", H_ADDA, WL, 0xD0C0, 0}, {"suba", H_ADDA, WL, 0x90C0, 0},
    {"cmpa", H_ADDA, WL, 0xB0C0, 0},
    {"ori", H_IMM, BWL, 0x0000, 0}, {"andi", H_IMM, BWL, 0x0200, 0},
    {"subi", H_IMM, BWL, 0x0400, 0}, {"addi", H_IMM, BWL, 0x0600, 0},
    {"eori", H_IMM, BWL, 0x0A00, 0}, {"cmpi", H_IMM, BWL, 0x0C00, 0},
    {"addq", H_QUICK, BWL, 0x5000, 0}, {"subq", H_QUICK, BWL, 0x5100, 0},
    {"addx", H_X, BWL, 0xD100, 0}, {"subx", H_X, BWL, 0x9100, 0}, {"cmpm", H_CMPM, BWL, 0xB108, 0},
    {"abcd", H_BCD, B, 0xC100, 0}, {"sbcd", H_BCD, B, 0x8100, 0},
    {"negx", H_ONE, BWL, 0x4000, 0}, {"clr", H_ONE, BWL, 0x4200, 0},
    {"neg", H_ONE, BWL, 0x4400, 0}, {"not", H_ONE, BWL, 0x4600, 0}, {"tst", H_ONE, BWL, 0x4A00, 0},
    {"tas", H_TAS, B, 0x4AC0, 0}, {"nbcd", H_TAS, B, 0x4800, 0},
    {"asr", H_SHIFT, BWL, 0, 0}, {"asl", H_SHIFT, BWL, 0x100, 0},
    {"lsr", H_SHIFT, BWL, 1, 0}, {"lsl", H_SHIFT, BWL, 0x101, 0},
    {"roxr", H_SHIFT, BWL, 2, 0}, {"roxl", H_SHIFT, BWL, 0x102, 0},
    {"ror", H_SHIFT, BWL, 3, 0}, {"rol", H_SHIFT, BWL, 0x103, 0},
    {"btst", H_BIT, B | L, 0x0000, 0}, {"bchg", H_BIT, B | L, 0x0040, 0},
    {"bclr", H_BIT, B | L, 0x0080, 0}, {"bset", H_BIT, B | L, 0x00C0, 0},
    {"move", H_MOVE, BWL, 0, 0}, {"movea", H_MOVE, WL, 1, 0}, {"moveq", H_MOVEQ, L, 0x7000, 0},
    {"movem", H_MOVEM, WL, 0x4880, 0}, {"movep", H_MOVEP, WL, 0x0108, 0},
    {"movec", H_MOVEC, L, 0x4E7A, 10}, {"moves", H_MOVES, BWL, 0x0E00, 10},
    {"lea", H_LEA, L, 0x41C0, 0}, {"pea", H_PEA, L, 0x4840, 0},
    {"jmp", H_JUMP, 0, 0x4EC0, 0}, {"jsr", H_JUMP, 0, 0x4E80, 0},
    {"link", H_LINK, WL, 0x4E50, 0}, {"unlk", H_UNLK, 0, 0x4E58, 0}, {"swap", H_SWAP, W, 0x4840, 0},
    {"ext", H_EXT, WL, 0x4880, 0}, {"extb", H_EXTB, L, 0x49C0, 20}, {"exg", H_EXG, L, 0xC100, 0},
    {"mulu", H_MUL, WL, 0xC0C0, 0}, {"muls", H_MUL, WL, 0xC1C0, 0},
    {"divu", H_DIV, WL, 0x80C0, 0}, {"divs", H_DIV, WL, 0x81C0, 0},
    {"divul", H_DIVL, L, 0x80C0, 20}, {"divsl", H_DIVL, L, 0x81C0, 20},
    {"chk", H_CHK, WL, 0x4180, 0}, {"trap", H_TRAP, 0, 0x4E40, 0}, {"stop", H_STOP, 0, 0x4E72, 0},
    {"rtd", H_RTD, 0, 0x4E74, 10}, {"bkpt", H_TRAP, 0, 0x4848, 10},
    {"bftst", H_FIELD, 0, 0xE8C0, 20}, {"bfextu", H_FIELD, 0, 0xE9C0, 20},
    {"bfchg", H_FIELD, 0, 0xEAC0, 20}, {"bfexts", H_FIELD, 0, 0xEBC0, 20},
    {"bfclr", H_FIELD, 0, 0xECC0, 20}, {"bfffo", H_FIELD, 0, 0xEDC0, 20},
    {"bfset", H_FIELD, 0, 0xEEC0, 20}, {"bfins", H_FIELD, 0, 0xEFC0, 20},
    {"pack", H_PACK, 0, 0x8140, 20}, {"unpk", H_PACK, 0, 0x8180, 20},
    {"cas", H_CAS, BWL, 0x08C0, 20}, {"cmp2", H_CHK2, BWL, 0x00C0, 20},
    {"chk2", H_CHK2, BWL, 0x00C0, 20}, {"move16", H_MOVE16, 0, 0xF600, 40},
    {"cinva", H_CACHE, 0, 0xF418, 40}, {"cpusha", H_CACHE, 0, 0xF438, 40}
};

static const char *const conditions[] = {
    "t", "f", "hi", "ls", "cc", "cs", "ne", "eq", "vc", "vs", "pl", "mi", "ge", "lt", "gt", "le",
    "hs", "lo"                                   /* other names of cc and cs */
};

static int condition(const char *s, long n)
{
    int i;

    for (i = 0; i < 18; i++)
        if (same(s, n, conditions[i]))
            return i < 16 ? i : i - 12;
    return -1;
}

static int is(struct as *a, const struct operand *o, long kinds)
{
    if (o->kind & kinds)
        return 1;
    a->s = o->s;
    a->e = o->e;
    error(a, "this operand is not possible here");
    return 0;
}

static void branch(struct as *a, unsigned code, const struct operand *o, int size)
{
    long d = o->v.v - (a->start + 2);
    unsigned char *more;
    int n = a->branch_at, want;

    if (!(o->kind & (ABSW | ABSL))) {
        is(a, o, 0);
        return;
    }
    if (size < 0) {
        a->branch_at++;
        if (n >= a->branches) {
            more = grow(a->m, a->branch, &a->branch_room, n, 1);
            if (!more) {
                a->failed = 1;
                return;
            }
            a->branch = more;
            a->branches = n + 1;
            a->branch[n] = 0;
        }
        want = o->v.base == 2 && !o->v.open ? 1 : o->v.base != 1 ? 0
             : d && d >= -128 && d <= 127 ? 0 : d >= -32768 && d <= 32767 ? 1 : 2;
        if (o->v.base == 2 && a->round > 1)
            want = 1;                            /* a name of another file */
        if (want == 2 && !a->cpu)
            want = 1;
        if (want > a->branch[n]) {               /* it never gets shorter again */
            a->branch[n] = (unsigned char)want;
            a->moved = 1;
        }
        size = a->branch[n];
    }
    if (size == 2 && !a->cpu)
        error(a, "the 68000 cannot do this");
    byte(a, (long)(code >> 8));
    if (!size) {
        if (a->last && !d && o->v.base == 1)
            error(a, "a short branch cannot go to the next command");
        put_distance(a, &o->v, a->start + 2, 1);
    } else {
        byte(a, size == 1 ? 0 : 255);
        put_distance(a, &o->v, a->start + 2, size * 2);
    }
}

static void encode(struct as *a, const struct command *c, int size, struct operand *o, int n)
{
    static const unsigned char order[] = {0, 0, 1, 0, 2};
    unsigned code = c->code, bits, list, i;
    int s = size ? size : W;                     /* bytes: 1, 2, 4 */
    unsigned z = (unsigned)order[s] << 6;
    struct operand *x = &o[0], *y = &o[1];
    static const signed char wanted[] = {
        0, 2, 2, 2, 2, 2, 2, 2, 2, 1, -1, 2, 2, 2, 2, 2, 2, 2, 1, 1, 2, 1, 1,
        1, 1, 2, 2, 2, 2, 2, 1, 1, 1, -1, 1, 2, 1, -1, 2, 1, 2, 3, 3, 2, 2, -1
    };

    if (wanted[c->how] >= 0 && n != wanted[c->how]) {
        error(a, "wrong number of operands");
        return;
    }
    if (x->kind == IMM && x->v.symbol == -1 && x->v.base == 0 && n && x->e > x->s &&
        memchr(x->s, '.', (size_t)(x->e - x->s)) && isdigit((unsigned char)x->s[1])) {
        error(a, "only the FPU knows such numbers");
        return;
    }
    switch (c->how) {
    case H_CMP:
        if (x->kind == POST && y->kind == POST) {
            word(a, 0xB108 | z | (unsigned)y->reg << 9 | (unsigned)x->reg);
            break;
        }
        /* fall through */
    case H_ARITH: case H_EOR:
        if (y->kind == AN && c->how != H_EOR && (code == 0xD000 || code == 0x9000 || code == 0xB000)) {
            if (s == 1) {
                error(a, "not possible with .B");
                break;
            }
            word(a, code | (s == 4 ? 0x1C0 : 0xC0) | (unsigned)y->reg << 9 | ea_bits(x));
            if (is(a, x, EA_ALL))
                ea_words(a, x, s);
            break;
        }
        if (x->kind == IMM && (c->how == H_EOR || y->kind != DN)) {
            i = code == 0xD000 ? 0x600 : code == 0x9000 ? 0x400 : code == 0xC000 ? 0x200
              : code == 0x8000 ? 0 : code == 0xB000 ? 0xC00 : 0xA00;
            if ((y->kind & (SR | CCR)) && i != 0x600 && i != 0x400 && i != 0xC00) {
                word(a, i | 0x3C | (y->kind == SR ? 0x40 : 0));
                ea_words(a, x, y->kind == SR ? 2 : 1);
                break;
            }
            if (!is(a, y, i == 0xC00 && a->cpu ? DATA_ALTER | PCD | PCX : DATA_ALTER))
                break;
            word(a, i | z | ea_bits(y));
            ea_words(a, x, s);
            ea_words(a, y, s);
            break;
        }
        if (y->kind == DN && c->how != H_EOR) {
            if (!is(a, x, code == 0xC000 || code == 0x8000 || s == 1 ? EA_DATA : EA_ALL))
                break;
            word(a, code | (unsigned)y->reg << 9 | z | ea_bits(x));
            ea_words(a, x, s);
            break;
        }
        if (!is(a, x, DN) || !is(a, y, c->how == H_EOR ? DATA_ALTER : c->how == H_CMP ? 0 : MEM_ALTER))
            break;
        word(a, code | 0x100 | (unsigned)x->reg << 9 | z | ea_bits(y));
        ea_words(a, y, s);
        break;
    case H_ADDA:
        if (!is(a, x, EA_ALL) || !is(a, y, AN))
            break;
        word(a, code | (s == 4 ? 0x100 : 0) | (unsigned)y->reg << 9 | ea_bits(x));
        ea_words(a, x, s);
        break;
    case H_IMM:
        if (!is(a, x, IMM))
            break;
        if (y->kind & (SR | CCR) && code != 0x400 && code != 0x600 && code != 0xC00) {
            word(a, code | 0x3C | (y->kind == SR ? 0x40 : 0));
            ea_words(a, x, y->kind == SR ? 2 : 1);
            break;
        }
        if (!is(a, y, code == 0xC00 && a->cpu ? DATA_ALTER | PCD | PCX : DATA_ALTER))
            break;
        word(a, code | z | ea_bits(y));
        ea_words(a, x, s);
        ea_words(a, y, s);
        break;
    case H_QUICK:
        if (!is(a, x, IMM) || !is(a, y, s == 1 ? DATA_ALTER : EA_ALTER))
            break;
        if (a->last && (x->v.base || x->v.v < 1 || x->v.v > 8)) {
            error(a, "only 1 to 8 is possible");
            break;
        }
        word(a, code | ((unsigned)x->v.v & 7) << 9 | z | ea_bits(y));
        ea_words(a, y, s);
        break;
    case H_X: case H_BCD:
        if (!is(a, x, DN | PRE) || !is(a, y, x->kind))
            break;
        word(a, code | (c->how == H_X ? z : 0) | (unsigned)y->reg << 9 | (x->kind == PRE ? 8 : 0) |
                (unsigned)x->reg);
        break;
    case H_CMPM:
        if (is(a, x, POST) && is(a, y, POST))
            word(a, code | z | (unsigned)y->reg << 9 | (unsigned)x->reg);
        break;
    case H_ONE:
        if (!is(a, x, code == 0x4A00 && a->cpu ? (s == 1 ? EA_DATA : EA_ALL) : DATA_ALTER))
            break;
        word(a, code | z | ea_bits(x));
        ea_words(a, x, s);
        break;
    case H_TAS:
        if (!is(a, x, DATA_ALTER))
            break;
        word(a, code | ea_bits(x));
        ea_words(a, x, 1);
        break;
    case H_SHIFT:
        i = code & 3;
        if (n == 1 && x->kind != DN) {
            if (!is(a, x, MEM_ALTER))
                break;
            if (size && s != 2) {
                error(a, "only .W is possible");
                break;
            }
            word(a, 0xE0C0 | i << 9 | (code & 0x100) | ea_bits(x));
            ea_words(a, x, 2);
            break;
        }
        if (n == 1) {                            /* asl.w d0: by 1 */
            word(a, 0xE000 | 1 << 9 | (code & 0x100) | z | i << 3 | (unsigned)x->reg);
            break;
        }
        if (n != 2) {
            error(a, "wrong number of operands");
            break;
        }
        if (!is(a, x, DN | IMM) || !is(a, y, DN))
            break;
        if (x->kind == IMM && a->last && (x->v.base || x->v.v < 1 || x->v.v > 8)) {
            error(a, "only 1 to 8 is possible");
            break;
        }
        word(a, 0xE000 | (x->kind == DN ? 0x20 | (unsigned)x->reg << 9 : ((unsigned)x->v.v & 7) << 9) |
                (code & 0x100) | z | i << 3 | (unsigned)y->reg);
        break;
    case H_BIT:
        if (!is(a, x, DN | IMM) ||
            !is(a, y, code ? DATA_ALTER : x->kind == DN ? EA_DATA : EA_DATA & ~IMM))
            break;
        if (size && size != (y->kind == DN ? 4 : 1)) {
            error(a, "the size is wrong");
            break;
        }
        if (x->kind == DN) {
            word(a, 0x100 | code | (unsigned)x->reg << 9 | ea_bits(y));
        } else {
            word(a, 0x800 | code | ea_bits(y));
            ea_words(a, x, 1);
        }
        ea_words(a, y, 1);
        break;
    case H_MOVE:
        if (x->kind == SR || x->kind == CCR) {
            if (!is(a, y, DATA_ALTER))
                break;
            if (x->kind == CCR && !a->cpu) {
                error(a, "the 68000 cannot do this");
                break;
            }
            word(a, (x->kind == SR ? 0x40C0 : 0x42C0) | ea_bits(y));
            ea_words(a, y, 2);
            break;
        }
        if (y->kind == SR || y->kind == CCR) {
            if (!is(a, x, EA_DATA))
                break;
            word(a, (y->kind == SR ? 0x46C0 : 0x44C0) | ea_bits(x));
            ea_words(a, x, 2);
            break;
        }
        if (x->kind == USP || y->kind == USP) {
            if (is(a, x, USP | AN) && is(a, y, x->kind == USP ? AN : USP))
                word(a, x->kind == USP ? 0x4E68 | y->reg : 0x4E60 | x->reg);
            break;
        }
        if (!is(a, x, s == 1 ? EA_DATA : EA_ALL) || !is(a, y, code ? AN : s == 1 ? DATA_ALTER : EA_ALTER))
            break;
        bits = ea_bits(y);
        word(a, (s == 1 ? 0x1000 : s == 2 ? 0x3000 : 0x2000) | (bits & 7) << 9 | (bits & 56) << 3 |
                ea_bits(x));
        ea_words(a, x, s);
        ea_words(a, y, s);
        break;
    case H_MOVEQ:
        if (!is(a, x, IMM) || !is(a, y, DN))
            break;
        if (a->last && (x->v.base == 1 || x->v.v < -128 || x->v.v > 255)) {
            error(a, "the number is too large");
            break;
        }
        byte(a, (long)((code >> 8) | (unsigned)y->reg << 1));
        put(a, &x->v, 1);
        break;
    case H_MOVEM:
        if (x->kind & (LIST | DN | AN | IMM)) {          /* to memory */
            if (!is(a, y, MEM_ALTER & ~POST))
                break;
            list = x->kind == IMM ? (unsigned)x->v.v : x->list;
            if (y->kind == PRE && x->kind != IMM) {
                for (bits = list, list = 0, i = 0; i < 16; i++)
                    if (bits & 1u << i)
                        list |= 0x8000u >> i;
            }
            word(a, code | (s == 4 ? 0x40 : 0) | ea_bits(y));
            word(a, (long)list);
            ea_words(a, y, s);
            break;
        }
        if (!is(a, y, LIST | DN | AN | IMM) || !is(a, x, EA_CONTROL | POST))
            break;
        word(a, code | 0x400 | (s == 4 ? 0x40 : 0) | ea_bits(x));
        word(a, y->kind == IMM ? y->v.v : (long)y->list);
        ea_words(a, x, s);
        break;
    case H_MOVEP:
        if (x->kind == IND)
            x->kind = DISP;
        if (y->kind == IND)
            y->kind = DISP;
        if (!is(a, x, DN | DISP) || !is(a, y, x->kind == DN ? DISP : DN))
            break;
        word(a, code | (s == 4 ? 0x40 : 0) | (x->kind == DN ? 0x80 | (unsigned)x->reg << 9 | (unsigned)y->reg
                                                  : (unsigned)y->reg << 9 | (unsigned)x->reg));
        ea_words(a, x->kind == DN ? y : x, s);
        break;
    case H_MOVEC:
        if (x->kind == USP || y->kind == USP) {
            (x->kind == USP ? x : y)->reg = 0x800;
            (x->kind == USP ? x : y)->kind = CONTROL;
        }
        if (!is(a, x, CONTROL | DN | AN) || !is(a, y, x->kind == CONTROL ? DN | AN : CONTROL))
            break;
        if (x->kind == CONTROL) {
            word(a, code);
            word(a, (long)((unsigned)(y->reg | (y->kind == AN ? 8 : 0)) << 12 | (unsigned)x->reg));
        } else {
            word(a, code | 1);
            word(a, (long)((unsigned)(x->reg | (x->kind == AN ? 8 : 0)) << 12 | (unsigned)y->reg));
        }
        break;
    case H_MOVES:
        i = x->kind & (DN | AN) ? 1 : 0;
        if (!is(a, i ? y : x, MEM_ALTER) || !is(a, i ? x : y, DN | AN))
            break;
        word(a, code | z | ea_bits(i ? y : x));
        x = i ? x : y;
        word(a, (long)((unsigned)(x->reg | (x->kind == AN ? 8 : 0)) << 12 | i << 11));
        ea_words(a, i ? y : &o[0], s);
        break;
    case H_LEA:
        if (!is(a, x, EA_CONTROL) || !is(a, y, AN))
            break;
        word(a, code | (unsigned)y->reg << 9 | ea_bits(x));
        ea_words(a, x, 4);
        break;
    case H_PEA: case H_JUMP:
        if (!is(a, x, EA_CONTROL))
            break;
        word(a, code | ea_bits(x));
        ea_words(a, x, 4);
        break;
    case H_LINK:
        if (!is(a, x, AN) || !is(a, y, IMM))
            break;
        if (size == 4 && !a->cpu) {
            error(a, "the 68000 cannot do this");
            break;
        }
        word(a, (size == 4 ? 0x4808 : code) | (unsigned)x->reg);
        ea_words(a, y, size == 4 ? 4 : 2);
        break;
    case H_UNLK:
        if (is(a, x, AN))
            word(a, code | (unsigned)x->reg);
        break;
    case H_SWAP: case H_EXTB:
        if (is(a, x, DN))
            word(a, code | (unsigned)x->reg);
        break;
    case H_EXT:
        if (is(a, x, DN))
            word(a, code | (s == 4 ? 0x40 : 0) | (unsigned)x->reg);
        break;
    case H_EXG:
        if (!is(a, x, DN | AN) || !is(a, y, DN | AN))
            break;
        if (x->kind == AN && y->kind == DN) {
            x = y;
            y = &o[0];
        }
        word(a, code | (x->kind != y->kind ? 0x88 : x->kind == DN ? 0x40 : 0x48) |
                (unsigned)x->reg << 9 | (unsigned)y->reg);
        break;
    case H_MUL: case H_DIV: case H_DIVL:
        if (!is(a, x, EA_DATA) || !is(a, y, DN | PAIR))
            break;
        if (s == 2) {
            if (!is(a, y, DN) || y->kind & PAIR) {
                error(a, "the size is wrong");
                break;
            }
            word(a, code | (unsigned)y->reg << 9 | ea_bits(x));
            ea_words(a, x, 2);
            break;
        }
        if (!a->cpu) {
            error(a, "the 68000 cannot do this");
            break;
        }
        word(a, (c->how == H_MUL ? 0x4C00 : 0x4C40) | ea_bits(x));
        bits = code & 0x100 ? 0x800 : 0;
        if (y->kind & PAIR)                      /* high:low or remainder:quotient */
            word(a, (long)(bits | (c->how == H_DIVL ? 0 : 0x400) | (unsigned)y->second << 12 |
                           (unsigned)y->reg));
        else
            word(a, (long)(bits | (unsigned)y->reg << 12 | (unsigned)y->reg));
        ea_words(a, x, 4);
        break;
    case H_CHK:
        if (!is(a, x, EA_DATA) || !is(a, y, DN))
            break;
        if (s == 4 && !a->cpu) {
            error(a, "the 68000 cannot do this");
            break;
        }
        word(a, (s == 4 ? 0x4100 : code) | (unsigned)y->reg << 9 | ea_bits(x));
        ea_words(a, x, s);
        break;
    case H_TRAP:
        if (!is(a, x, IMM))
            break;
        if (a->last && (x->v.base || x->v.v < 0 || x->v.v > (code == 0x4E40 ? 15 : 7)))
            error(a, "the number is too large");
        word(a, code | ((unsigned)x->v.v & 15));
        break;
    case H_STOP: case H_RTD:
        if (is(a, x, IMM)) {
            word(a, code);
            ea_words(a, x, 2);
        }
        break;
    case H_FIELD:
        i = code >> 8 & 7;                       /* 1, 3, 5: to Dn; 7: from Dn */
        if (n != (i & 1 ? 2 : 1)) {
            error(a, "wrong number of operands");
            break;
        }
        if (i == 7) {
            y = &o[0];
            x = &o[1];
        }
        if (!is(a, x, i == 0 || i == 1 || i == 3 || i == 5 ? DN | EA_CONTROL : DN | (EA_CONTROL & ~(PCD | PCX))) ||
            ((i & 1) && !is(a, y, DN)))
            break;
        if (!x->fields) {
            error(a, "{offset:width} is missing");
            break;
        }
        word(a, code | ea_bits(x));
        word(a, (long)(x->field | (i & 1 ? (unsigned)y->reg << 12 : 0)));
        ea_words(a, x, 4);
        break;
    case H_PACK:
        if (!is(a, x, DN | PRE) || !is(a, y, x->kind) || !is(a, &o[2], IMM))
            break;
        word(a, code | (unsigned)y->reg << 9 | (x->kind == PRE ? 8 : 0) | (unsigned)x->reg);
        ea_words(a, &o[2], 2);
        break;
    case H_CAS:
        if (!is(a, x, DN) || !is(a, y, DN) || !is(a, &o[2], MEM_ALTER))
            break;
        word(a, code | (unsigned)(order[s] + 1) << 9 | ea_bits(&o[2]));
        word(a, (long)((unsigned)y->reg << 6 | (unsigned)x->reg));
        ea_words(a, &o[2], s);
        break;
    case H_CHK2:
        if (!is(a, x, EA_CONTROL) || !is(a, y, DN | AN))
            break;
        word(a, code | (unsigned)order[s] << 9 | ea_bits(x));
        word(a, (long)((unsigned)(y->reg | (y->kind == AN ? 8 : 0)) << 12 | (c->name[1] == 'h' ? 0x800 : 0)));
        ea_words(a, x, s);
        break;
    case H_MOVE16:
        if (x->kind == POST && y->kind == POST) {
            word(a, code | 0x20 | (unsigned)x->reg);
            word(a, (long)(0x8000u | (unsigned)y->reg << 12));
            break;
        }
        i = x->kind & (ABSW | ABSL) ? 1 : 0;
        if (!is(a, i ? y : x, POST | IND) || !is(a, i ? x : y, ABSW | ABSL))
            break;
        word(a, code | i << 3 | ((i ? y : x)->kind == IND ? 0x10 : 0) | (unsigned)(i ? y : x)->reg);
        put(a, &(i ? x : y)->v, 4);
        break;
    default:
        break;
    }
}

/* ---------------------------------------------------------------- FPU --- */

static const struct { const char *name; unsigned char code; } fpu_commands[] = {
    {"fmove", 0x00}, {"fint", 0x01}, {"fsinh", 0x02}, {"fintrz", 0x03}, {"fsqrt", 0x04},
    {"flognp1", 0x06}, {"fetoxm1", 0x08}, {"ftanh", 0x09}, {"fatan", 0x0A}, {"fasin", 0x0C},
    {"fatanh", 0x0D}, {"fsin", 0x0E}, {"ftan", 0x0F}, {"fetox", 0x10}, {"ftwotox", 0x11},
    {"ftentox", 0x12}, {"flogn", 0x14}, {"flog10", 0x15}, {"flog2", 0x16}, {"fabs", 0x18},
    {"fcosh", 0x19}, {"fneg", 0x1A}, {"facos", 0x1C}, {"fcos", 0x1D}, {"fgetexp", 0x1E},
    {"fgetman", 0x1F}, {"fdiv", 0x20}, {"fmod", 0x21}, {"fadd", 0x22}, {"fmul", 0x23},
    {"fsgldiv", 0x24}, {"frem", 0x25}, {"fscale", 0x26}, {"fsglmul", 0x27}, {"fsub", 0x28},
    {"fcmp", 0x38}, {"ftst", 0x3A}, {"fsmove", 0x40}, {"fdmove", 0x44}, {"fssqrt", 0x41},
    {"fdsqrt", 0x45}, {"fsabs", 0x58}, {"fdabs", 0x5C}, {"fsneg", 0x5A}, {"fdneg", 0x5E},
    {"fsdiv", 0x60}, {"fddiv", 0x64}, {"fsadd", 0x62}, {"fdadd", 0x66}, {"fsmul", 0x63},
    {"fdmul", 0x67}, {"fssub", 0x68}, {"fdsub", 0x6C}
};
static const char *const fpu_conditions[] = {
    "f", "eq", "ogt", "oge", "olt", "ole", "ogl", "or", "un", "ueq", "ugt", "uge", "ult", "ule",
    "ne", "t", "sf", "seq", "gt", "ge", "lt", "le", "gl", "gle", "ngle", "ngl", "nle", "nlt",
    "nge", "ngt", "sne", "st"
};

/* bytes of a constant: l s x p w d b - */
static const unsigned char fpu_bytes[] = {4, 4, 12, 12, 2, 8, 1, 0};

static void fpu_constant(struct as *a, const struct operand *o, int format)
{
    union { double d; unsigned long long n; } d;
    union { float f; unsigned n; } f;
    char digits[40], *end;
    long n = (long)(o->e - o->s) - 1;

    if (format != 1 && format != 5) {            /* not .S or .D */
        if (fpu_bytes[format] > 4) {
            a->s = o->s;
            error(a, "such a constant is not possible here");
            return;
        }
        ea_words(a, o, fpu_bytes[format]);
        return;
    }
    if (o->s[1] == '$') {                        /* the bits themselves */
        if (format == 5) {
            a->s = o->s;
            error(a, "such a constant is not possible here");
        } else
            put(a, &o->v, 4);
        return;
    }
    if (n >= (long)sizeof digits)
        n = sizeof digits - 1;
    memcpy(digits, o->s + 1, (size_t)n);
    digits[n] = '\0';
    d.d = strtod(digits, &end);
    if (*end) {
        if (o->v.base && !o->v.open) {
            a->s = o->s;
            error(a, "this is no number");
        }
        d.d = (double)o->v.v;
    }
    if (format == 1) {
        f.f = (float)d.d;
        longword(a, (long)f.n);
    } else {
        longword(a, (long)(d.n >> 32));
        longword(a, (long)(d.n & 0xFFFFFFFFULL));
    }
}

static void fpu_ea(struct as *a, const struct operand *o, int format)
{
    if (o->kind == IMM)
        fpu_constant(a, o, format);
    else
        ea_words(a, o, fpu_bytes[format]);
}

/* format: 0 l, 1 s, 2 x, 3 p, 4 w, 5 d, 6 b, -1 none */
static int fpu_command(struct as *a, const char *s, long n, int format, struct operand *o, int count)
{
    struct operand *x = &o[0], *y = &o[1];
    unsigned i, list, bits;
    size_t k;

    if (same(s, n, "fnop")) {
        word(a, 0xF280);
        word(a, 0);
        return 1;
    }
    if (n > 2 && tolower((unsigned char)s[1]) == 'b')
        for (i = 0; i < 32; i++)
            if (same(s + 2, n - 2, fpu_conditions[i])) {
                if (count != 1 || !is(a, x, ABSW | ABSL))
                    return 1;
                word(a, 0xF280 | (format == 0 ? 0x40 : 0) | i);
                put_distance(a, &x->v, a->start + 2, format == 0 ? 4 : 2);
                return 1;
            }
    if (same(s, n, "fmovem")) {
        if (count != 2)
            return 0;
        i = x->kind & (FPLIST | FPN | FPC) ? 1 : 0;      /* to memory */
        if (!is(a, i ? x : y, FPLIST | FPN | FPC) ||
            !is(a, i ? y : x, i ? MEM_ALTER & ~POST : EA_CONTROL | POST))
            return 1;
        word(a, 0xF200 | ea_bits(i ? y : x));
        if ((i ? x : y)->kind == FPC) {
            word(a, 0x8000 | i << 13 | (unsigned)(i ? x : y)->reg << 10);
        } else {
            list = (i ? x : y)->list;
            if (!(i && y->kind == PRE)) {
                for (bits = list, list = 0, k = 0; k < 8; k++)
                    if (bits & 1u << k)
                        list |= 0x80u >> k;
                word(a, 0xD000 | i << 13 | list);
            } else {
                word(a, 0xE000 | list);
            }
        }
        ea_words(a, i ? y : x, 12);
        return 1;
    }
    for (k = 0; k < sizeof fpu_commands / sizeof *fpu_commands; k++)
        if (same(s, n, fpu_commands[k].name))
            break;
    if (k == sizeof fpu_commands / sizeof *fpu_commands)
        return 0;
    i = fpu_commands[k].code;
    if (i >= 0x40 && a->cpu < 40)
        error(a, "this needs a 68040");
    if (!i && count == 2 && (x->kind == FPC || y->kind == FPC)) {
        if (!is(a, x->kind == FPC ? y : x, x->kind == FPC ? EA_ALTER : EA_ALL))
            return 1;
        word(a, 0xF200 | ea_bits(x->kind == FPC ? y : x));
        word(a, 0x8000 | (x->kind == FPC ? 0x2000 : 0) |
                (unsigned)(x->kind == FPC ? x : y)->reg << 10);
        ea_words(a, x->kind == FPC ? y : x, 4);
        return 1;
    }
    if (format < 0)
        format = 2;
    if (!i && count == 2 && x->kind == FPN && y->kind != FPN) {
        if (!is(a, y, format == 2 || format == 3 || format == 5 ? MEM_ALTER : DATA_ALTER))
            return 1;
        word(a, 0xF200 | ea_bits(y));
        word(a, 0x6000 | (unsigned)format << 10 | (unsigned)x->reg << 7);
        ea_words(a, y, fpu_bytes[format]);
        return 1;
    }
    if (i == 0x3A ? count != 1 : count != 2 && !(count == 1 && x->kind == FPN)) {
        error(a, "wrong number of operands");
        return 1;
    }
    if (count == 1)
        y = x;
    if (i != 0x3A && !is(a, y, FPN))
        return 1;
    if (x->kind == FPN) {
        word(a, 0xF200);
        word(a, (long)((unsigned)x->reg << 10 | (i == 0x3A ? 0 : (unsigned)y->reg << 7) | i));
        return 1;
    }
    if (!is(a, x, format == 2 || format == 3 || format == 5 ? EA_MEMORY : EA_DATA))
        return 1;
    word(a, 0xF200 | ea_bits(x));
    word(a, (long)(0x4000u | (unsigned)format << 10 | (i == 0x3A ? 0 : (unsigned)y->reg << 7) | i));
    fpu_ea(a, x, format);
    return 1;
}

/* -------------------------------------------------------------- lines --- */

static void align(struct as *a, long size)
{
    while (a->m->size % size && !a->failed)
        byte(a, 0);
}

static void define(struct as *a, const char *s, long n, long value, int state, int weak)
{
    char name[MB5_ASM_NAME];
    struct mb5_symbol *y;
    int i;

    if (!full_name(a, s, n, name)) {
        error(a, "the name is too long");
        return;
    }
    i = mb5_symbol_make(a->m, name);
    if (i < 0) {
        a->failed = 1;
        return;
    }
    y = &a->m->symbol[i];
    if (y->state != MB5_SYM_UNKNOWN && !(weak && y->weak) && a->round == 1) {
        a->s = s;
        a->e = s + n;
        error(a, "this name exists already");
        return;
    }
    if (y->value != value || y->state != state) {
        y->value = value;
        y->state = (unsigned char)state;
        if (!weak)
            a->moved = 1;
    }
    y->weak = (unsigned char)weak;
    if (state == MB5_SYM_PLACE && *s != '.' && s[n - 1] != '$')
        snprintf(a->scope, sizeof a->scope, "%s", name);
}

static void blank(struct as *a)
{
    while (a->s < a->e && (*a->s == ' ' || *a->s == '\t'))
        a->s++;
}

/* DC.x: the letter of the size */
static void data(struct as *a, int size)
{
    struct operand o;
    const char *s, *p;
    char quote;

    if (size != 'b')
        align(a, 2);
    do {
        blank(a);
        s = a->s;
        if (size == 'b' && s < a->e && (*s == '"' || *s == '\'')) {
            quote = *s++;
            for (; s < a->e; s++)
                if (*s == quote) {
                    if (s + 1 >= a->e || s[1] != quote)
                        break;
                    s++;
                }
            if (s < a->e && (s + 1 == a->e || s[1] == ',' || s[1] == ';' ||
                             isspace((unsigned char)s[1]))) {
                for (p = a->s + 1; p < s; p++) {
                    byte(a, *p);
                    p += *p == quote;
                }
                a->s = s + 1;
                continue;
            }
        }
        if (size == 's' || size == 'd') {
            memset(&o, 0, sizeof o);
            o.s = a->s - 1;                      /* stands for # */
            while (a->s < a->e && *a->s != ',' && !isspace((unsigned char)*a->s))
                a->s++;
            o.e = a->s;
            fpu_constant(a, &o, size == 's' ? 1 : 5);
            continue;
        }
        expression(a, &o.v, 0);
        put(a, &o.v, size == 'b' ? 1 : size == 'w' ? 2 : 4);
    } while (!a->failed && take(a, ','));
}

static void reserve(struct as *a, int size, int fill)
{
    struct value v;
    long n;
    int bytes = size == 'b' ? 1 : size == 'w' ? 2 : size == 'd' ? 8 : size == 'x' ? 12 : 4;

    if (size != 'b')
        align(a, 2);
    n = constant(a);
    memset(&v, 0, sizeof v);
    if (fill && take(a, ','))
        expression(a, &v, 0);
    if (n < 0 || n > 0x800000) {
        if (!a->failed)
            error(a, "the number is too large");
        return;
    }
    if (bytes > 4) {
        n *= bytes / 4;
        bytes = 4;
    }
    while (n-- > 0 && !a->failed)
        put(a, &v, bytes);
}

/* 1: it was a directive */
static int directive(struct as *a, const char *s, long n, int size)
{
    static const char *const ignored[] = {
        "machine", "mc68000", "mc68010", "mc68020", "mc68030", "mc68040", "mc68060", "mc68881",
        "fpu", "opt", "list", "nolist", "ttl", "page", "idnt", "xref", "nref", "text", "data",
        "code", "bss", "near", "far", "p68020", "import"
    };
    char name[MB5_ASM_NAME];
    const char *p;
    long k;
    int i, letter_of = size ? size : 'w';
    size_t z;

    if (same(s, n, "dc")) {
        data(a, letter_of);
    } else if (same(s, n, "ds") || same(s, n, "dcb") || same(s, n, "blk")) {
        reserve(a, letter_of, !same(s, n, "ds"));
    } else if (same(s, n, "even")) {
        align(a, 2);
    } else if (same(s, n, "odd")) {
        if (!(a->m->size & 1))
            byte(a, 0);
    } else if (same(s, n, "align")) {
        k = constant(a);
        if (k < 0 || k > 8)
            error(a, "the number is too large");
        else
            align(a, 1L << k);
    } else if (same(s, n, "cnop")) {
        k = constant(a);
        i = take(a, ',') ? (int)constant(a) : 0;
        if (i < 1 || i > 256 || k < 0) {
            error(a, "the number is wrong");
            return 1;
        }
        align(a, 2);
        while ((a->m->size - k) % i && !a->failed)
            word(a, 0x4E71);
    } else if (same(s, n, "section")) {
        align(a, 4);                             /* all become one block */
        for (p = a->s; p + 3 < a->e; p++)
            if (same(p, 4, "chip"))
                a->m->chip = 1;
        a->s = a->e;
    } else if (same(s, n, "xdef") || same(s, n, "public") || same(s, n, "global")) {
        do {
            blank(a);
            k = a->s < a->e ? name_length(a->s, a->e) : 0;
            if (!k || !full_name(a, a->s, k, name)) {
                error(a, "a name is missing");
                break;
            }
            a->s += k;
            i = mb5_symbol_make(a->m, name);
            if (i >= 0)
                a->m->symbol[i].public = 1;
            blank(a);
        } while (take(a, ','));
    } else if (same(s, n, "end")) {
        a->s = a->e;
    } else {
        for (z = 0; z < sizeof ignored / sizeof *ignored; z++)
            if (same(s, n, ignored[z])) {
                a->s = a->e;
                return 1;
            }
        return 0;
    }
    return 1;
}

static void command(struct as *a, const char *s, long n, int size)
{
    static const char formats[] = "lsxpwdb";
    struct operand o[3];
    const char *p;
    int count = 0, bytes, i, code = -1;
    size_t k;

    align(a, 2);
    a->start = a->m->size;
    memset(&o[0], 0, sizeof o[0]);
    for (k = 0; k < 7; k++)                      /* the first 7 have no operands: a remark */
        if (same(s, n, commands[k].name) && !size) {
            word(a, commands[k].code);
            a->s = a->e;
            return;
        }
    if (same(s, n, "fnop"))
        a->s = a->e;
    if (a->s < a->e && *a->s != ';')
        do {
            if (count == 3) {
                error(a, "too many operands");
                return;
            }
            operand(a, &o[count++]);
        } while (!a->failed && take(a, ','));
    if (a->failed)
        return;
    if (tolower((unsigned char)*s) == 'f') {
        p = size ? strchr(formats, size) : NULL;
        if (!a->fpu) {
            a->s = s;
            a->e = s + n;
            error(a, "this needs an FPU");
            return;
        }
        if (fpu_command(a, s, n, p ? (int)(p - formats) : -1, o, count))
            return;
    }
    bytes = size == 'b' ? 1 : size == 'w' ? 2 : size == 'l' ? 4 : 0;
    for (k = 7; k < sizeof commands / sizeof *commands; k++)
        if (same(s, n, commands[k].name)) {
            if (a->cpu * 1 < (commands[k].cpu == 10 ? 20 : commands[k].cpu)) {
                error(a, commands[k].cpu > 20 ? "this needs a 68040" : "the 68000 cannot do this");
                return;
            }
            if (size && !(bytes & commands[k].sizes)) {
                error(a, "the size is wrong");
                return;
            }
            if (!size && commands[k].sizes == L)
                bytes = 4;
            else if (!size && commands[k].sizes == B)
                bytes = 1;
            encode(a, &commands[k], bytes, o, count);
            return;
        }
    i = tolower((unsigned char)*s);
    if (i == 'b' && n > 1) {
        code = same(s, n, "bra") ? 0 : same(s, n, "bsr") ? 1 : condition(s + 1, n - 1);
        if (code >= 0 && (code > 1 || same(s, n, "bra") || same(s, n, "bsr"))) {
            if (count != 1) {
                error(a, "wrong number of operands");
                return;
            }
            if (size && size != 'b' && size != 's' && size != 'w' && size != 'l') {
                error(a, "the size is wrong");
                return;
            }
            branch(a, 0x6000u | (unsigned)code << 8, &o[0],
                   !size ? -1 : size == 'b' || size == 's' ? 0 : size == 'w' ? 1 : 2);
            return;
        }
    }
    if (i == 'd' && n > 2 && tolower((unsigned char)s[1]) == 'b') {
        code = same(s, n, "dbra") ? 1 : condition(s + 2, n - 2);
        if (code >= 0) {
            if (count != 2) {
                error(a, "wrong number of operands");
            } else if (is(a, &o[0], DN) && is(a, &o[1], ABSW | ABSL)) {
                word(a, 0x50C8 | (long)code << 8 | o[0].reg);
                put_distance(a, &o[1].v, a->start + 2, 2);
            }
            return;
        }
    }
    if (i == 's' && n > 1 && (code = condition(s + 1, n - 1)) >= 0) {
        if (count != 1) {
            error(a, "wrong number of operands");
        } else if (is(a, &o[0], DATA_ALTER)) {
            word(a, 0x50C0 | (long)code << 8 | (long)ea_bits(&o[0]));
            ea_words(a, &o[0], 1);
        }
        return;
    }
    if (n > 4 && same(s, 4, "trap") && (code = condition(s + 4, n - 4)) >= 0) {
        if (!a->cpu) {
            error(a, "the 68000 cannot do this");
        } else if (!count) {
            word(a, 0x50FC | (long)code << 8);
        } else if (count == 1 && is(a, &o[0], IMM)) {
            word(a, (size == 'l' ? 0x50FB : 0x50FA) | (long)code << 8);
            ea_words(a, &o[0], size == 'l' ? 4 : 2);
        }
        return;
    }
    a->s = s;
    a->e = s + n;
    error(a, "the assembler does not know this");
}

/* IF and its friends; 1: the line is done */
static int condition_line(struct as *a, const char *s, long n)
{
    static const char *const names[] = {"ifeq", "ifne", "ifgt", "ifge", "iflt", "ifle", "ifd", "ifnd", "if"};
    char name[MB5_ASM_NAME];
    int i, yes = 0;
    long v, k;

    for (i = 0; i < 9; i++)
        if (same(s, n, names[i]))
            break;
    if (i < 9) {
        a->ifs++;
        if (a->skip) {
            a->skip++;
            return 1;
        }
        if (i == 6 || i == 7) {
            k = a->s < a->e ? name_length(a->s, a->e) : 0;
            if (!k || !full_name(a, a->s, k, name))
                error(a, "a name is missing");
            else {
                k = mb5_symbol_find(a->m, name);
                yes = (k >= 0 && a->m->symbol[k].state) == (i == 6);
            }
        } else {
            v = constant(a);
            yes = i == 0 ? v == 0 : i == 2 ? v > 0 : i == 3 ? v >= 0 : i == 4 ? v < 0
                : i == 5 ? v <= 0 : v != 0;
        }
        a->skip = !yes;
        return 1;
    }
    if (same(s, n, "endc") || same(s, n, "endif")) {
        if (!a->ifs--)
            error(a, "there is no IF");
        if (a->skip)
            a->skip--;
        return 1;
    }
    if (same(s, n, "else") || same(s, n, "elseif")) {
        if (!a->ifs)
            error(a, "there is no IF");
        if (a->skip < 2)
            a->skip = !a->skip;
        return 1;
    }
    return a->skip;
}

static void line(struct as *a, const char *s, const char *e)
{
    const char *label = NULL, *word_at;
    long label_length = 0, n;
    int size = 0, first;

    while (e > s && (e[-1] == '\r' || e[-1] == ' ' || e[-1] == '\t'))
        e--;
    a->s = s;
    a->e = e;
    a->start = a->m->size;
    if (s == e || *s == '*' || *s == ';')
        return;
    first = *s != ' ' && *s != '\t';
    blank(a);
    if (a->s == e || *a->s == ';' || *a->s == '*')
        return;
    n = name_length(a->s, e);
    if (n && a->s + n < e && a->s[n] == ':') {
        label = a->s;
        label_length = n;
        a->s += n;
        while (a->s < e && *a->s == ':')
            a->s++;
    } else if (first && n) {
        label = a->s;
        label_length = n;
        a->s += n;
    }
    blank(a);
    word_at = a->s;
    n = a->s < e && *a->s != ';' ? name_length(a->s, e) : 0;
    if (!n && a->s < e && *a->s == '=' && label && !a->skip) {
        a->s++;
        blank(a);
        {
            struct value v;

            expression(a, &v, 0);
            if (v.base == 2)
                v.base = 0;
            define(a, label, label_length, v.v, v.base ? MB5_SYM_PLACE : MB5_SYM_NUMBER, 0);
        }
        return;
    }
    a->s += n;
    if (a->s + 1 < e && *a->s == '.') {
        size = tolower((unsigned char)a->s[1]);
        a->s += 2;
    }
    if (n && a->s < e && !isspace((unsigned char)*a->s) && *a->s != ';') {
        a->s = word_at;
        if (!a->skip)
            error(a, "the assembler does not know this");
        return;
    }
    blank(a);
    if (n && condition_line(a, word_at, n))
        return;
    if (a->skip)
        return;
    if (n && label && (same(word_at, n, "equ") || same(word_at, n, "set"))) {
        struct value v;

        expression(a, &v, 0);
        if (v.base == 2)
            v.base = 0;
        define(a, label, label_length, v.v, v.base ? MB5_SYM_PLACE : MB5_SYM_NUMBER,
               same(word_at, n, "set"));
        return;
    }
    if (label) {
        /* code and words lie at even places, and so does their label */
        if (n && !(size == 'b' && (same(word_at, n, "dc") || same(word_at, n, "ds") ||
                                   same(word_at, n, "dcb") || same(word_at, n, "blk"))))
            align(a, 2);
        define(a, label, label_length, a->m->size, MB5_SYM_PLACE, 0);
    }
    a->start = a->m->size;
    if (!n) {
        if (a->s < e && *a->s != ';') {
            a->s = word_at;
            error(a, "the assembler does not know this");
        }
        return;
    }
    if (a->failed || directive(a, word_at, n, size) || a->failed)
        return;
    command(a, word_at, n, size);
    if (!a->failed && a->s < a->e && !isspace((unsigned char)*a->s) && *a->s != ';')
        error(a, "this does not belong here");
}

int mb5_assemble(struct mb5_machine *m, const struct mb5_asm_text *text, int texts,
                 int cpu, int fpu)
{
    struct as a;
    long start;
    int i, refs = m->refs, done = 0;
    const char *s, *e, *end;

    memset(&a, 0, sizeof a);
    a.m = m;
    a.cpu = cpu;
    a.fpu = fpu;
    if (!mb5_machine_zeros(m, 0))
        return 0;
    start = m->size;
    while (!a.failed && !done) {
        a.round++;
        done = a.last;
        a.moved = 0;
        a.branch_at = 0;
        m->size = start;
        m->refs = refs;
        *a.scope = '\0';
        for (i = 0; i < texts && !a.failed; i++) {
            a.line = text[i].line;
            a.ifs = a.skip = 0;
            align(&a, 2);
            if (text[i].label)
                define(&a, text[i].label, (long)strlen(text[i].label), m->size, MB5_SYM_PLACE, 0);
            s = text[i].text;
            end = s + text[i].length;
            for (; s < end && !a.failed; s = e + 1, a.line++) {
                e = memchr(s, '\n', (size_t)(end - s));
                if (!e)
                    e = end;
                if (*s == '\001') {              /* a mark of the preprocessor */
                    for (a.line = 0, s++; s < e; s++)
                        a.line = a.line * 10 + *s - '0';
                    a.line--;
                    continue;
                }
                line(&a, s, e);
            }
            if (!a.failed && a.ifs) {
                a.s = a.e = "";
                error(&a, "ENDC is missing");
            }
            align(&a, 2);
            if (text[i].leave)
                word(&a, 0x4E75);
        }
        if (!a.moved && !a.last && a.round > 1)
            a.last = 1;
        else if (a.round > 200 && !a.last) {
            a.s = a.e = "";
            error(&a, "the sizes never settle");
        }
    }
    free(a.branch);
    return !a.failed && mb5_machine_zeros(m, 0);
}

/* -------------------------------------------------------------- linker --- */

static void patch(unsigned char *at, long n, int size)
{
    while (size--) {
        at[size] = (unsigned char)n;
        n >>= 8;
    }
}

int mb5_link(struct mb5_machine *m)
{
    const struct mb5_symbol *s;
    struct mb5_ref *r;
    long v, *more;
    int i, size, place;

    for (i = 0; i < m->symbols; i++)
        if (!m->symbol[i].state && m->symbol[i].common) {
            if (!mb5_machine_zeros(m, 0))
                return 0;
            m->symbol[i].value = m->size;
            m->symbol[i].state = MB5_SYM_PLACE;
            if (!mb5_machine_zeros(m, m->symbol[i].common))
                return 0;
        }
    for (i = 0; i < m->refs; i++) {
        r = &m->ref[i];
        s = r->symbol < 0 ? NULL : &m->symbol[r->symbol];
        if (s && !s->state)
            return fail(m, r->line, "nobody has this name", s->name, (long)strlen(s->name));
        v = (s ? s->value : 0) + r->add;
        place = !s || s->state == MB5_SYM_PLACE;
        size = r->kind % 3 == 0 ? 4 : r->kind % 3 == 1 ? 2 : 1;
        if (r->kind >= MB5_REF_PC32) {
            if (!place)
                return fail(m, r->line, "this is no place in the program", s->name, (long)strlen(s->name));
            v -= r->at;
        } else if (place) {
            if (size != 4)
                return fail(m, r->line, "an address needs 32 bits", s ? s->name : "", s ? (long)strlen(s->name) : 0);
            more = grow(m, m->reloc, &m->reloc_room, m->relocs, sizeof *more);
            if (!more)
                return 0;
            m->reloc = more;
            m->reloc[m->relocs++] = r->at;
        }
        if ((size == 2 && (v < -32768 || v > (r->kind < MB5_REF_PC32 ? 65535 : 32767))) ||
            (size == 1 && (v < -128 || v > (r->kind < MB5_REF_PC32 ? 255 : 127))))
            return fail(m, r->line, "it is too far away", s ? s->name : "", s ? (long)strlen(s->name) : 0);
        patch(m->data + r->at, v, size);
    }
    m->refs = 0;
    return 1;
}
