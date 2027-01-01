/*
 * MUIBasic5 - reader and writer for tokenised AmigaBASIC programs
 * (docs/TOKENFORMAT.md).
 */
#ifndef MB5_TOK_H
#define MB5_TOK_H

/* Receives a piece of text; returns 0 to stop. */
typedef int (*mb5_tok_put)(void *ctx, const char *text, long length);

enum mb5_tok_status {
    MB5_TOK_OK,
    MB5_TOK_NOT_TOKENISED,
    MB5_TOK_DAMAGED,     /* lengths or name numbers do not fit */
    MB5_TOK_UNKNOWN,     /* a code nobody has seen yet */
    MB5_TOK_STOPPED,     /* put() returned 0 */
    MB5_TOK_RANGE,       /* a number, name or line is too large */
    MB5_TOK_MEMORY
};

/* True if the file is tokenised. All other files are plain text. */
int mb5_tok_is(const unsigned char *data, long size);

/* Writes the program as text, every line with a line feed. On an error *line
 * is the number of the line in the file, from 1. line may be NULL. */
enum mb5_tok_status mb5_tok_list(const unsigned char *data, long size,
                                 mb5_tok_put put, void *ctx, long *line);

/* The other way round: text to the contents of a tokenised file. There is no
 * check of the syntax; the original has none when it loads a text either. */
enum mb5_tok_status mb5_tok_make(const char *text, long size, mb5_tok_put put,
                                 void *ctx, long *line);

#endif
