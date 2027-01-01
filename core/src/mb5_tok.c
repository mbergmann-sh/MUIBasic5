/*
 * MUIBasic5 - reader for tokenised AmigaBASIC programs. See mb5_tok.h.
 *
 * Format and table come only from comparing files saved by the original both
 * ways, see docs/TOKENFORMAT.md.
 */
#include <stddef.h>
#include <string.h>
#include "mb5_num.h"
#include "mb5_tok.h"

struct entry {
    unsigned short code;
    const char    *name;
};

/* Sorted by code. */
static const struct entry table[] = {
    {0x80, "ABS"}, {0x81, "ASC"}, {0x82, "ATN"}, {0x83, "CALL"},
    {0x84, "CDBL"}, {0x85, "CHR$"}, {0x86, "CINT"}, {0x87, "CLOSE"},
    {0x88, "COMMON"}, {0x89, "COS"}, {0x8A, "CVD"}, {0x8B, "CVI"},
    {0x8C, "CVS"}, {0x8D, "DATA"}, {0x8E, "ELSE"}, {0x8F, "EOF"},
    {0x90, "EXP"}, {0x91, "FIELD"}, {0x92, "FIX"}, {0x93, "FN"},
    {0x94, "FOR"}, {0x95, "GET"}, {0x96, "GOSUB"}, {0x97, "GOTO"},
    {0x98, "IF"}, {0x99, "INKEY$"}, {0x9A, "INPUT"}, {0x9B, "INT"},
    {0x9C, "LEFT$"}, {0x9D, "LEN"}, {0x9E, "LET"}, {0x9F, "LINE"},
    {0xA1, "LOC"}, {0xA2, "LOF"}, {0xA3, "LOG"}, {0xA4, "LSET"},
    {0xA5, "MID$"}, {0xA6, "MKD$"}, {0xA7, "MKI$"}, {0xA8, "MKS$"},
    {0xA9, "NEXT"}, {0xAA, "ON"}, {0xAB, "OPEN"}, {0xAC, "PRINT"},
    {0xAD, "PUT"}, {0xAE, "READ"}, {0xAF, "REM"}, {0xB0, "RETURN"},
    {0xB1, "RIGHT$"}, {0xB2, "RND"}, {0xB3, "RSET"}, {0xB4, "SGN"},
    {0xB5, "SIN"}, {0xB6, "SPACE$"}, {0xB7, "SQR"}, {0xB8, "STR$"},
    {0xB9, "STRING$"}, {0xBA, "TAN"}, {0xBC, "VAL"}, {0xBD, "WEND"},
    {0xBE, "WHILE"}, {0xBF, "WRITE"}, {0xC0, "ELSEIF"}, {0xC1, "CLNG"},
    {0xC2, "CVL"}, {0xC3, "MKL$"}, {0xC4, "AREA"}, {0xE3, "STATIC"},
    {0xE4, "USING"}, {0xE5, "TO"}, {0xE6, "THEN"}, {0xE7, "NOT"}, {0xE8, "'"},
    {0xE9, ">"}, {0xEA, "="}, {0xEB, "<"}, {0xEC, "+"}, {0xED, "-"},
    {0xEE, "*"}, {0xEF, "/"}, {0xF0, "^"}, {0xF1, "AND"}, {0xF2, "OR"},
    {0xF3, "XOR"}, {0xF4, "EQV"}, {0xF5, "IMP"}, {0xF6, "MOD"}, {0xF7, "\\"},
    {0xF881, "CHAIN"}, {0xF882, "CLEAR"}, {0xF883, "CLS"}, {0xF884, "CONT"},
    {0xF885, "CSNG"}, {0xF886, "DATE$"}, {0xF887, "DEFINT"},
    {0xF888, "DEFSNG"}, {0xF889, "DEFDBL"}, {0xF88A, "DEFSTR"},
    {0xF88B, "DEF"}, {0xF88C, "DELETE"}, {0xF88D, "DIM"}, {0xF88F, "END"},
    {0xF890, "ERASE"}, {0xF891, "ERL"}, {0xF892, "ERROR"}, {0xF893, "ERR"},
    {0xF894, "FILES"}, {0xF895, "FRE"}, {0xF896, "HEX$"}, {0xF897, "INSTR"},
    {0xF898, "KILL"}, {0xF899, "LIST"}, {0xF89A, "LLIST"}, {0xF89B, "LOAD"},
    {0xF89C, "LPOS"}, {0xF89D, "LPRINT"}, {0xF89E, "MERGE"}, {0xF89F, "NAME"},
    {0xF8A0, "NEW"}, {0xF8A1, "OCT$"}, {0xF8A2, "OPTION"}, {0xF8A3, "PEEK"},
    {0xF8A4, "POKE"}, {0xF8A5, "POS"}, {0xF8A6, "RANDOMIZE"},
    {0xF8A8, "RESTORE"}, {0xF8A9, "RESUME"}, {0xF8AA, "RUN"},
    {0xF8AB, "SAVE"}, {0xF8AD, "STOP"}, {0xF8AE, "SWAP"}, {0xF8AF, "SYSTEM"},
    {0xF8B0, "TIME"}, {0xF8B1, "TRON"}, {0xF8B2, "TROFF"}, {0xF8B3, "VARPTR"},
    {0xF8B4, "WIDTH"}, {0xF8B5, "BEEP"}, {0xF8B6, "CIRCLE"},
    {0xF8B8, "MOUSE"}, {0xF8B9, "POINT"}, {0xF8BA, "PRESET"},
    {0xF8BB, "PSET"}, {0xF8BC, "RESET"}, {0xF8BD, "TIMER"}, {0xF8BE, "SUB"},
    {0xF8BF, "EXIT"}, {0xF8C0, "SOUND"}, {0xF8C2, "MENU"}, {0xF8C3, "WINDOW"},
    {0xF8C5, "LOCATE"}, {0xF8C6, "CSRLIN"}, {0xF8C7, "LBOUND"},
    {0xF8C8, "UBOUND"}, {0xF8C9, "SHARED"}, {0xF8CA, "UCASE$"},
    {0xF8CB, "SCROLL"}, {0xF8CC, "LIBRARY"}, {0xF8D2, "PAINT"},
    {0xF8D3, "SCREEN"}, {0xF8D4, "DECLARE"}, {0xF8D5, "FUNCTION"},
    {0xF8D6, "DEFLNG"}, {0xF8D7, "SADD"}, {0xF8D8, "AREAFILL"},
    {0xF8D9, "COLOR"}, {0xF8DA, "PATTERN"}, {0xF8DB, "PALETTE"},
    {0xF8DC, "SLEEP"}, {0xF8DD, "CHDIR"}, {0xF8DE, "STRIG"},
    {0xF8DF, "STICK"}, {0xF9F4, "OFF"}, {0xF9F5, "BREAK"}, {0xF9F6, "WAIT"},
    {0xF9F8, "TAB"}, {0xF9F9, "STEP"}, {0xF9FA, "SPC"}, {0xF9FB, "OUTPUT"},
    {0xF9FC, "BASE"}, {0xF9FD, "AS"}, {0xF9FE, "APPEND"}, {0xF9FF, "ALL"},
    {0xFA80, "WAVE"}, {0xFA81, "POKEW"}, {0xFA82, "POKEL"}, {0xFA83, "PEEKW"},
    {0xFA84, "PEEKL"}, {0xFA85, "SAY"}, {0xFA86, "TRANSLATE$"},
    {0xFA87, "OBJECT.SHAPE"}, {0xFA88, "OBJECT.PRIORITY"},
    {0xFA89, "OBJECT.X"}, {0xFA8A, "OBJECT.Y"}, {0xFA8B, "OBJECT.VX"},
    {0xFA8C, "OBJECT.VY"}, {0xFA8D, "OBJECT.AX"}, {0xFA8E, "OBJECT.AY"},
    {0xFA8F, "OBJECT.CLIP"}, {0xFA90, "OBJECT.PLANES"},
    {0xFA91, "OBJECT.HIT"}, {0xFA92, "OBJECT.ON"}, {0xFA93, "OBJECT.OFF"},
    {0xFA94, "OBJECT.START"}, {0xFA95, "OBJECT.STOP"},
    {0xFA96, "OBJECT.CLOSE"}, {0xFA97, "COLLISION"}, {0xFBFF, "PTAB"}
};

enum { T_DATA = 0x8D, T_ELSE = 0x8E, T_REM = 0xAF, T_WHILE = 0xBE,
       T_QUOTE = 0xE8, T_PLUS = 0xEC };

struct reader {
    const unsigned char *data;
    long                 size;
    long                 names;    /* offset of the name table */
    mb5_tok_put          put;
    void                *ctx;
    enum mb5_tok_status  status;
};

static unsigned int get16(const unsigned char *p)
{
    return (unsigned int)p[0] << 8 | p[1];
}

static uint32_t get32(const unsigned char *p)
{
    return (uint32_t)get16(p) << 16 | get16(p + 2);
}

static void put_text(struct reader *r, const char *text, long length)
{
    if (r->status == MB5_TOK_OK && length > 0 && !r->put(r->ctx, text, length))
        r->status = MB5_TOK_STOPPED;
}

static void put_string(struct reader *r, const char *text)
{
    put_text(r, text, (long)strlen(text));
}

static void put_whole(struct reader *r, uint32_t v, unsigned int base)
{
    char buf[12];
    int i = (int)sizeof buf;

    do {
        buf[--i] = "0123456789ABCDEF"[v % base];
        v /= base;
    } while (v);
    put_text(r, buf + i, (long)sizeof buf - i);
}

static void put_signed(struct reader *r, int negative, uint32_t v)
{
    if (negative)
        put_text(r, "-", 1);
    put_whole(r, negative ? 0 - v : v, 10);
}

static void put_name(struct reader *r, unsigned int index)
{
    long p = r->names;

    for (; p < r->size; p += 1 + r->data[p]) {
        if (index-- == 0) {
            if (p + 1 + r->data[p] > r->size)
                break;
            put_text(r, (const char *)r->data + p + 1, r->data[p]);
            return;
        }
    }
    r->status = MB5_TOK_DAMAGED;
}

static const char *find(unsigned int code)
{
    int lo = 0, hi = (int)(sizeof table / sizeof table[0]) - 1;

    while (lo <= hi) {
        int mid = (lo + hi) / 2;
        if (table[mid].code == code)
            return table[mid].name;
        if (table[mid].code < code)
            lo = mid + 1;
        else
            hi = mid - 1;
    }
    return NULL;
}

/* Bytes behind the code; -1 for a code nobody has seen. */
static int operands(int c)
{
    switch (c) {
    case 0x01: case 0x02: case 0x0B: case 0x0C: case 0x1C: return 2;
    case 0x03: case 0x08: case 0x0E: return 3;
    case 0x0F: return 1;
    case 0x1D: case 0x1E: return 4;
    case 0x1F: return 8;
    }
    if (c >= 0xF8)
        return 1;
    return (c >= 0x11 && c <= 0x1A) || (c >= 0x20 && c != 0x7F) ? 0 : -1;
}

static void put_real(struct reader *r, const unsigned char *p, int is_double)
{
    char buf[MB5_NUM_MAX];
    enum mb5_num_form form;

    if (is_double)
        form = mb5_num_double((uint64_t)get32(p) << 32 | get32(p + 4), buf);
    else
        form = mb5_num_single(get32(p), buf);
    put_string(r, buf);
    if (is_double && form != MB5_NUM_EXPONENT)
        put_text(r, "#", 1);
    else if (!is_double && form == MB5_NUM_WHOLE)
        put_text(r, "!", 1);
}

/* The tokens of one line, without the closing 0. */
static void list_tokens(struct reader *r, const unsigned char *p,
                        const unsigned char *end)
{
    enum { OTHER, NUMBER, WORD } kind, last = OTHER;
    const unsigned char *q;

    while (p < end && r->status == MB5_TOK_OK) {
        int c = *p, n = operands(c);
        const char *name = NULL;

        if (n < 0) {
            r->status = MB5_TOK_UNKNOWN;
            return;
        }
        if (end - p - 1 < n) {
            r->status = MB5_TOK_DAMAGED;
            return;
        }
        if (c >= 0x80) {
            name = find(n ? get16(p) : (unsigned int)c);
            if (!name) {
                r->status = MB5_TOK_UNKNOWN;
                return;
            }
        }
        /* a number and a word are kept apart even if the file has no blank */
        kind = c >= 0x0B && c <= 0x1F ? NUMBER
             : name && *name >= 'A' && *name <= 'Z' ? WORD : OTHER;
        if (kind + last == NUMBER + WORD && kind != last && kind && last)
            put_text(r, " ", 1);
        last = kind;

        q = p++;
        p += n;
        if (name) {
            if (c == T_QUOTE) {
                r->status = MB5_TOK_UNKNOWN;   /* only known behind :REM */
                return;
            }
            put_string(r, name);
            if (c == T_REM) {
                put_text(r, (const char *)p, (long)(end - p));
                return;
            }
            if (c == T_DATA) {                 /* text up to the colon */
                int quoted = 0;
                for (q = p; p < end && (quoted || *p != ':'); p++)
                    quoted ^= *p == '"';
                put_text(r, (const char *)q, (long)(p - q));
            }
            if (c == T_WHILE && p < end && *p == T_PLUS)
                p++;
            continue;
        }
        switch (c) {
        case 0x01: case 0x02: put_name(r, get16(q + 1)); break;
        case 0x03: put_name(r, get16(q + 2)); break;
        case 0x08: break;
        case 0x0B: put_string(r, "&O"); put_whole(r, get16(q + 1), 8); break;
        case 0x0C: put_string(r, "&H"); put_whole(r, get16(q + 1), 16); break;
        case 0x0E: put_whole(r, (uint32_t)q[1] << 16 | get16(q + 2), 10); break;
        case 0x0F: put_whole(r, q[1], 10); break;
        case 0x1C:
            put_signed(r, q[1] >> 7, q[1] & 0x80 ? 0xFFFF0000UL | get16(q + 1)
                                                 : get16(q + 1));
            break;
        case 0x1D: put_real(r, q + 1, 0); break;
        case 0x1E:
            put_signed(r, q[1] >> 7, get32(q + 1));
            put_text(r, "&", 1);
            break;
        case 0x1F: put_real(r, q + 1, 1); break;
        case '"':
            while (p < end && *p != '"')
                p++;
            if (p < end)
                p++;
            put_text(r, (const char *)q, (long)(p - q));
            break;
        case ':':
            if (end - p >= 2 && p[0] == T_REM && p[1] == T_QUOTE) {
                put_text(r, "'", 1);
                put_text(r, (const char *)p + 2, (long)(end - p - 2));
                return;
            }
            if (p < end && *p == T_ELSE)
                break;                         /* :ELSE is shown as ELSE */
            put_text(r, ":", 1);
            break;
        default:
            if (c <= 0x1A)
                put_whole(r, (uint32_t)(c - 0x11), 10);
            else
                put_text(r, (const char *)q, 1);
        }
    }
}

int mb5_tok_is(const unsigned char *data, long size)
{
    return size > 0 && data[0] == 0xF5;
}

enum mb5_tok_status mb5_tok_list(const unsigned char *data, long size,
                                 mb5_tok_put put, void *ctx, long *line)
{
    struct reader r;
    long p, n, number = 0;
    int i, head;

    if (line)
        *line = 0;
    if (!mb5_tok_is(data, size))
        return MB5_TOK_NOT_TOKENISED;
    r.data = data;
    r.size = size;
    r.put = put;
    r.ctx = ctx;
    r.status = MB5_TOK_OK;

    /* the names stand behind the program */
    for (p = 1; ; p += n) {
        if (line)
            *line = ++number;
        if (size - p < 2)
            return MB5_TOK_DAMAGED;
        n = (long)(get16(data + p) & 0x7FFF);
        if (!n)
            break;
        head = data[p] & 0x80 ? 5 : 3;
        if (n < head + 1 || n > size - p || data[p + n - 1])
            return MB5_TOK_DAMAGED;
    }
    p += 3;
    r.names = p % 2 ? p : p + 1;         /* always at an odd offset */

    number = 0;
    for (p = 1; (n = (long)(get16(data + p) & 0x7FFF)) != 0; p += n) {
        if (line)
            *line = ++number;
        head = 3;
        if (data[p] & 0x80) {
            head = 5;
            put_whole(&r, get16(data + p + 3), 10);
            put_text(&r, " ", 1);
        }
        for (i = data[p + 2]; i > 0; i--)
            put_text(&r, " ", 1);
        list_tokens(&r, data + p + head, data + p + n - 1);
        put_text(&r, "\n", 1);
        if (r.status != MB5_TOK_OK)
            return r.status;
    }
    return MB5_TOK_OK;
}
