/*
 * MUIBasic5 - reading the messages of the compiler.
 */
#include <string.h>
#include "messages.h"

static long number(const char *s, const char *end, const char **after)
{
    long n = 0;
    const char *start = s;

    while (s < end && *s >= '0' && *s <= '9' && n < 100000000L)
        n = n * 10 + *s++ - '0';
    *after = s;
    return s > start ? n : -1;
}

int message_next(const char **at, struct message *m)
{
    const char *s = *at, *end, *p, *q, *after;
    long line, column;

    while (*s == '\n' || *s == '\r')
        s++;
    if (!*s)
        return 0;
    for (end = s; *end && *end != '\n'; end++)
        ;
    *at = end;
    while (end > s && (end[-1] == '\r' || end[-1] == ' '))
        end--;
    memset(m, 0, sizeof *m);
    m->text = s;
    m->length = (long)(end - s);
    for (p = s; p < end; p++) {
        if (*p != ':' || p == s)
            continue;
        line = number(p + 1, end, &q);
        if (line < 0 || q >= end || *q != ':')
            continue;
        column = number(q + 1, end, &after);
        if (column >= 0 && after < end && *after == ':')
            q = after;
        else
            column = 0;
        if (q + 1 < end && q[1] != ' ')
            continue;
        m->file = s;
        m->file_length = (long)(p - s);
        m->line = line;
        m->column = column;
        for (q++; q < end && *q == ' '; q++)
            ;
        m->text = q;
        m->length = (long)(end - q);
        break;
    }
    return 1;
}

long message_is(const struct message *m, const char *text)
{
    long length = (long)strlen(text);

    return m->length >= length && !memcmp(m->text, text, (size_t)length) &&
           (m->length == length || m->text[length] == ' ') ? length : 0;
}
