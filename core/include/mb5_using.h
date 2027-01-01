/*
 * MUIBasic5 - formats of PRINT USING.
 */
#ifndef MB5_USING_H
#define MB5_USING_H

/* Receives a piece of text; returns 0 to stop. */
typedef int (*mb5_using_put)(void *ctx, const char *text, long length);

/* Writes the characters in front of the next field. Returns what the field is
 * for: '#' number, '$' text, 0 if the format has ended, -1 if it is wrong. */
int mb5_using_next(const char *format, long length, long *pos,
                   mb5_using_put put, void *ctx);

/* Writes a value into the field at *pos and goes behind it. */
void mb5_using_number(const char *format, long length, long *pos, double value,
                      int is_double, mb5_using_put put, void *ctx);
void mb5_using_text(const char *format, long length, long *pos,
                    const char *text, long size, mb5_using_put put, void *ctx);

#endif
