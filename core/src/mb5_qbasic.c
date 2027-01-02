/*
 * MUIBasic5 - programs of QBasic and QuickBASIC for the dialect MB5.
 *
 * The dialect has most of their language, and its SCREEN with up to four numbers
 * behaves like the screen of a PC. What is left to do:
 *   - SCREEN 0 in front, so that PRINT uses such a screen,
 *   - names that are words of MUIBasic5 but not of QBasic get a digit,
 *   - a SUB behind THEN or ELSE needs CALL, a name there is a label,
 *   - empty loops become pauses. Their speed was that of a PC of 1990, and some
 *     programs measure it and divide by nothing if it takes no time at all,
 *   - what reads or writes the memory and the ports of a PC goes away,
 *   - comments come from code page 437. Texts stay as they are, the screen knows
 *     these characters.
 */
#include <stdlib.h>
#include <string.h>
#include "mb5_437.h"
#include "mb5_lex.h"
#include "mb5_qbasic.h"

struct word {
    struct word *next;
    int          kind;          /* W_ */
    long         length;
    char         s[1];          /* in capitals, without type character */
};
enum { W_NAME, W_SUB, W_NOTED };        /* W_NOTED + enum mb5_note */

struct token {
    enum mb5_class cls;
    const char    *s;
    long           length;
    int            keyword;
};

struct conv {
    struct word  *words;
    struct token *tok;          /* of this line */
    int           tokens, room;
    long          line;
    mb5_q_out     out;
    void         *ctx;
    mb5_q_note    note;
    void         *note_ctx;
    int           failed;
    int           keep;         /* line numbers; 2: SCREEN 0 is written */
};

/* Words of MUIBasic5 that QBasic has, too. */
static const char *const shared[] = {
    "ABS", "ALL", "AND", "APPEND", "AS", "ASC", "ATN", "BASE", "BEEP", "CALL", "CASE", "CDBL",
    "CHAIN", "CHDIR", "CHR$", "CINT", "CIRCLE", "CLEAR", "CLNG", "CLOSE", "CLS", "COLOR",
    "COMMON", "CONST", "COS", "CSNG", "CSRLIN", "CVD", "CVI", "CVL", "CVS", "DATA", "DATE$",
    "DECLARE", "DEF", "DEFDBL", "DEFINT", "DEFLNG", "DEFSNG", "DEFSTR", "DIM", "DO", "DRAW", "ELSE",
    "ELSEIF", "END", "EOF", "EQV", "ERASE", "ERL", "ERR", "ERROR", "EXIT", "EXP", "FIELD",
    "FILES", "FIX", "FN", "FOR", "FRE", "FUNCTION", "GET", "GOSUB", "GOTO", "HEX$", "IF", "IMP",
    "INKEY$", "INPUT", "INPUT$", "INSTR", "INT", "KILL", "LBOUND", "LCASE$", "LEFT$", "LEN",
    "LET", "LINE", "LOC", "LOCATE", "LOF", "LOG", "LOOP", "LPOS", "LPRINT", "LSET", "LTRIM$",
    "MID$", "MKD$", "MKI$", "MKL$", "MKS$", "MOD", "NAME", "NEXT", "NOT", "OCT$", "OFF", "ON",
    "OPEN", "OPTION", "OR", "OUTPUT", "PAINT", "PALETTE", "PEEK", "PLAY", "PMAP", "POINT", "POKE", "POS",
    "PRESET", "PRINT", "PSET", "PUT", "RANDOMIZE", "READ", "REDIM", "REM", "RESTORE", "RESUME",
    "RETURN", "RIGHT$", "RND", "RSET", "RTRIM$", "RUN", "SADD", "SCREEN", "SELECT", "SGN",
    "SHARED", "SIN", "SINGLE", "SLEEP", "SOUND", "SPACE$", "SPC", "SQR", "STATIC", "STEP",
    "STICK", "STOP", "STR$", "STRIG", "STRING", "STRING$", "SUB", "SWAP", "SYSTEM", "TAB",
    "TAN", "THEN", "TIME$", "TIMER", "TO", "TROFF", "TRON", "TYPE", "UBOUND", "UCASE$",
    "UNTIL", "USING", "VAL", "VARPTR", "VIEW", "WAIT", "WEND", "WHILE", "WIDTH", "WINDOW", "WRITE", "XOR"
};

/* Words of QBasic that MUIBasic5 does not have. */
static const char *const missing[] = {
    "ABSOLUTE", "BLOAD", "BSAVE", "COMMAND$", "ENVIRON", "ENVIRON$", "ERDEV", "ERDEV$",
    "FILEATTR", "FREEFILE", "INTERRUPT", "IOCTL", "IOCTL$", "LOCK", "MKDIR", "MKDMBF$",
    "MKSMBF$", "CVDMBF", "CVSMBF", "PEN", "RESET", "RMDIR", "SEEK", "SETMEM",
    "SHELL", "UEVENT", "UNLOCK", "VARPTR$", "VARSEG"
};

/* Statements for the hardware. DEF SEG is found on its own. */
static const char *const hardware[] = {"POKE", "OUT", "PCOPY", "KEY", "WAIT"};

static int upper(int c) { return c >= 'a' && c <= 'z' ? c - 32 : c; }

static int is_suffix(int c)
{
    return c == '$' || c == '%' || c == '&' || c == '!' || c == '#';
}

static int same(const char *s, long length, const char *word)
{
    long i;

    for (i = 0; i < length && word[i] && upper((unsigned char)s[i]) == word[i]; i++)
        ;
    return i == length && !word[i];
}

static int is_one_of(const char *s, long length, const char *const *list, size_t count)
{
    size_t i;

    for (i = 0; i < count && !same(s, length, list[i]); i++)
        ;
    return i < count;
}
#define ONE_OF(s, n, list) is_one_of(s, n, list, sizeof list / sizeof *list)

static long bare(const char *s, long length)
{
    return length > 1 && is_suffix(s[length - 1]) ? length - 1 : length;
}

static struct word *find(const struct conv *c, int kind, const char *s, long length)
{
    struct word *w;

    for (w = c->words; w; w = w->next)
        if (w->kind == kind && w->length == length && same(s, length, w->s))
            return w;
    return NULL;
}

static void keep(struct conv *c, int kind, const char *s, long length)
{
    struct word *w;
    long i;

    if (find(c, kind, s, length))
        return;
    w = malloc(sizeof *w + (size_t)length);
    if (!w) {
        c->failed = 1;
        return;
    }
    for (i = 0; i < length; i++)
        w->s[i] = (char)upper((unsigned char)s[i]);
    w->s[length] = '\0';
    w->length = length;
    w->kind = kind;
    w->next = c->words;
    c->words = w;
}

static void tell(struct conv *c, enum mb5_note note, const char *s, long length)
{
    if (find(c, W_NOTED + (int)note, s, length))
        return;
    keep(c, W_NOTED + (int)note, s, length);
    if (c->note)
        c->note(c->note_ctx, c->line, note, s, length);
}

static void put(struct conv *c, const char *s, long length)
{
    if (!c->failed && length > 0 && !c->out(c->ctx, s, length))
        c->failed = 1;
}

static void put_text(struct conv *c, const char *s) { put(c, s, (long)strlen(s)); }

/* ------------------------------------------------------------- lines --- */

/* Length of the line at s without its end. */
static long line_length(const char *s, long left)
{
    long n;

    for (n = 0; n < left && s[n] != '\n' && s[n] != '\r' && s[n] != 26; n++)
        ;
    return n;
}

static long behind_line(const char *s, long left, long n)
{
    if (n < left && s[n] == '\r')
        n++;
    if (n < left && s[n] == '\n')
        n++;
    return n;
}

/* _ at the end: the statement goes on in the next line. */
static int goes_on(const char *s, long n)
{
    while (n && (s[n - 1] == ' ' || s[n - 1] == '\t'))
        n--;
    return n > 1 && s[n - 1] == '_' && (s[n - 2] == ' ' || s[n - 2] == '\t' || s[n - 2] == ',' ||
                                        s[n - 2] == '(')
         ? (int)(n - 1) : -1;
}

static void tokens_of(struct conv *c, const char *s, long length)
{
    struct mb5_lexer lx;
    struct mb5_token t;
    struct token *bigger;

    mb5_lex_init(&lx, s, length);
    lx.dialect = MB5_MB5;
    c->tokens = 0;
    do {
        if (c->tokens == c->room) {
            bigger = realloc(c->tok, (size_t)(c->room + 64) * sizeof *c->tok);
            if (!bigger) {
                c->failed = 1;
                return;
            }
            c->tok = bigger;
            c->room += 64;
        }
        mb5_lex_next(&lx, &t);
        if (t.cls == MB5_T_COMMENT && s[t.start] != '\'' && upper(s[t.start]) != 'R') {
            lx.pos = t.start + 1;                /* { has no meaning in QBasic */
            lx.in_comment = 0;
            t.cls = MB5_T_OTHER;
            t.length = 1;
        }
        c->tok[c->tokens].cls = t.cls;
        c->tok[c->tokens].s = s + t.start;
        c->tok[c->tokens].length = t.length;
        c->tok[c->tokens].keyword = t.keyword;
        c->tokens++;
    } while (t.cls != MB5_T_END);
}

/* ------------------------------------------------------------- names --- */

static int is_word(const struct conv *c, int i, const char *word)
{
    return i < c->tokens &&
           (c->tok[i].cls == MB5_T_KEYWORD || c->tok[i].cls == MB5_T_NAME) &&
           same(c->tok[i].s, c->tok[i].length, word);
}

static int is_sign(const struct conv *c, int i, char sign)
{
    return i >= 0 && i < c->tokens && c->tok[i].cls == MB5_T_OPERATOR &&
           c->tok[i].length == 1 && c->tok[i].s[0] == sign;
}

static int is_reserved(const char *s, long length)
{
    struct mb5_lexer lx;
    struct mb5_token t;

    mb5_lex_init(&lx, s, length);
    lx.dialect = MB5_MB5;
    mb5_lex_next(&lx, &t);
    return (t.cls == MB5_T_KEYWORD || t.cls == MB5_T_COMMENT) && !ONE_OF(s, length, shared);
}

/* One part of a name between periods. */
static void put_part(struct conv *c, const char *s, long length)
{
    long n = bare(s, length);
    char digit[2] = "1", *name;

    put(c, s, n);
    if (is_reserved(s, length) && (name = malloc((size_t)n + 1)) != NULL) {
        memcpy(name, s, (size_t)n);
        for (; digit[0] < '9'; digit[0]++) {
            name[n] = digit[0];
            if (!find(c, W_NAME, name, n + 1))
                break;
        }
        free(name);
        put_text(c, digit);
        tell(c, MB5_Q_RENAMED, s, length);
    }
    put(c, s + n, length - n);
}

static void put_name(struct conv *c, const struct token *t)
{
    long from = 0, to;

    if (ONE_OF(t->s, t->length, missing))
        tell(c, MB5_Q_MISSING, t->s, t->length);
    while (from < t->length) {
        for (to = from; to < t->length && t->s[to] != '.'; to++)
            ;
        put_part(c, t->s + from, to - from);
        if (to < t->length)
            put(c, ".", 1);
        from = to + 1;
    }
}

/* All names, and which of them are SUBs. */
static void collect(struct conv *c, const char *s, long length)
{
    const struct token *t;
    int i;

    tokens_of(c, s, length);
    for (i = 0; !c->failed && i < c->tokens; i++) {
        t = &c->tok[i];
        if (t->cls != MB5_T_NAME && t->cls != MB5_T_KEYWORD)
            continue;
        keep(c, W_NAME, t->s, bare(t->s, t->length));
        if (i && is_word(c, i - 1, "SUB") && !is_word(c, i - 2 < 0 ? 0 : i - 2, "EXIT"))
            keep(c, W_SUB, t->s, t->length);
    }
}

/* --------------------------------------------------------- statements --- */

static void put_comment(struct conv *c, const char *s, long length)
{
    char one;
    long i;
    unsigned char k;

    for (i = 0; i < length; i++) {
        k = (unsigned char)s[i];
        one = (char)k;
        if (k > 127)
            one = (char)(mb5_437[k - 128] ? mb5_437[k - 128]
                         : k == 196 || k == 205 ? '-' : k == 179 || k == 186 ? '|'
                         : k > 179 && k < 219 ? '+' : k >= 176 && k < 224 ? '#' : '?');
        else if (k < 32 && k != '\t')
            one = ' ';
        put(c, &one, 1);
    }
}

/* Blanks between token i - 1 and token i. */
static void put_gap(struct conv *c, int i, const char *line)
{
    const char *from = i ? c->tok[i - 1].s + c->tok[i - 1].length : line;

    put(c, from, (long)(c->tok[i].s - from));
}

/* Behind the statement at i. */
static int statement_end(const struct conv *c, int i)
{
    int depth = 0;

    for (; c->tok[i].cls != MB5_T_END && c->tok[i].cls != MB5_T_COMMENT; i++) {
        depth += is_sign(c, i, '(') - is_sign(c, i, ')');
        if (!depth && (is_sign(c, i, ':') || is_word(c, i, "ELSE")))
            break;
    }
    return i;
}

static int behind_bracket(const struct conv *c, int i)
{
    int depth = 0;

    do {
        depth += is_sign(c, i, '(') - is_sign(c, i, ')');
        i++;
    } while (depth > 0 && c->tok[i].cls != MB5_T_END);
    return i;
}

static int is_hardware(const struct conv *c, int i)
{
    const struct token *t = &c->tok[i];

    if (is_word(c, i, "DEF"))
        return is_word(c, i + 1, "SEG");
    if (t->cls != MB5_T_NAME && t->cls != MB5_T_KEYWORD)
        return 0;
    return !is_sign(c, i + 1, '=') && ONE_OF(t->s, t->length, hardware);
}

static void put_tokens(struct conv *c, int i, int end, const char *line);

/* FOR i = a TO b: NEXT i */
static int is_delay(const struct conv *c, int i, int *to, int *end)
{
    int k;

    if (!is_word(c, i, "FOR") || !is_sign(c, i + 2, '='))
        return 0;
    for (*to = 0, k = i + 3; c->tok[k].cls != MB5_T_END && !is_sign(c, k, ':'); k++)
        if (is_word(c, k, "TO"))
            *to = k;
        else if (is_word(c, k, "STEP"))
            return 0;
    *end = k;
    if (!*to || !is_sign(c, k, ':') || !is_word(c, k + 1, "NEXT"))
        return 0;
    k += 2;
    if (c->tok[k].cls == MB5_T_NAME)
        k++;
    return c->tok[k].cls == MB5_T_END || c->tok[k].cls == MB5_T_COMMENT ||
           is_sign(c, k, ':') || is_word(c, k, "ELSE") ? k : 0;
}

/* Returns the token behind what it has written. after: behind THEN or ELSE. */
static int statement(struct conv *c, int i, int after, const char *line)
{
    const struct token *t = &c->tok[i];
    int end, to, behind;

    if ((behind = is_delay(c, i, &to, &end)) != 0) {
        tell(c, MB5_Q_DELAY, t->s, t->length);
        put_text(c, "SLEEP FOR ((");
        put_tokens(c, to + 1, end, line);
        put_text(c, ") - (");
        put_tokens(c, i + 3, to, line);
        put_text(c, ")) / 10000");
        return behind;
    }
    if (is_hardware(c, i)) {
        end = statement_end(c, i);
        if (is_word(c, i, "DEF"))
            tell(c, MB5_Q_LEFT_OUT, "DEF SEG", 7);
        else
            tell(c, MB5_Q_LEFT_OUT, t->s, t->length);
        /* alone in its line it stays as a comment */
        if (!i && c->tok[end].cls == MB5_T_END) {
            put_text(c, "' ");
            put_comment(c, t->s, (long)(c->tok[end - 1].s + c->tok[end - 1].length - t->s));
        } else {
            put_text(c, "unused% = 0");
        }
        return end;
    }
    if (is_word(c, i, "SLEEP") && (c->tok[i + 1].cls == MB5_T_NUMBER ||
                                   c->tok[i + 1].cls == MB5_T_NAME)) {
        put(c, t->s, t->length);
        put_text(c, " FOR");
        return i + 1;
    }
    if (after && t->cls == MB5_T_NAME && find(c, W_SUB, t->s, t->length) &&
        !is_sign(c, i + 1, '=')) {
        end = statement_end(c, i);
        put_text(c, "CALL ");
        put_name(c, t);
        if (end > i + 1) {
            put_text(c, "(");
            put_tokens(c, i + 1, end, line);
            put_text(c, ")");
        }
        return end;
    }
    return i;
}

/* Writes the tokens from i to end - 1; the first one without the blanks before. */
static void put_tokens(struct conv *c, int i, int end, const char *line)
{
    const struct token *t;
    int first = i;

    while (i < end) {
        t = &c->tok[i];
        if (i > first)
            put_gap(c, i, line);
        if (t->cls == MB5_T_COMMENT) {
            put_comment(c, t->s, t->length);
        } else if ((is_word(c, i, "PEEK") || is_word(c, i, "INP")) && is_sign(c, i + 1, '(')) {
            tell(c, MB5_Q_ZERO, t->s, t->length);
            put_text(c, "0");
            i = behind_bracket(c, i + 1);
            continue;
        } else if (t->cls == MB5_T_NAME || t->cls == MB5_T_KEYWORD) {
            put_name(c, t);
        } else {
            put(c, t->s, t->length);
        }
        i++;
    }
}

static void convert(struct conv *c, const char *s, long length)
{
    int i = 0, next, start = 1, after = 0, k;
    long n;

    if (c->keep == 1 && mb5_dialect_of(s, length) == MB5_QBASIC) {
        c->keep = 2;
        put_text(c, "SCREEN 0 ' $DIALECT MB5\n");
        return;
    }
    tokens_of(c, s, length);
    for (n = 0; c->tokens && c->tok[0].cls == MB5_T_COMMENT && n + 8 <= c->tok[0].length; n++)
        if (same(c->tok[0].s + n, 8, "$INCLUDE"))
            tell(c, MB5_Q_INCLUDE, c->tok[0].s + n, c->tok[0].length - n);
    while (!c->failed && c->tok[i].cls != MB5_T_END) {
        if (c->tok[i].cls == MB5_T_KEYWORD && same(c->tok[i].s, c->tok[i].length, "DATA")) {
            k = i;                               /* texts for the program */
            for (next = i; c->tok[next].cls != MB5_T_END && c->tok[next].cls != MB5_T_COMMENT &&
                           !is_sign(c, next, ':'); next++)
                ;
            put_gap(c, i, s);
            put(c, c->tok[k].s, (long)(c->tok[next - 1].s + c->tok[next - 1].length -
                                       c->tok[k].s));
            i = next;
            start = 0;
            continue;
        }
        put_gap(c, i, s);
        if (start && (next = statement(c, i, after, s)) != i) {
            i = next;
            start = 0;
            continue;
        }
        after = is_word(c, i, "THEN") || is_word(c, i, "ELSE");
        start = after || is_sign(c, i, ':') || (!i && c->tok[i].cls == MB5_T_NUMBER);
        next = i + 1;
        if (is_word(c, i, "PEEK") || is_word(c, i, "INP"))
            next = is_sign(c, i + 1, '(') ? behind_bracket(c, i + 1) : next;
        put_tokens(c, i, next, s);
        i = next;
    }
    put_text(c, "\n");
}

/* All lines with what(). */
static void all_lines(struct conv *c, const char *text, long length,
                      void (*what)(struct conv *, const char *, long))
{
    long at = 0, n, used = 0, room = 0, on, start;
    char *line = NULL, *bigger;

    for (c->line = 1; at < length && text[at] != 26 && !c->failed; c->line++) {
        start = c->line;
        for (used = 0;;) {
            n = line_length(text + at, length - at);
            if (used + n + 1 > room) {
                room = used + n + 256;
                bigger = realloc(line, (size_t)room);
                if (!bigger) {
                    c->failed = 1;
                    break;
                }
                line = bigger;
            }
            memcpy(line + used, text + at, (size_t)n);
            used += n;
            at += behind_line(text + at, length - at, n);
            on = goes_on(line, used);
            if (on < 0 || at >= length)
                break;
            used = on;
            c->line++;
        }
        n = c->line;
        c->line = start;
        if (!c->failed)
            what(c, line, used);
        for (; c->keep && what == convert && start < n; start++)
            put_text(c, "\n");                   /* for the lines that end with _ */
        c->line = n;
    }
    free(line);
}

static int whole(const char *text, long length, int keep, mb5_q_out out, void *ctx,
                 mb5_q_note note, void *note_ctx)
{
    struct conv c;
    struct word *w;

    memset(&c, 0, sizeof c);
    c.out = out;
    c.ctx = ctx;
    c.note = note;
    c.note_ctx = note_ctx;
    c.keep = keep;
    all_lines(&c, text, length, collect);
    if (!keep)
        put_text(&c, "REM $DIALECT MB5\n"
                     "SCREEN 0                     ' the screen of a PC\n");
    all_lines(&c, text, length, convert);
    while (c.words) {
        w = c.words;
        c.words = w->next;
        free(w);
    }
    free(c.tok);
    return !c.failed;
}

int mb5_qbasic(const char *text, long length, mb5_q_out out, void *ctx,
               mb5_q_note note, void *note_ctx)
{
    return whole(text, length, 0, out, ctx, note, note_ctx);
}

int mb5_qbasic_lines(const char *text, long length, mb5_q_out out, void *ctx,
                     mb5_q_note note, void *note_ctx)
{
    return whole(text, length, 1, out, ctx, note, note_ctx);
}

int mb5_q_is_text(const char *data, long length)
{
    long i;

    if (length && (unsigned char)data[0] >= 0xFC)
        return 0;
    for (i = 0; i < length && data[i] != 26; i++)
        if (!data[i])
            return 0;
    return 1;
}

const char *mb5_q_text(enum mb5_note note)
{
    static const char *const text[] = {
        "%s is a word of MUIBasic5, the name has got a digit",
        "%s is for the hardware of a PC and was left out",
        "%s reads the hardware of a PC and is always 0 now",
        "%s is not there in MUIBasic5 yet",
        "%s ... NEXT without anything inside is a pause now, 10000 rounds last one second",
        "%s: convert this file, too, and insert it by hand"
    };

    return text[note];
}

int mb5_dialect_of(const char *text, long length)
{
    static const struct { const char *name; int dialect; } names[] = {
        {"AMIGABASIC", MB5_AMIGABASIC}, {"ACE", MB5_ACE}, {"MB5", MB5_MB5},
        {"QBASIC", MB5_QBASIC}
    };
    long at, n, i, k;
    int line;
    unsigned d;

    for (at = 0, line = 0; at < length && line < 10; line++) {
        n = line_length(text + at, length - at);
        for (i = at; i < at + n && (text[i] == ' ' || text[i] == '\t'); i++)
            ;
        if (at + n - i > 10 && same(text + i, 9, "SCREEN 0 "))
            i += 9;                              /* from mb5_qbasic_lines() */
        if (at + n - i > 15 && same(text + i, 14, "OPTION DIALECT")) {
            for (i += 14; i < at + n && text[i] == ' '; i++)
                ;
            for (k = i; k < at + n && ((text[k] | 32) >= 'a' ? (text[k] | 32) <= 'z'
                                       : text[k] >= '0' && text[k] <= '9'); k++)
                ;
            for (d = 0; d < 3; d++)              /* BASIC has no word for the last one */
                if (same(text + i, k - i, names[d].name))
                    return names[d].dialect;
        }
        if (i < at + n && (text[i] == '\'' || (at + n - i > 4 && same(text + i, 3, "REM")))) {
            i += text[i] == '\'' ? 1 : 3;
            while (i < at + n && text[i] == ' ')
                i++;
            if (at + n - i > 9 && same(text + i, 8, "$DIALECT")) {
                for (i += 8; i < at + n && (text[i] == ' ' || text[i] == ':'); i++)
                    ;
                for (k = i; k < at + n && text[k] != ' '; k++)
                    ;
                for (d = 0; d < sizeof names / sizeof *names; d++)
                    if (same(text + i, k - i, names[d].name))
                        return names[d].dialect;
            }
        }
        k = behind_line(text + at, length - at, n);
        if (!k)
            break;
        at += k;
    }
    return 0;
}
