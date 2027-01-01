/*
 * MUIBasic5 - messages of the compiler, one line of text each:
 *     file:line:column: text    file:line: text    text
 * Names of files may contain colons. No AmigaOS calls.
 */
#ifndef MESSAGES_H
#define MESSAGES_H

struct message {
    const char *file;               /* not terminated; NULL if there is none */
    long        file_length;
    long        line, column;       /* from 1; 0 if unknown */
    const char *text;
    long        length;
};

/* Takes one line from *at on and moves *at behind it. Returns 0 at the end. */
int message_next(const char **at, struct message *m);

/* Is this the text of error number n? Returns the length of it, or 0. */
long message_is(const struct message *m, const char *text);

#endif
