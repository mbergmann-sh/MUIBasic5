/*
 * MUIBasic5 - what does narrator.device give to audio.device? Speaks a text and keeps
 * every CMD_WRITE: saytap FILE PHONEMES [QUICK]. With QUICK the pieces are answered at
 * once and nothing is heard. The file gets the samples of the first voice,
 * the output tells length, period, volume and voice of each piece.
 */
#include <devices/audio.h>
#include <devices/narrator.h>
#include <exec/memory.h>
#include <proto/dos.h>
#include <proto/exec.h>
#include <stdio.h>
#include <string.h>

unsigned long __stack = 16384;

#define PIECES 2000
#define ROOM   600000

static struct { ULONG unit, length, command, flags; UWORD period, volume, cycles; APTR data, task, io; WORD key; } piece[PIECES];
static volatile LONG pieces, used;
static BYTE *sound;
static ULONG first;
static APTR old;
static LONG quick;
static UBYTE masks[] = {3, 5, 10, 12};

static void begin(struct IOAudio *io __asm__("a1"), struct Device *d __asm__("a6"))
{
    register struct IOAudio *a1 __asm__("a1");
    register struct Device *a6 __asm__("a6");
    register APTR a0 __asm__("a0");
    LONG n = pieces;
    ULONG unit = (ULONG)io->ioa_Request.io_Unit;

    if (n < PIECES) {
        piece[n].command = io->ioa_Request.io_Command;
        piece[n].flags = io->ioa_Request.io_Flags;
        piece[n].unit = unit;
        piece[n].length = io->ioa_Length;
        piece[n].period = io->ioa_Period;
        piece[n].volume = io->ioa_Volume;
        piece[n].cycles = io->ioa_Cycles;
        piece[n].data = io->ioa_Data;
        piece[n].task = FindTask(NULL);
        piece[n].io = io;
        piece[n].key = io->ioa_AllocKey;
        pieces = n + 1;
        if (io->ioa_Request.io_Command == CMD_WRITE) {
            if (!first)
                first = unit;
            if (unit == first && used + io->ioa_Length <= ROOM) {
                CopyMem(io->ioa_Data, sound + used, io->ioa_Length);
                used += io->ioa_Length;
            }
        }
    }
    if (quick && io->ioa_Request.io_Command == CMD_WRITE) {
        io->ioa_Request.io_Flags &= ~IOF_QUICK;
        io->ioa_Request.io_Error = 0;
        ReplyMsg(&io->ioa_Request.io_Message);
        return;
    }
    a1 = io;
    a6 = d;
    a0 = old;
    __asm__ volatile ("jsr (%0)" : "+a"(a0), "+a"(a1) : "a"(a6) : "d0", "d1", "cc", "memory");
}

int main(int argc, char **argv)
{
    struct MsgPort *port = CreateMsgPort();
    struct narrator_rb *v = CreateIORequest(port, sizeof *v);
    static struct IOAudio audio;
    BPTR f;
    LONG i, error;
    struct DateStamp a, b;


    sound = AllocMem(ROOM, MEMF_PUBLIC | MEMF_CLEAR);
    audio.ioa_Request.io_Message.mn_ReplyPort = port;
    if (argc < 3 || !port || !v || !sound ||
        OpenDevice((CONST_STRPTR)AUDIONAME, 0, (struct IORequest *)&audio, 0) ||
        OpenDevice((CONST_STRPTR)"narrator.device", 0, (struct IORequest *)v, 0))
        return 20;
    v->ch_masks = masks;
    v->nm_masks = sizeof masks;
    v->message.io_Command = CMD_WRITE;
    v->message.io_Data = argv[2];
    v->message.io_Length = strlen(argv[2]);
    Forbid();
    old = SetFunction((struct Library *)audio.ioa_Request.io_Device, -30, (APTR)begin);
    Permit();
    quick = argc > 3;
    DateStamp(&a);
    error = DoIO((struct IORequest *)v);
    DateStamp(&b);
    Forbid();
    SetFunction((struct Library *)audio.ioa_Request.io_Device, -30, old);
    Permit();
    Delay(25);
    printf("error %ld pieces %ld bytes %ld rate %d frequency %d\n", error, pieces, used, v->rate,
           v->sampfreq);
    printf("ticks %ld, our task %p\n", (b.ds_Minute - a.ds_Minute) * 3000 + b.ds_Tick - a.ds_Tick,
           FindTask(NULL));
    for (i = 0; i < pieces; i++) {
        if (i == 12 && pieces > 24)
            i = pieces - 12;
        printf("%ld: command %lu flags %lx unit %lx data %p length %lu period %u volume %u cycles %u key %d io %p task %p %s\n",
               i, piece[i].command, piece[i].flags, piece[i].unit, piece[i].data, piece[i].length,
               piece[i].period, piece[i].volume, piece[i].cycles, piece[i].key, piece[i].io, piece[i].task,
               ((struct Node *)piece[i].task)->ln_Name ? ((struct Node *)piece[i].task)->ln_Name : "-");
    }
    f = Open((CONST_STRPTR)argv[1], MODE_NEWFILE);
    Write(f, sound, used);
    Close(f);
    CloseDevice((struct IORequest *)v);
    CloseDevice((struct IORequest *)&audio);
    FreeMem(sound, ROOM);
    return 0;
}
