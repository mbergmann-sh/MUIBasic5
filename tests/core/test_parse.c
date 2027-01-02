/*
 * Tests for the parser and the checks (core/src/mb5_parse.c, mb5_check.c).
 * Build and run with "make test-host". Arguments: names of pairs NAME.tok and
 * NAME.asc; both must give the same tree.
 *
 * Trees are written as (word child child ...), see write_node().
 */
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include "mb5_parse.h"
#include "mb5_tok.h"

#define A MB5_AMIGABASIC
#define C MB5_ACE
#define M MB5_MB5

struct text {
    char *s;
    long  used, room;
};

static int put(void *ctx, const char *s, long length)
{
    struct text *t = ctx;

    if (t->used + length + 1 > t->room) {
        t->room = (t->used + length + 1) * 2;
        t->s = realloc(t->s, (size_t)t->room);
        if (!t->s)
            exit(20);
    }
    if (length)
        memcpy(t->s + t->used, s, (size_t)length);
    t->used += length;
    t->s[t->used] = 0;
    return 1;
}

static void puts_to(struct text *t, const char *s)
{
    put(t, s, (long)strlen(s));
}

/* Name, number or text as in the source; kind and op only where needed. */
static void write_node(struct text *t, const struct mb5_node *n)
{
    static const char *const kind[] = {
        "_", "", "", "", "", "idx", "->", "@", "", "", "", "", "", "pt", "rect",
        "do", "label", "", "=", "call", "if", "for", "loop", "case", "on",
        "data", "", "", "", "deffn", "", "generic", "declare", "params", "to",
        "directive", ""
    };
    const struct mb5_node *c;
    char sign[2] = {0, 0};
    const char *op = "";
    int list = n->child || n->kind == MB5_N_BLOCK || n->kind == MB5_N_PARAMS ||
               n->kind == MB5_N_COMMAND || n->kind == MB5_N_LABEL ||
               n->kind == MB5_N_TARGET;
    int gap = 0;

    if (n->op >= MB5_OP_LE) {
        op = n->op == MB5_OP_LE ? "<=" : n->op == MB5_OP_GE ? ">=" : "<>";
    } else if (n->op >= MB5_OP_SIGN) {
        sign[0] = (char)(n->op - MB5_OP_SIGN);
        op = sign;
    } else if (n->op >= 0) {
        op = mb5_keyword(n->op);
    }
    if (list)
        puts_to(t, "(");
    if (n->kind == MB5_N_INDIRECT) {
        sign[0] = (char)n->type;
        puts_to(t, "*");
        op = sign;
    } else {
        puts_to(t, kind[n->kind]);
        gap = kind[n->kind][0] != 0;
    }
    if (*op) {
        puts_to(t, gap ? " " : "");
        puts_to(t, op);
        gap = 1;
    }
    if (n->text && n->kind != MB5_N_WORD) {
        puts_to(t, gap ? " " : "");
        put(t, n->text, n->length);
        gap = 1;
    } else if (n->text && n->op < 0) {
        puts_to(t, "'");
        put(t, n->text, n->length);
        puts_to(t, "'");
    }
    if (n->type && n->kind != MB5_N_FUNCTION && n->kind != MB5_N_STRING &&
        n->kind != MB5_N_ATOM && n->kind != MB5_N_ADDRESS &&
        n->kind != MB5_N_INDIRECT) {
        sign[0] = (char)n->type;
        puts_to(t, sign);
    }
    if (n->tname) {
        puts_to(t, ":");
        put(t, n->tname, n->tlength);
    }
    for (c = n->child; c; c = c->next) {
        puts_to(t, " ");
        write_node(t, c);
    }
    if (list)
        puts_to(t, ")");
}

static void on_error(void *ctx, const struct mb5_error *e)
{
    char line[200];

    snprintf(line, sizeof line, "%ld:%ld %s %.*s;", e->line, e->column,
             mb5_error_text(e->code), (int)e->length, e->detail ? e->detail : "");
    puts_to(ctx, line);
}

/* The tree as text, or the errors. Statements only, without the outer block. */
static void parse(struct text *out, const char *source, long length, int dialect)
{
    struct mb5_tree tree;
    struct text errors = {NULL, 0, 0};
    const struct mb5_node *n;

    put(&errors, "", 0);
    out->used = 0;
    put(out, "", 0);
    mb5_parse(&tree, source, length, (enum mb5_dialect)dialect, on_error, &errors);
    if (!tree.errors)
        mb5_check(&tree, on_error, &errors);
    if (tree.errors)
        puts_to(out, errors.s);
    else
        for (n = tree.root->child->child; n; n = n->next) {
            if (out->used)
                puts_to(out, " ");
            write_node(out, n);
        }
    mb5_tree_free(&tree);
    free(errors.s);
}

static const struct {
    int         dialect;
    const char *source, *want;
} cases[] = {
    /* order of operators */
    {C, "a=1;", "(= a 1)"},
    {C, "a=1;:b=2", "(= a 1) (= b 2)"},
    {A, "a=1+2*3", "(= a (+ 1 (* 2 3)))"},
    {A, "a=1-2-3", "(= a (- (- 1 2) 3))"},
    {A, "a=-2^2", "(= a (- (^ 2 2)))"},
    {A, "a=2^-1", "(= a (^ 2 (- 1)))"},
    {A, "a=2^3^4", "(= a (^ (^ 2 3) 4))"},
    {A, "a=b\\c*d MOD e+f", "(= a (+ (MOD (\\ b (* c d)) e) f))"},
    {A, "a=NOT b=c AND d OR e", "(= a (OR (AND (NOT (= b c)) d) e))"},
    {A, "a=b XOR c EQV d IMP e", "(= a (IMP (EQV (XOR b c) d) e))"},
    {A, "a=b=<c", "(= a (<= b c))"},
    {A, "a=b><c", "(= a (<> b c))"},
    {A, "a=b = > c", "(= a (>= b c))"},
    {A, "a=(1+2)*3", "(= a (* (+ 1 2) 3))"},
    /* statements */
    {A, "10 PRINT a;b,\"x\":?", "(label 10) (PRINT a ; b , \"x\") (PRINT)"},
    {A, "start: GOTO start", "(label start) (GOTO (to start))"},
    {A, "PRINT#1,USING \"##\";a", "(PRINT (# 1) (USING \"##\") a)"},
    {A, "IF a THEN 10 ELSE b=1\n10", "(if a (do (GOTO (to 10))) (do (= b 1))) (label 10)"},
    {A, "IF a GOTO x\nx:", "(if a (do (GOTO (to x)))) (label x)"},
    {A, "IF a THEN x\nx:", "(if a (do (GOTO (to x)))) (label x)"},
    {A, "IF a THEN b=1:c=2:ELSE d=3", "(if a (do (= b 1) (= c 2)) (do (= d 3)))"},
    {A, "IF a THEN IF b THEN c=1 ELSE c=2",
        "(if a (do (if b (do (= c 1)) (do (= c 2)))))"},
    {A, "IF a THEN\nb=1\nELSEIF c THEN\nb=2\nELSE\nb=3\nEND IF",
        "(if a (do (= b 1)) (do (if c (do (= b 2)) (do (= b 3)))))"},
    {A, "FOR i=1 TO 9 STEP 2:NEXT", "(for i 1 9 2 (do))"},
    {A, "FOR i=1 TO 2\nFOR j=1 TO 2\na=i\nNEXT j,i\nb=1",
        "(for i 1 2 _ (do (for j 1 2 _ (do (= a i))))) (= b 1)"},
    {A, "WHILE a\na=a-1\nWEND", "(loop WHILE a (do (= a (- a 1))))"},
    {A, "DATA a b , \"x,y\",,1:a=1", "(data 'a b' '\"x,y\"' '' '1') (= a 1)"},
    {A, "DEFINT a-c,x", "(DEFINT 'a' 'c' 'x')"},
    {A, "DIM SHARED a$(5),b", "(DIM (a$ 5) b)"},
    {A, "LINE (1,2)-(3,4),5,bf", "(LINE (pt 1 2) (pt 3 4) 5 'bf')"},
    {A, "LINE -STEP(3,4)", "(LINE (pt STEP 3 4))"},
    {A, "CIRCLE (1,2),3,,4", "(CIRCLE (pt 1 2) 3 _ 4)"},
    {A, "WINDOW 1,,(0,0)-(9,9)", "(WINDOW 1 _ (rect (pt 0 0) (pt 9 9)))"},
    {A, "OPEN \"f\" FOR INPUT AS #1 LEN=9", "(OPEN \"f\" FOR INPUT AS 1 LEN 9)"},
    {A, "OPEN \"O\",#1,\"f\"", "(OPEN \"O\" 1 \"f\")"},
    {A, "ON a GOSUB x,20\nx:\n20", "(on GOSUB a (to x) (to 20)) (label x) (label 20)"},
    {A, "ON TIMER(5) GOSUB x\nx:", "(on GOSUB (TIMER 5) (to x)) (label x)"},
    {A, "ON ERROR GOTO 0", "(on GOTO ERROR (to 0))"},
    {A, "s 1!,b\nSUB s(x,y) STATIC\nEND SUB",
        "(call (idx s 1! b)) (SUB s (params x y) STATIC (do))"},
    {A, "CALL s(1!)\nSUB s(x) STATIC\nEND SUB",
        "(call (idx s 1!)) (SUB s (params x) STATIC (do))"},
    {A, "a(1)=2", "(= (idx a 1) 2)"},
    {A, "DEF FNa(x)=x*2", "(deffn a (params x) (* x 2))"},
    {A, "DEF FNa$(x)=\"b\"\na(1)=2:b$=FNa$(3)+FN a$(4)",
        "(deffn a$ (params x) \"b\") (= (idx a 1) 2) "
        "(= b$ (+ (idx a$ 3) (idx a$ 4)))"},
    {A, "a=FNb(1)", "1:5 unknown name: b;"},
    /* measured with the original, see tests/amigabasic/syntax.py */
    {A, "TIME$=\"10:00:00\"", "1:1 syntax error at TIME$;"},
    {A, "COLOR", "1:6 expression expected at ;"},
    {A, "COLOR ,0", "(COLOR _ 0)"},
    {A, "LINE (1,2)", "1:11 expected: -;"},
    {A, "PUT STEP(1,1),g%", "1:5 expression expected at STEP;"},
    {A, "a=UBOUND(g%())", "1:10 syntax error at ();"},
    {A, "a=EOF(#1)", "1:7 expression expected at #;"},
    {A, "PRINT #2", "1:9 expected: ,;"},
    {A, "ON TIMER GOSUB q\nq:", "1:10 expected: (;"},
    {A, "ON MOUSE GOTO q\nq:", "1:10 expected: GOSUB;"},
    {A, "DEF FNd(x)=x\na=FNd", "2:5 wrong number of arguments: d;"},
    {A, "SHARED a", "1:1 syntax error at SHARED;"},
    {A, "OPTION BASE 2", "1:13 expected: 0 or 1;"},
    {A, "DIM p(3)\nERASE p()", "2:7 syntax error at ();"},
    {A, "OBJECT.PLANES 1", "1:16 expected: ,;"},
    {A, "SCROLL STEP(0,0)-(9,9),1,1", "1:8 syntax error at STEP;"},
    {A, "a=1.5 2", "(= a 1.5 2)"},
    {A, "s 1\nSUB s(x) STATIC\nEND SUB", "1:3 type mismatch: SINGLE expected;"},
    {A, "s 1!\ns a\ns a%+1!\nSUB s(x) STATIC\nEND SUB",
        "(call (idx s 1!)) (call (idx s a)) (call (idx s (+ a% 1!))) "
        "(SUB s (params x) STATIC (do))"},
    {A, "s a%\nDEFINT x\nSUB s(x) STATIC\nEND SUB",
        "(call (idx s a%)) (DEFINT 'x') (SUB s (params x) STATIC (do))"},
    {A, "IF 1 THEN s\nSUB s STATIC\nEND SUB", "1:11 label not found: s;"},
    {A, "POKEW(a&)=5", "1:12 expected: ,;"},
    {A, "PRINT 1 2;3", "(PRINT 1 2 ; 3)"},
    {A, "MID$(a$,2,1)=\"b\"", "(MID$ a$ 2 1 \"b\")"},
    {A, "repeat=1", "(= repeat 1)"},
    /* ACE */
    {C, "REPEAT\n++a\nUNTIL a>3", "(loop REPEAT (> a 3) (do (= + a)))"},
    {C, "a = { no\nmore } 1", "(= a 1)"},
    {C, "a = 1 + ~\n2", "(= a (+ 1 2))"},
    {C, "/* x\n*/ a=1", "(= a 1)"},
    {C, "*%x := 5", "(= (*% x) 5)"},
    {C, "a=*&b", "(= a (*& b))"},
    {C, "STRUCT p\nLONGINT x\nEND STRUCT\nDECLARE STRUCT p *q\nq->x=1",
        "(STRUCT p x&) (declare STRUCT:p qo:p) (= (-> x q) 1)"},
    {C, "CASE\na=1 : b=1 : c=1\na=2 : b=2\nEND CASE",
        "(case CASE (= a 1) (do (= b 1) (= c 1)) (= a 2) (do (= b 2)))"},
    {C, "CONST a=1,b=2", "(CONST (a 1) (b 2))"},
    {C, "ASSEM\n move.l d0,d1\nEND ASSEM", NULL},
    {C, "GADGET 1,ON,\"a\",(1,2)-(3,4),BUTTON",
        "(GADGET 1 ON \"a\" (rect (pt 1 2) (pt 3 4)) BUTTON)"},
    {C, "#include <a.h>", "directive #include <a.h>"},
    /* errors: line and column */
    {A, "a=1\nb=(2", "2:5 expected: );"},
    {A, "PRINT 1+", "1:9 expression expected at ;"},
    {A, "a=1 b=2", "1:5 syntax error at b;"},
    {A, "SAY \"A\",18", "1:9 array expected at 18;"},
    {A, "SAY \"A\",", "1:9 array expected at ;"},
    {A, "READ 5", "1:6 variable expected at 5;"},
    {A, "GOTO ,", "1:6 label expected at ,;"},
    {A, "DEFINT 5", "1:8 letter expected at 5;"},
    {A, "SUB 5 STATIC\nEND SUB", "1:5 name expected at 5;"},
    {A, "FOR i=1 TO 2\na=1", "1:1 block without end: FOR;"},
    {A, "NEXT", "1:1 end without block: NEXT;"},
    {A, "IF a", "1:5 expected: THEN;"},
    {A, "GOTO x", "1:6 label not found: x;"},
    {A, "x:\nx:", "2:1 label defined twice: x;"},
    {A, "a$=1", "1:4 type mismatch: text expected;"},
    {A, "a=1+\"b\"", "1:5 type mismatch: number expected;"},
    {A, "a$=b$*2", "1:4 type mismatch: number expected;"},
    {A, "DEFSTR a\na=1", "2:3 type mismatch: text expected;"},
    {A, "CALL s", "1:6 unknown name: s;"},
    {A, "s 1\nSUB s STATIC\nEND SUB", "1:1 wrong number of arguments: s;"},
    {A, "++a", "1:1 syntax error at +;"},
    {A, "a=)\nb=)\nc=1", "1:3 expression expected at );2:3 expression expected at );"},
    {C, "SUB w TASKPROC\nEND SUB\nw", "3:1 cannot be called from BASIC: w;"},
    {C, "SUB w(a) TASKPROC\nEND SUB", "1:1 wrong number of arguments: w;"},
    {C, "PRITN \"x\"", "1:7 syntax error at \"x\";"},
};

static unsigned char *load(const char *base, const char *ext, long *size)
{
    char name[500];
    unsigned char *data;
    FILE *f;

    snprintf(name, sizeof name, "%s%s", base, ext);
    f = fopen(name, "rb");
    if (!f) {
        printf("cannot open %s\n", name);
        exit(20);
    }
    fseek(f, 0, SEEK_END);
    *size = ftell(f);
    rewind(f);
    data = malloc((size_t)*size + 1);
    if (!data || fread(data, 1, (size_t)*size, f) != (size_t)*size)
        exit(20);
    fclose(f);
    return data;
}

/* SAVE "x",A of the original loses these four characters, our reader keeps
 * them (docs/TOKENFORMAT.md), so they must not count as a difference. */
static long without_lost(char *s, long length)
{
    long i, k = 0;

    for (i = 0; i < length; i++)
        if (!memchr("\xf8\xfa\xfc\xfe", s[i], 4))
            s[k++] = s[i];
    return k;
}

/* Damaged programs must give errors, not crash. */
static void damage(const char *source, long length, int dialect)
{
    static const char some[] = "():,;=\"'#*{}~<>-+ \n0aE";
    struct mb5_tree tree;
    char *copy = malloc((size_t)length + 1);
    int i, j;

    if (!copy)
        exit(20);
    for (i = 0; i < 150; i++) {
        memcpy(copy, source, (size_t)length);
        for (j = 0; j < 5; j++)
            copy[rand() % length] = some[rand() % (int)(sizeof some - 1)];
        mb5_parse(&tree, copy, rand() % 3 ? length : rand() % length,
                  (enum mb5_dialect)dialect, NULL, NULL);
        if (!tree.errors)
            mb5_check(&tree, NULL, NULL);
        mb5_tree_free(&tree);
    }
    free(copy);
}

int main(int argc, char **argv)
{
    int i, passed = 0, failed = 0, ok;
    struct text got = {NULL, 0, 0}, other = {NULL, 0, 0};

    for (i = 0; i < (int)(sizeof cases / sizeof *cases); i++) {
        parse(&got, cases[i].source, (long)strlen(cases[i].source),
              cases[i].dialect);
        ok = cases[i].want ? !strcmp(got.s, cases[i].want)
                           : strstr(got.s, "move.l d0,d1") != NULL;
        passed += ok;
        failed += !ok;
        if (!ok)
            printf("FAILED: %s\n  want %s\n  got  %s\n", cases[i].source,
                   cases[i].want ? cases[i].want : "(the assembler text)", got.s);
    }
    /* deep nesting stops with an error */
    other.used = 0;
    puts_to(&other, "a=");
    for (i = 0; i < 5000; i++)
        puts_to(&other, "(");
    parse(&got, other.s, other.used, A);
    ok = strstr(got.s, "nested too deep") != NULL;
    passed += ok;
    failed += !ok;
    if (!ok)
        printf("FAILED: nesting\n");

    for (i = 1; i < argc; i++) {
        struct text list = {NULL, 0, 0};
        long size, asc_size, line;
        unsigned char *tok = load(argv[i], ".tok", &size);
        unsigned char *asc = load(argv[i], ".asc", &asc_size);

        put(&list, "", 0);
        ok = mb5_tok_list(tok, size, put, &list, &line) == MB5_TOK_OK;
        list.used = without_lost(list.s, list.used);
        asc_size = without_lost((char *)asc, asc_size);
        parse(&got, list.s, list.used, A);
        parse(&other, (char *)asc, asc_size, A);
        ok = ok && !strcmp(got.s, other.s);
        passed += ok;
        failed += !ok;
        if (!ok)
            printf("FAILED: %s: different trees\n", argv[i]);
        damage((char *)asc, asc_size, A);
        damage((char *)asc, asc_size, C);
        damage((char *)asc, asc_size, M);
        free(tok);
        free(asc);
        free(list.s);
    }
    free(got.s);
    free(other.s);
    printf("parser: %d passed, %d failed\n", passed, failed);
    return failed != 0;
}
