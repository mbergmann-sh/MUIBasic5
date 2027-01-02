/*
 * MUIBasic5 - command line tool: the way to the debugger, see debug.h.
 */
#include <stdio.h>
#include <string.h>
#include "debug.h"

#ifdef __amigaos__

#include <proto/exec.h>
#include <proto/dos.h>
#include "mb5_debug.h"

static char port_name[64];
static struct MsgPort *reply;

int channel_open(const char *where)
{
    struct MsgPort *port;

    snprintf(port_name, sizeof port_name, "%s", where);
    Forbid();
    port = FindPort((CONST_STRPTR)port_name);
    Permit();
    if (port)
        reply = CreateMsgPort();
    return reply != NULL;
}

const char *channel_ask(const char *question)
{
    static struct mb5_debug_message m;
    struct MsgPort *port;

    memset(&m, 0, sizeof m);
    m.message.mn_ReplyPort = reply;
    m.message.mn_Length = sizeof m;
    m.question = question;
    Forbid();
    port = reply ? FindPort((CONST_STRPTR)port_name) : NULL;
    if (port)
        PutMsg(port, &m.message);
    Permit();
    if (!port)
        return NULL;
    WaitPort(reply);
    GetMsg(reply);
    SetSignal(0, SIGBREAKF_CTRL_D);              /* a pause that came too late */
    return m.answer ? m.answer : "go";
}

/* Not CTRL_E: that one wakes the runtime for windows and events. */
int channel_pause(void)
{
    return (SetSignal(0, SIGBREAKF_CTRL_D) & SIGBREAKF_CTRL_D) != 0;
}

void channel_wait(void) { Delay(5); }

void channel_close(void)
{
    if (reply)
        DeleteMsgPort(reply);
    reply = NULL;
}

#else

static FILE *in, *out;

int channel_open(const char *where)
{
    char name[1024];

    if (strlen(where) > sizeof name - 5)
        return 0;
    sprintf(name, "%s.in", where);
    in = fopen(name, "r");
    sprintf(name, "%s.out", where);
    out = fopen(name, "w");
    return in && out;
}

const char *channel_ask(const char *question)
{
    static char line[1024];

    fprintf(out, "%s\n", question);              /* an empty line behind it */
    if (!strncmp(question, "trace", 5))
        return "go";
    if (!fgets(line, sizeof line, in))
        return NULL;
    line[strcspn(line, "\n")] = '\0';
    return line;
}

int  channel_pause(void) { return 0; }
void channel_wait(void) { }

void channel_close(void)
{
    if (in)
        fclose(in);
    if (out)
        fclose(out);
    in = out = NULL;
}

#endif
