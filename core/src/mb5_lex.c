/*
 * MUIBasic5 - lexer for one source line. See mb5_lex.h.
 *
 * The keyword list is the part "AmigaBASIC reserved words" of ACE 3.0.1
 * (src/ace/c/lexvar.c, Copyright (C) 1998 David Benn, GPL v2 or later), taken
 * over on 2027-01-01. It has not been compared with the original yet; that is
 * part of M2 (compat/matrix.csv).
 */
#include <stddef.h>
#include "mb5_lex.h"

/* Sorted by character code. */
static const char *const keywords[] = {
    "ABS", "ALL", "AND", "APPEND", "AREA", "AREAFILL", "AS", "ASC", "ATN",
    "BASE", "BEEP", "BREAK", "CALL", "CDBL", "CHAIN", "CHDIR", "CHR$", "CINT",
    "CIRCLE", "CLEAR", "CLNG", "CLOSE", "CLS", "COLLISION", "COLOR", "COMMON",
    "CONT", "COS", "CSNG", "CSRLIN", "CVD", "CVI", "CVL", "CVS", "DATA",
    "DATE$", "DECLARE", "DEF", "DEFDBL", "DEFINT", "DEFLNG", "DEFSNG",
    "DEFSTR", "DELETE", "DIM", "ELSE", "ELSEIF", "END", "EOF", "EQV", "ERASE",
    "ERL", "ERR", "ERROR", "EXIT", "EXP", "FIELD", "FILES", "FIX", "FN", "FOR",
    "FRE", "FREE", "FUNCTION", "GET", "GOSUB", "GOTO", "HEX$", "IF", "IMP",
    "INKEY$", "INPUT", "INPUT$", "INSTR", "INT", "KILL", "LBOUND", "LCASE$",
    "LEFT$", "LEN", "LET", "LIBRARY", "LINE", "LIST", "LLIST", "LOAD", "LOC",
    "LOCATE", "LOF", "LOG", "LPOS", "LPRINT", "LSET", "MENU", "MERGE", "MID$",
    "MKD$", "MKI$", "MKL$", "MKS$", "MOD", "MOUSE", "NAME", "NEW", "NEXT",
    "NOT", "OBJECT.AX", "OBJECT.AY", "OBJECT.CLIP", "OBJECT.CLOSE",
    "OBJECT.HIT", "OBJECT.OFF", "OBJECT.ON", "OBJECT.PLANES",
    "OBJECT.PRIORITY", "OBJECT.SHAPE", "OBJECT.START", "OBJECT.STOP",
    "OBJECT.VX", "OBJECT.VY", "OBJECT.X", "OBJECT.Y", "OCT$", "OFF", "ON",
    "OPEN", "OPTION", "OR", "OUTPUT", "PAINT", "PALETTE", "PATTERN", "PEEK",
    "PEEKL", "PEEKW", "POINT", "POKE", "POKEL", "POKEW", "POS", "PRESET",
    "PRINT", "PSET", "PTAB", "PUT", "RANDOMIZE", "READ", "REM", "RESTORE",
    "RESUME", "RETURN", "RIGHT$", "RND", "RSET", "RUN", "SADD", "SAVE", "SAY",
    "SCREEN", "SCROLL", "SGN", "SHARED", "SIN", "SLEEP", "SOUND", "SPACE$",
    "SPC", "SQR", "STATIC", "STEP", "STICK", "STOP", "STR$", "STRIG",
    "STRING$", "SUB", "SWAP", "SYSTEM", "TAB", "TAN", "THEN", "TIME$", "TIMER",
    "TO", "TRANSLATE$", "TROFF", "TRON", "UBOUND", "UCASE$", "USING", "VAL",
    "VARPTR", "WAIT", "WAVE", "WEND", "WHILE", "WIDTH", "WINDOW", "WRITE",
    "XOR"
};

#define KEYWORDS    ((int)(sizeof keywords / sizeof keywords[0]))
#define MAX_KEYWORD 15   /* OBJECT.PRIORITY */

/* Not <ctype.h>: the result must not depend on the locale. */
static int is_digit(int c) { return c >= '0' && c <= '9'; }
static int upper(int c)    { return c >= 'a' && c <= 'z' ? c - 32 : c; }
static int is_alpha(int c) { c = upper(c); return c >= 'A' && c <= 'Z'; }
static int is_blank(int c)
{
    return c == ' ' || c == '\t' || c == '\n' || c == '\r';
}

const char *mb5_keyword(int index)
{
    return index >= 0 && index < KEYWORDS ? keywords[index] : NULL;
}

static int find_keyword(const char *word, long length)
{
    char buf[MAX_KEYWORD + 1];
    int lo = 0, hi = KEYWORDS - 1;
    long i;

    if (length > MAX_KEYWORD)
        return -1;
    for (i = 0; i < length; i++)
        buf[i] = (char)upper((unsigned char)word[i]);
    buf[length] = '\0';

    while (lo <= hi) {
        int mid = (lo + hi) / 2;
        const char *a = buf, *b = keywords[mid];
        while (*a && *a == *b)
            a++, b++;
        if (*a == *b)
            return mid;
        if (*a < *b)
            hi = mid - 1;
        else
            lo = mid + 1;
    }
    return -1;
}

void mb5_lex_init(struct mb5_lexer *lx, const char *text, long length)
{
    lx->text = text;
    lx->length = length;
    lx->pos = 0;
    lx->in_data = 0;
}

/* Character at pos, 0 behind the end. */
static int at(const struct mb5_lexer *lx, long pos)
{
    return pos < lx->length ? (unsigned char)lx->text[pos] : 0;
}

static long scan_number(const struct mb5_lexer *lx, long p)
{
    int c, e;

    if (at(lx, p) == '&') {
        c = upper(at(lx, ++p));
        if (c == 'H') {
            do {
                c = upper(at(lx, ++p));
            } while (is_digit(c) || (c >= 'A' && c <= 'F'));
        } else {
            if (c == 'O')
                p++;
            while (at(lx, p) >= '0' && at(lx, p) <= '7')
                p++;
        }
    } else {
        while (is_digit(at(lx, p)))
            p++;
        if (at(lx, p) == '.')
            do p++; while (is_digit(at(lx, p)));
        c = upper(at(lx, p));
        if (c == 'E' || c == 'D') {
            e = at(lx, p + 1);
            if (is_digit(e) ||
                ((e == '+' || e == '-') && is_digit(at(lx, p + 2)))) {
                p += 2;
                while (is_digit(at(lx, p)))
                    p++;
            }
        }
    }
    c = at(lx, p);
    if (c == '%' || c == '!' || c == '#' ||
        (c == '&' && !is_digit(at(lx, p + 1)) && !is_alpha(at(lx, p + 1))))
        p++;
    return p;
}

enum mb5_class mb5_lex_next(struct mb5_lexer *lx, struct mb5_token *tok)
{
    long p = lx->pos, end;
    int c, d;

    while (p < lx->length && is_blank(at(lx, p)))
        p++;
    tok->start = p;
    tok->keyword = -1;
    end = lx->length;
    while (end > p && is_blank(at(lx, end - 1)))
        end--;

    c = at(lx, p);
    d = at(lx, p + 1);
    if (p >= end) {
        tok->cls = MB5_T_END;
    } else if (c == '\'') {
        tok->cls = MB5_T_COMMENT;
        p = end;
    } else if (c == '"') {
        tok->cls = MB5_T_STRING;
        do p++; while (p < end && at(lx, p) != '"');
        if (p < end)
            p++;
    } else if (is_alpha(c)) {
        tok->cls = MB5_T_NAME;
        do {
            c = at(lx, ++p);
        } while (is_alpha(c) || is_digit(c) || c == '.');
        if (c == '$' || c == '%' || c == '&' || c == '!' || c == '#')
            p++;
        if (!lx->in_data) {
            tok->keyword = find_keyword(lx->text + tok->start, p - tok->start);
            if (tok->keyword >= 0) {
                const char *k = keywords[tok->keyword];
                tok->cls = MB5_T_KEYWORD;
                if (k[0] == 'R' && k[1] == 'E' && k[2] == 'M' && !k[3]) {
                    tok->cls = MB5_T_COMMENT;
                    p = end;
                } else if (k[0] == 'D' && k[1] == 'A' && k[2] == 'T' &&
                           k[3] == 'A') {
                    lx->in_data = 1;
                }
            }
        }
    } else if (is_digit(c) || (c == '.' && is_digit(d)) ||
               (c == '&' && (upper(d) == 'H' || upper(d) == 'O' ||
                             (d >= '0' && d <= '7')))) {
        tok->cls = MB5_T_NUMBER;
        p = scan_number(lx, p);
    } else {
        const char *o = "+-*/\\^()=<>,;:?#@.";
        while (*o && *o != c)
            o++;
        tok->cls = *o ? MB5_T_OPERATOR : MB5_T_OTHER;
        if (c == ':')
            lx->in_data = 0;
        p++;
    }
    tok->length = p - tok->start;
    lx->pos = p;
    return tok->cls;
}
