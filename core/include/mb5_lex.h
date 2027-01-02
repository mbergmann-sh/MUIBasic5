/*
 * MUIBasic5 - lexer for one source line.
 *
 * BASIC has no token that continues on the next line, so a line can always be
 * read on its own. The editor uses the same lexer for its colours.
 *
 * No AmigaOS calls in here; this also builds on the host.
 */
#ifndef MB5_LEX_H
#define MB5_LEX_H

enum mb5_dialect {
    MB5_AMIGABASIC = 1,
    MB5_ACE        = 2,
    MB5_MB5        = 4,    /* both, and our own words */
    MB5_QBASIC     = 8     /* only asked for in a text: mb5_qbasic_lines() makes MB5 of it */
};

/* MB5_K_PRINT and so on; $ is written _S, a period _ */
#define WORD(id, text, dialects) MB5_K_##id,
enum mb5_keyword_index {
#include "mb5_words.def"
    MB5_KEYWORDS
};
#undef WORD

enum mb5_class {
    MB5_T_END,       /* end of the line; the token is empty */
    MB5_T_KEYWORD,
    MB5_T_NAME,      /* variable, label, SUB name, or a word in DATA */
    MB5_T_NUMBER,
    MB5_T_STRING,    /* with its quotes; the closing one may be missing */
    MB5_T_COMMENT,   /* REM or ' up to the end of the line */
    MB5_T_OPERATOR,  /* one character, or -> */
    MB5_T_ATOM,      /* #:name (ACE) */
    MB5_T_OTHER      /* a character BASIC does not know */
};

struct mb5_lexer {
    const char *text;
    long        length;
    long        pos;
    int         in_data;   /* inside a DATA statement: words are no keywords */
    int         in_comment;   /* inside {...} 1, inside C comment 2; goes over
                                 to the next line */
    enum mb5_dialect dialect; /* set after mb5_lex_init() if not AmigaBASIC */
};

struct mb5_token {
    enum mb5_class cls;
    long           start;    /* offset in the line, from 0 */
    long           length;
    int            keyword;  /* index for mb5_keyword(), or -1 */
};

/* length may include a trailing line feed. The text is not copied. */
void mb5_lex_init(struct mb5_lexer *lx, const char *text, long length);

/* Reads the next token. Blanks between tokens belong to no token. */
enum mb5_class mb5_lex_next(struct mb5_lexer *lx, struct mb5_token *tok);

/* Writes the keywords of these lines in capitals; names, texts, comments and DATA
 * stay as they are. in_comment: as in struct mb5_lexer, 0 at the beginning.
 * Returns how many words are different now. */
long mb5_lex_capitals(char *text, long length, enum mb5_dialect dialect, int *in_comment);

/* Name of a keyword in capitals, NULL if the index is out of range. */
const char *mb5_keyword(int index);

#endif
