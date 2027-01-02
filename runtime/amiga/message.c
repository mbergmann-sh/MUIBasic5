/*
 * MUIBasic5 - messages between programs: public ports of Exec. A message is a struct
 * Message with the text and a 0 behind it. That is our own form; whether programs made
 * by ACE understand it is not known.
 */
#include <dos/dos.h>
#include <exec/memory.h>
#include <exec/ports.h>
#include <proto/exec.h>
#include <string.h>
#include "mb5_port.h"

struct text {
    struct Message m;
    LONG           length;
    char           s[1];
};
struct channel {
    struct MsgPort *port;               /* public, or for the answers */
    int             reads;
    int             out;                /* so many messages were not answered */
    char           *last;               /* what READ has given */
    struct text    *next;               /* WAIT has found it */
    char            name[64];
};

void *msg_open(const char *name, int reads)
{
    struct channel *c;
    struct MsgPort *there;

    if (strlen(name) >= sizeof c->name || !(c = AllocVec(sizeof *c, MEMF_ANY | MEMF_CLEAR)))
        return NULL;
    strcpy(c->name, name);
    c->reads = reads;
    c->port = CreateMsgPort();
    if (c->port) {
        Forbid();
        there = FindPort((CONST_STRPTR)name);
        if (reads && !there) {
            c->port->mp_Node.ln_Name = c->name;
            AddPort(c->port);
        }
        Permit();
        if ((there != NULL) != reads)
            return c;
        DeleteMsgPort(c->port);
    }
    FreeVec(c);
    return NULL;
}

static struct text *next_text(struct channel *c)
{
    struct text *t = c->next;

    c->next = NULL;
    return t ? t : (struct text *)GetMsg(c->port);
}

const char *msg_read(void *channel, long *length)
{
    struct channel *c = channel;
    struct text *t = c->reads ? next_text(c) : NULL;
    char *copy;

    if (!t)
        return NULL;
    copy = AllocVec((ULONG)t->length + 1, MEMF_ANY);
    if (copy) {
        memcpy(copy, t->s, (size_t)t->length + 1);
        *length = t->length;
        FreeVec(c->last);
        c->last = copy;
    }
    ReplyMsg(&t->m);
    return copy;
}

/* Takes the answers that are there. */
static void answers(struct channel *c)
{
    struct Message *m;

    while ((m = GetMsg(c->port)) != NULL) {
        FreeVec(m);
        c->out--;
    }
}

int msg_write(void *channel, const char *s, long length)
{
    struct channel *c = channel;
    struct MsgPort *to;
    struct text *t;

    if (c->reads)
        return 0;
    answers(c);
    t = AllocVec(sizeof *t + (ULONG)length, MEMF_PUBLIC | MEMF_CLEAR);
    if (!t)
        return 0;
    t->m.mn_ReplyPort = c->port;
    t->m.mn_Length = (UWORD)(sizeof *t + length > 65535 ? 65535 : sizeof *t + length);
    t->length = length;
    memcpy(t->s, s, (size_t)length);
    Forbid();
    to = FindPort((CONST_STRPTR)c->name);
    if (to)
        PutMsg(to, &t->m);
    Permit();
    if (!to) {
        FreeVec(t);
        return 0;
    }
    c->out++;
    return 1;
}

int msg_wait(void *channel)
{
    struct channel *c = channel;

    for (;;) {
        if (c->reads)
            c->next = next_text(c);
        else
            answers(c);
        if (c->reads ? c->next != NULL : !c->out)
            return 1;
        if (Wait(1UL << c->port->mp_SigBit | SIGBREAKF_CTRL_C) & SIGBREAKF_CTRL_C) {
            SetSignal(SIGBREAKF_CTRL_C, SIGBREAKF_CTRL_C);       /* for the program */
            return 0;
        }
    }
}

void msg_clear(void *channel)
{
    struct channel *c = channel;
    struct text *t;

    if (!c->reads) {
        answers(c);
        return;
    }
    while ((t = next_text(c)) != NULL)
        ReplyMsg(&t->m);
}

/* Answers that do not come: port and messages stay in memory, somebody may still have
 * them. */
void msg_close(void *channel)
{
    struct channel *c = channel;

    if (c->reads) {
        Forbid();
        RemPort(c->port);
        msg_clear(c);
        DeleteMsgPort(c->port);
        Permit();
    } else if (msg_wait(c)) {
        DeleteMsgPort(c->port);
    }
    FreeVec(c->last);
    FreeVec(c);
}
