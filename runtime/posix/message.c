/*
 * MUIBasic5 - messages on a PC: only inside of one program, for tests.
 */
#include <stdlib.h>
#include <string.h>
#include "mb5_port.h"

struct text {
    struct text *next;
    long         length;
    char         s[1];
};
struct channel {
    struct channel *next;
    int             reads;
    char            name[64];
    struct text    *first, *last;               /* last: what READ has given */
};
static struct channel *all;

static struct channel *reader(const char *name)
{
    struct channel *c = all;

    while (c && (!c->reads || strcmp(c->name, name)))
        c = c->next;
    return c;
}

void *msg_open(const char *name, int reads)
{
    struct channel *c;

    if ((reader(name) != NULL) == reads || strlen(name) >= sizeof c->name)
        return NULL;
    c = calloc(1, sizeof *c);
    if (!c)
        return NULL;
    c->reads = reads;
    strcpy(c->name, name);
    c->next = all;
    all = c;
    return c;
}

const char *msg_read(void *channel, long *length)
{
    struct channel *c = channel;

    if (!c->first)
        return NULL;
    free(c->last);
    c->last = c->first;
    c->first = c->last->next;
    *length = c->last->length;
    return c->last->s;
}

int msg_write(void *channel, const char *s, long length)
{
    struct channel *to = reader(((struct channel *)channel)->name);
    struct text *t = to ? calloc(1, sizeof *t + (size_t)length) : NULL, **p;

    if (!t || ((struct channel *)channel)->reads) {
        free(t);
        return 0;
    }
    memcpy(t->s, s, (size_t)length);
    t->length = length;
    for (p = &to->first; *p; p = &(*p)->next)
        ;
    *p = t;
    return 1;
}

int msg_wait(void *channel) { (void)channel; return 1; }

void msg_clear(void *channel)
{
    long n;

    while (msg_read(channel, &n))
        ;
}

void msg_close(void *channel)
{
    struct channel **p = &all, *c = channel;

    msg_clear(c);
    while (*p != c)
        p = &(*p)->next;
    *p = c->next;
    free(c->last);
    free(c);
}
