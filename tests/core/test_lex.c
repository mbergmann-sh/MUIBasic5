/* Unit test for core/src/mb5_lex.c; runs on the host and on the Amiga. */
#include <stdio.h>
#include <string.h>
#include "mb5_lex.h"

static int passed, failed;

/* K keyword, N name, 9 number, S string, C comment, O operator, A atom, X other */
static enum mb5_dialect dialect = MB5_AMIGABASIC;

static void check(const char *line, const char *expected)
{
    static const char letter[] = "-KN9SCOAX";
    struct mb5_lexer lx;
    struct mb5_token t;
    char got[512];
    size_t n = 0;

    got[0] = '\0';
    mb5_lex_init(&lx, line, (long)strlen(line));
    lx.dialect = dialect;
    while (mb5_lex_next(&lx, &t) != MB5_T_END && n < sizeof got - 80) {
        n += sprintf(got + n, "%s%c<%.*s>", n ? " " : "", letter[t.cls],
                     (int)(t.length > 60 ? 60 : t.length), line + t.start);
        if (t.length < 1) {
            strcat(got, " EMPTY TOKEN");
            break;
        }
    }
    if (strcmp(got, expected) == 0)
        passed++;
    else {
        failed++;
        printf("FAIL: %s\n  expected %s\n  got      %s\n", line, expected, got);
    }
}

static void capitals(const char *text, const char *expected, long words)
{
    char got[512];
    int in_comment = 0;
    long n;

    strcpy(got, text);
    n = mb5_lex_capitals(got, (long)strlen(got), dialect, &in_comment);
    if (!strcmp(got, expected) && n == words)
        passed++;
    else {
        failed++;
        printf("FAIL: capitals, %ld words\n  expected %s\n  got      %s\n", n, expected, got);
    }
}

int main(void)
{
    int i;

    check("", "");
    check("  \n", "");
    check("PRINT \"Hallo\"\n", "K<PRINT> S<\"Hallo\">");
    check("print \"open\n", "K<print> S<\"open>");
    check("?a%;b$", "O<?> N<a%> O<;> N<b$>");
    check("FOR i%=1 TO 10:NEXT i%",
          "K<FOR> N<i%> O<=> 9<1> K<TO> 9<10> O<:> K<NEXT> N<i%>");
    /* A keyword needs a delimiter, in contrast to older Microsoft BASICs. */
    check("FORT=PRINTER", "N<FORT> O<=> N<PRINTER>");
    check("total.sum!=LEFT$(a$,1)",
          "N<total.sum!> O<=> K<LEFT$> O<(> N<a$> O<,> 9<1> O<)>");
    check("left=1", "N<left> O<=> 9<1>");
    check("OBJECT.X 1,5", "K<OBJECT.X> 9<1> O<,> 9<5>");
    check("a=1 ' PRINT \"x\"", "N<a> O<=> 9<1> C<' PRINT \"x\">");
    check("REM PRINT 1:GOTO 2\n", "C<REM PRINT 1:GOTO 2>");
    check("REMARK=1", "N<REMARK> O<=> 9<1>");
    check("x=1:rem", "N<x> O<=> 9<1> O<:> C<rem>");
    check("DATA for,\"a:b\",12:PRINT",
          "K<DATA> N<for> O<,> S<\"a:b\"> O<,> 9<12> O<:> K<PRINT>");
    check("a=&HFF+&O17+&7", "N<a> O<=> 9<&HFF> O<+> 9<&O17> O<+> 9<&7>");
    check("1.5D-3 2e+4 5# 7& 1!",
          "9<1.5D-3> 9<2e+4> 9<5#> 9<7&> 9<1!>");
    check("1E10", "9<1E10>");
    check("1.5 .5", "9<1.5> 9<.5>");
    /* digits after a blank belong to the number, also behind a point: the
     * original takes a=1.5 2 without an error (syntax.py) */
    check("1.5 2", "9<1.5 2>");
    /* No digits behind E: the E starts a word of its own. */
    check("10 END", "9<10> K<END>");
    check("10ELSE", "9<10> K<ELSE>");
    check("IF a<>b AND c>=d THEN 100",
          "K<IF> N<a> O<<> O<>> N<b> K<AND> N<c> O<>> O<=> N<d> K<THEN> 9<100>");
    check("PRINT #1,x", "K<PRINT> O<#> 9<1> O<,> N<x>");
    check("a\\b^2", "N<a> O<\\> N<b> O<^> 9<2>");
    check("a{\xe4", "N<a> X<{> X<\xe4>");
    check("DATE$ TIME$ TIMER", "K<DATE$> K<TIME$> K<TIMER>");

    /* Not reserved in the original, see tests/amigabasic/original/words.tok */
    check("free=1:LCASE$", "N<free> O<=> 9<1> O<:> N<LCASE$>");
    check("repeat a_b", "N<repeat> N<a> X<_> N<b>");
    check("DATA 'x,rem", "K<DATA> X<'> N<x> O<,> N<rem>");

    dialect = MB5_ACE;
    check("FREE a_b:LCASE$", "K<FREE> N<a_b> O<:> K<LCASE$>");
    check("a->b_c=#:ok_1-1", "N<a> O<-\x3E> N<b_c> O<=> A<#:ok_1> O<-> 9<1>");
    check("x=1{note}:y=2{open", "N<x> O<=> 9<1> C<{note}> O<:> N<y> O<=> 9<2> C<{open>");
    check("PRINT #1,a", "K<PRINT> O<#> 9<1> O<,> N<a>");
    dialect = MB5_AMIGABASIC;

    for (i = 1; mb5_keyword(i); i++) {
        if (strcmp(mb5_keyword(i - 1), mb5_keyword(i)) < 0)
            passed++;
        else {
            failed++;
            printf("FAIL: keyword table not sorted at %s\n", mb5_keyword(i));
        }
    }
    for (i = 0; mb5_keyword(i); i++) {
        struct mb5_lexer lx;
        struct mb5_token t;
        const char *k = mb5_keyword(i);
        mb5_lex_init(&lx, k, (long)strlen(k));
        lx.dialect = MB5_MB5;
        mb5_lex_next(&lx, &t);
        if (t.length == (long)strlen(k) &&
            (t.keyword == i || (!strcmp(k, "REM") && t.cls == MB5_T_COMMENT)))
            passed++;
        else {
            failed++;
            printf("FAIL: keyword %s is not recognised\n", k);
        }
    }
    dialect = MB5_AMIGABASIC;
    capitals("for i=1 to 10 : Print \"for\"; printer, Left$(a$,1) ' next\nnext\n",
             "FOR i=1 TO 10 : PRINT \"for\"; printer, LEFT$(a$,1) ' next\nNEXT\n", 5);
    capitals("rem for you\ndata for,next:goto weiter\nweiter: END",
             "REM for you\nDATA for,next:GOTO weiter\nweiter: END", 3);
    capitals("struct x", "struct x", 0);
    capitals("", "", 0);
    dialect = MB5_ACE;
    capitals("{ if then\n else } print p->size : /* for\n next */ next\nstruct x",
             "{ if then\n else } PRINT p->size : /* for\n next */ NEXT\nSTRUCT x", 3);
    dialect = MB5_QBASIC;
    capitals("do : handle = 1 : loop until x\nselect case y", 
             "DO : handle = 1 : LOOP UNTIL x\nSELECT CASE y", 5);
    printf("lexer: %d passed, %d failed\n", passed, failed);
    return failed ? 20 : 0;
}
