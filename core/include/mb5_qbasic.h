/*
 * MUIBasic5 - makes a program for the dialect MB5 from one for QBasic or
 * QuickBASIC, saved as text. No AmigaOS calls.
 */
#ifndef MB5_QBASIC_H
#define MB5_QBASIC_H

enum mb5_note {
    MB5_Q_RENAMED,      /* a name that is a word of MUIBasic5: has got a digit */
    MB5_Q_LEFT_OUT,     /* statement for the hardware of a PC */
    MB5_Q_ZERO,         /* function that reads the hardware: is always 0 now */
    MB5_Q_MISSING,      /* word of QBasic that MUIBasic5 does not have */
    MB5_Q_DELAY,        /* empty loop: a pause, the same on every computer */
    MB5_Q_INCLUDE       /* $INCLUDE, left for the user */
};

/* Takes the next piece of the new program; 0 stops. */
typedef int (*mb5_q_out)(void *ctx, const char *text, long length);
/* word is not ended by 0. Every word comes once for each reason. */
typedef void (*mb5_q_note)(void *ctx, long line, enum mb5_note note,
                           const char *word, long length);

/* 0 for a file in the own format of QuickBASIC, and for any other that is not
 * a text. What follows the end mark of a PC (26) does not count. */
int mb5_q_is_text(const char *data, long length);

/* Returns 1, 0 if there is no memory or out() has stopped. */
int mb5_qbasic(const char *text, long length, mb5_q_out out, void *ctx,
               mb5_q_note note, void *note_ctx);

/* The same for a program that stays one for QBasic and is made into MB5 whenever
 * it runs: every line keeps its number. Its REM $DIALECT QBASIC becomes SCREEN 0. */
int mb5_qbasic_lines(const char *text, long length, mb5_q_out out, void *ctx,
                     mb5_q_note note, void *note_ctx);

/* English text, with %s for the word. */
const char *mb5_q_text(enum mb5_note note);

/* Dialect a program asks for with REM $DIALECT in one of its first lines, or 0. */
int mb5_dialect_of(const char *text, long length);

#endif
