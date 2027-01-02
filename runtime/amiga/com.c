/*
 * MUIBasic5 - COM1: with serial.device.
 */
#include <devices/serial.h>
#include <dos/dos.h>
#include <proto/exec.h>
#include <clib/alib_protos.h>
#include <stdlib.h>
#include "mb5_com.h"

struct com {
    struct IOExtSer *io;
    struct MsgPort  *port;
};

/* Ctrl-C ends the waiting; the program sees it, too. */
static int finish(struct com *c)
{
    struct IORequest *io = (struct IORequest *)c->io;

    while (!CheckIO(io))
        if (Wait(1UL << c->port->mp_SigBit | SIGBREAKF_CTRL_C) & SIGBREAKF_CTRL_C) {
            SetSignal(SIGBREAKF_CTRL_C, SIGBREAKF_CTRL_C);
            if (!CheckIO(io))
                AbortIO(io);
            break;
        }
    return !WaitIO(io);
}

void *com_open(const struct mb5_com *name)
{
    struct com *c = calloc(1, sizeof *c);
    struct IOExtSer *io;

    if (!c)
        return NULL;
    c->port = CreateMsgPort();
    c->io = io = c->port ? (struct IOExtSer *)CreateIORequest(c->port, sizeof *io) : NULL;
    if (io)
        io->io_SerFlags = SERF_SHARED;           /* two files at once are allowed */
    if (!io || OpenDevice((CONST_STRPTR)SERIALNAME, 0, (struct IORequest *)io, 0)) {
        if (io)
            DeleteIORequest((struct IORequest *)io);
        if (c->port)
            DeleteMsgPort(c->port);
        free(c);
        return NULL;
    }
    if (name->baud)
        io->io_Baud = (ULONG)name->baud;
    if (name->parity) {
        io->io_SerFlags &= (UBYTE)~(SERF_PARTY_ON | SERF_PARTY_ODD);
        if (name->parity != 'N')
            io->io_SerFlags |= name->parity == 'O' ? SERF_PARTY_ON | SERF_PARTY_ODD
                                                   : SERF_PARTY_ON;
    }
    if (name->data)
        io->io_ReadLen = io->io_WriteLen = (UBYTE)name->data;
    if (name->stop)
        io->io_StopBits = (UBYTE)name->stop;
    io->IOSer.io_Command = SDCMD_SETPARAMS;
    if (DoIO((struct IORequest *)io)) {
        com_close(c);
        return NULL;
    }
    return c;
}

long com_waiting(void *com)
{
    struct com *c = com;

    c->io->IOSer.io_Command = SDCMD_QUERY;
    return DoIO((struct IORequest *)c->io) ? 0 : (long)c->io->IOSer.io_Actual;
}

static int transfer(struct com *c, int command, APTR data, long length)
{
    c->io->IOSer.io_Command = (UWORD)command;
    c->io->IOSer.io_Data = data;
    c->io->IOSer.io_Length = (ULONG)length;
    SendIO((struct IORequest *)c->io);
    return finish(c);
}

long com_read(void *com, char *to, long size)
{
    return transfer(com, CMD_READ, to, size) ? size : 0;
}

int com_write(void *com, const char *s, long length)
{
    return transfer(com, CMD_WRITE, (APTR)s, length);
}

void com_close(void *com)
{
    struct com *c = com;

    CloseDevice((struct IORequest *)c->io);
    DeleteIORequest((struct IORequest *)c->io);
    DeleteMsgPort(c->port);
    free(c);
}
