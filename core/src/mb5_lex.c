/*
 * MUIBasic5 - lexer for one source line. See mb5_lex.h.
 */
#include <stddef.h>
#include "mb5_lex.h"

#define WORD(id, text, dialects) text,
static const char *const keywords[] = {
#include "mb5_words.def"
};
#undef WORD

#define WORD(id, text, dialects) dialects,
static const unsigned char in_dialect[] = {
#include "mb5_words.def"
};
#undef WORD

#define KEYWORDS    ((int)(sizeof keywords / sizeof keywords[0]))
#define MAX_KEYWORD 15   /* OBJECT.PRIORITY, the longest */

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
    lx->in_comment = 0;
    lx->dialect = MB5_AMIGABASIC;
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
            if (lx->dialect == MB5_MB5 && c == '&')
                p++;                             /* QBasic: a LONG */
        } else {
            if (c == 'O')
                p++;
            while (at(lx, p) >= '0' && at(lx, p) <= '7')
                p++;
        }
    } else {
        int point = 0;
        for (;;) {
            e = p;
            /* AmigaBASIC reads "1 2" as 12 and takes "1.5 2" */
            while (lx->dialect == MB5_AMIGABASIC && is_blank(at(lx, e)))
                e++;
            if (at(lx, e) == '.' && !point)
                point = 1;
            else if (!is_digit(at(lx, e)))
                break;
            p = e + 1;
        }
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
    int c, d, ace = lx->dialect != MB5_AMIGABASIC;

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
    } else if (ace && lx->in_comment == 2) {
        tok->cls = MB5_T_COMMENT;
    c_comment:
        while (p < end && !(at(lx, p) == '*' && at(lx, p + 1) == '/'))
            p++;
        lx->in_comment = p < end ? 0 : 2;
        if (p < end)
            p += 2;
    } else if (ace && (c == '{' || lx->in_comment)) {
        tok->cls = MB5_T_COMMENT;            /* {...}, also over several lines */
        while (p < end && at(lx, p) != '}')
            p++;
        lx->in_comment = p >= end;
        if (p < end)
            p++;
    } else if (ace && c == '/' && d == '*') {
        tok->cls = MB5_T_COMMENT;            /* the same for the preprocessor */
        p += 2;
        goto c_comment;
    } else if (c == '\'' && (ace || !lx->in_data)) {
        tok->cls = MB5_T_COMMENT;
        p = end;
    } else if (c == '"') {
        tok->cls = MB5_T_STRING;
        do p++; while (p < end && at(lx, p) != '"');
        if (p < end)
            p++;
    } else if (is_alpha(c) || (ace && c == '_')) {
        tok->cls = MB5_T_NAME;
        do {
            c = at(lx, ++p);
        } while (is_alpha(c) || is_digit(c) || c == '.' || (ace && c == '_'));
        if (c == '$' || c == '%' || c == '&' || c == '!' || c == '#')
            p++;
        if (!lx->in_data) {
            tok->keyword = find_keyword(lx->text + tok->start, p - tok->start);
            if (tok->keyword < 0 && !ace && p - tok->start > 1) {
                /* for AmigaBASIC a keyword ends in front of the type
                 * character (Open& is OPEN and &), and FNa is FN a */
                long n = p - tok->start;
                int k = -1;
                if (c == '$' || c == '%' || c == '&' || c == '!' || c == '#')
                    k = find_keyword(lx->text + tok->start, --n);
                if (k >= 0 && !(in_dialect[k] & MB5_AMIGABASIC))
                    k = -1;
                if (k < 0 && n > 2 && upper(at(lx, tok->start)) == 'F' &&
                    upper(at(lx, tok->start + 1)) == 'N') {
                    k = MB5_K_FN;
                    n = 2;
                }
                if (k >= 0) {
                    tok->keyword = k;
                    p = tok->start + n;
                }
            }
            if (c == '#' && ace) {           /* PRINT#1 */
                int k = find_keyword(lx->text + tok->start, p - tok->start - 1);
                if (k == MB5_K_PRINT || k == MB5_K_INPUT || k == MB5_K_WRITE ||
                    k == MB5_K_CLOSE || k == MB5_K_GET || k == MB5_K_PUT ||
                    k == MB5_K_FIELD || k == MB5_K_WIDTH || k == MB5_K_AS) {
                    tok->keyword = k;
                    p--;
                }
            }
            if (tok->keyword >= 0 && lx->dialect != MB5_MB5 &&
                !(in_dialect[tok->keyword] & lx->dialect))
                tok->keyword = -1;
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
               (c == '&' && !ace) ||
               (c == '&' && (upper(d) == 'H' || upper(d) == 'O' ||
                             (d >= '0' && d <= '7')))) {
        tok->cls = MB5_T_NUMBER;
        p = scan_number(lx, p);
    } else if (ace && c == '#' && d == ':') {
        tok->cls = MB5_T_ATOM;
        p += 2;
        while (is_alpha(at(lx, p)) || is_digit(at(lx, p)) || at(lx, p) == '_')
            p++;
    } else if (ace && c == '-' && d == '>') {
        tok->cls = MB5_T_OPERATOR;
        p += 2;
    } else {
        const char *o = ace ? "+-*/\\^()=<>,;:?#@.~" : "+-*/\\^()=<>,;:?#@.";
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

/* Is this a word of QBasic, and not only one of ACE? */
static int in_qbasic(int keyword)
{
    return in_dialect[keyword] != MB5_ACE || keyword == MB5_K_CASE ||
           keyword == MB5_K_CONST || keyword == MB5_K_LCASE_S || keyword == MB5_K_LTRIM_S ||
           keyword == MB5_K_RTRIM_S || keyword == MB5_K_SINGLE || keyword == MB5_K_STRING ||
           keyword == MB5_K_UNTIL;
}

long mb5_lex_capitals(char *text, long length, enum mb5_dialect dialect, int *in_comment)
{
    long line = 0, end, i, n, words = 0;
    struct mb5_lexer lx;
    struct mb5_token t;
    int field, changed;

    for (; line < length; line = end) {
        for (end = line; end < length && text[end] != '\n'; end++)
            ;
        end += end < length;
        mb5_lex_init(&lx, text + line, end - line);
        lx.dialect = dialect == MB5_QBASIC ? MB5_MB5 : dialect;
        lx.in_comment = *in_comment;
        field = 0;
        while (mb5_lex_next(&lx, &t) != MB5_T_END) {
            char *word = text + line + t.start;

            if (t.keyword >= 0 && !field &&      /* not p->size */
                (dialect != MB5_QBASIC || in_qbasic(t.keyword))) {
                n = t.cls == MB5_T_COMMENT ? 3 : t.length;       /* REM */
                for (i = changed = 0; i < n; i++)
                    if (word[i] != (char)upper((unsigned char)word[i])) {
                        word[i] = (char)upper((unsigned char)word[i]);
                        changed = 1;
                    }
                words += changed;
            }
            field = t.cls == MB5_T_OPERATOR && t.length == 2;
        }
        *in_comment = lx.in_comment;
    }
    return words;
}
