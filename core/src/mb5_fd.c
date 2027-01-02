/*
 * MUIBasic5 - .fd to .bmap. The format of .bmap is in runtime/src/mb5_library.c.
 *
 * A line of an .fd file: Name(argument,...)(register,...) with a comma or a slash
 * between registers, * in front of a comment, or ##bias with the offset of the next
 * routine. Each routine takes 6 bytes of the jump table.
 */
#include <stdlib.h>
#include <string.h>
#include "mb5_fd.h"

enum { LONGEST = 64, MOST = 16 };

static int lower(int c) { return c >= 'A' && c <= 'Z' ? c + 32 : c; }

static int is_letter(int c)
{
    c = lower(c);
    return (c >= 'a' && c <= 'z') || (c >= '0' && c <= '9') || c == '_' || c == '.';
}

static int starts(const char *p, const char *end, const char *word)
{
    for (; *word; word++, p++)
        if (p == end || lower((unsigned char)*p) != *word)
            return 0;
    return 1;
}

/* Words of BASIC get an x in front, as with ConvertFD of the Extras disk. */
static int is_word_of_basic(const char *name, long length)
{
    static const char *const word[] = {"abs", "close", "exit", "input", "open", "output",
                                       "read", "tan", "translate", "wait", "write"};
    unsigned i;

    for (i = 0; i < sizeof word / sizeof *word; i++)
        if ((long)strlen(word[i]) == length && starts(name, name + length, word[i]))
            return 1;
    return 0;
}

static const char *blanks(const char *p, const char *end)
{
    while (p < end && (*p == ' ' || *p == '\t'))
        p++;
    return p;
}

/* Registers from behind "(": their number, -1 for a mistake, -2 if BASIC cannot
 * load them. */
static int registers(const char *p, const char *end, unsigned char *to)
{
    int count = 0, kind, cannot = 0;

    p = blanks(p, end);
    if (p < end && *p == ')')
        return 0;
    for (;; p++) {
        p = blanks(p, end);
        if (end - p < 3)
            return -1;
        kind = lower((unsigned char)*p++);
        if ((kind != 'd' && kind != 'a') || *p < '0' || *p > '7' || count == MOST)
            return -1;
        if (kind == 'a' && *p > '4')
            cannot = 1;
        to[count++] = (unsigned char)(*p++ - '0' + (kind == 'a' ? 9 : 1));
        p = blanks(p, end);
        if (p < end && *p == '-')
            cannot = 1;                          /* d0-d1: a DOUBLE */
        while (p < end && *p == '-' && end - p > 3)
            p += 3;
        if (p == end)
            return -1;
        if (*p == ')')
            return cannot ? -2 : count;
        if (*p != ',' && *p != '/')
            return -1;
    }
}

int mb5_fd_convert(const char *text, long length, struct mb5_fd *fd,
                   void (*left_out)(const char *name))
{
    const char *p = text, *end = text + length, *line, *name, *q;
    unsigned char reg[MOST], *m;
    char copy[LONGEST + 1];
    long offset = 30, n, room = 0;
    int count;

    memset(fd, 0, sizeof *fd);
    while (p < end) {
        line = p;
        while (p < end && *p != '\n' && *p != '\r')
            p++;
        q = p;                                   /* end of this line */
        fd->line++;
        if (p < end && *p++ == '\r' && p < end && *p == '\n')
            p++;
        line = blanks(line, q);
        if (line == q || *line == '*')
            continue;
        if (*line == '#') {
            if (starts(line, q, "##end"))
                break;
            if (!starts(line, q, "##bias"))
                continue;
            line = blanks(line + 6, q);
            for (n = 0; line < q && *line >= '0' && *line <= '9' && n < 32768; line++)
                n = n * 10 + *line - '0';
            if (!n || n > 32768)
                goto mistake;
            offset = n;
            continue;
        }
        for (name = line; line < q && is_letter((unsigned char)*line); line++)
            ;
        n = line - name;
        line = blanks(line, q);
        if (!n || n > LONGEST || line == q || *line != '(' || offset > 32768)
            goto mistake;
        while (line < q && *line != ')')
            line++;
        if (line < q)
            line = blanks(line + 1, q);
        else
            goto mistake;
        count = line < q && *line == '(' ? registers(line + 1, q, reg) : 0;
        if (count == -1)
            goto mistake;
        if (count < 0) {
            fd->left_out++;
            memcpy(copy, name, (size_t)n);
            copy[n] = 0;
            if (left_out)
                left_out(copy);
        } else {
            if (fd->size + n + count + 5 > room) {
                room = room * 2 + 2048;
                m = realloc(fd->map, (size_t)room);
                if (!m) {
                    free(fd->map);
                    fd->map = NULL;
                    return 7;
                }
                fd->map = m;
            }
            m = fd->map + fd->size;
            if (is_word_of_basic(name, n))
                *m++ = 'x';
            memcpy(m, name, (size_t)n);
            m += n;
            *m++ = 0;
            *m++ = (unsigned char)((65536 - offset) >> 8);
            *m++ = (unsigned char)(65536 - offset);
            memcpy(m, reg, (size_t)count);
            m += count;
            *m++ = 0;
            fd->size = (long)(m - fd->map);
            fd->routines++;
        }
        offset += 6;
    }
    return 0;
mistake:
    free(fd->map);
    fd->map = NULL;
    return 2;
}
