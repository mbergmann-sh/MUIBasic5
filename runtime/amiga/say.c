/*
 * MUIBasic5 - SAY with narrator.device, TRANSLATE$ with translator.library. They
 * belong to AmigaOS 1.3; without them there is error 5 as in the original.
 * SAYSAVE answers what narrator.device writes to audio.device and keeps it.
 */
#include <devices/audio.h>
#include <devices/narrator.h>
#include <dos/dosextens.h>
#include <exec/memory.h>
#include <exec/errors.h>
#include <exec/execbase.h>
#include <proto/exec.h>
#include <stdlib.h>
#include <string.h>
#include "mb5_code.h"
#include "mb5_say.h"
#include "mb5_sound.h"
#include "mb5_library.h"

/* The requests up to version 34; newer ones take them, too, as long as nobody asks
 * for more with NDF_NEWIORB. */
struct old_mouth {
    struct IOStdReq message;
    UWORD  rate, pitch, mode, sex;
    UBYTE *ch_masks;
    UWORD  nm_masks, volume, sampfreq;
    UBYTE  mouths, chanmask, numchan, pad;
    UBYTE  width, height, shape, pad2;
    char   room[32];                    /* if a device writes more */
};

static struct MsgPort  *port, *mouth_port;
static struct old_mouth voice, mouth;
static int              opened, busy;
static char            *spoken, *translated;
static struct mb5_speech now;
static const char       *hint = "";

const char *say_hint(void) { return hint; }

static void forget_text(void)
{
    free(spoken);
    spoken = NULL;
    busy = 0;
}

/* Until it has spoken. Ctrl-C stops it; the program sees it, too. */
static void finish(int stop)
{
    struct IORequest *io = (struct IORequest *)&voice;

    if (!busy)
        return;
    while (!stop && !CheckIO(io))
        if (Wait(1UL << port->mp_SigBit | SIGBREAKF_CTRL_C) & SIGBREAKF_CTRL_C) {
            SetSignal(SIGBREAKF_CTRL_C, SIGBREAKF_CTRL_C);
            stop = 1;
        }
    if (!CheckIO(io))
        AbortIO(io);
    WaitIO(io);
    forget_text();
}

static int open_narrator(void)
{
    LONG error = 1;

    if (opened)
        return 1;
    port = CreateMsgPort();
    mouth_port = CreateMsgPort();
    if (port && mouth_port) {
        memset(&voice, 0, sizeof voice);
        voice.message.io_Message.mn_ReplyPort = port;
        voice.message.io_Message.mn_Length = sizeof voice;
        nat_quiet(1);
        error = OpenDevice((CONST_STRPTR)"narrator.device", 0, (struct IORequest *)&voice, 0);
        nat_quiet(0);
    }
    if (error) {
        if (port)
            DeleteMsgPort(port);
        if (mouth_port)
            DeleteMsgPort(mouth_port);
        port = mouth_port = NULL;
        return 0;
    }
    opened = 1;
    return 1;
}

static int speak(const struct mb5_arg *text, const struct mb5_speech *s)
{
    if (!open_narrator()) {
        hint = " (SAY needs narrator.device: copy it from the Workbench 1.3 disk to DEVS:)";
        return 5;
    }
    if (busy && CheckIO((struct IORequest *)&voice))
        finish(0);
    if (busy) {
        finish(now.alongside && s->alongside && s->control);
        if (s->alongside && s->control == 1)
            return 0;
    }
    snd_quiet(1);                                /* the device needs the voices */
    now = *s;
    spoken = malloc((size_t)text->n + 2);
    if (!spoken)
        return 7;
    memcpy(spoken, text->s, (size_t)text->n);
    spoken[text->n] = 0;
    voice.rate = s->rate;
    voice.pitch = s->pitch;
    voice.mode = s->mode;
    voice.sex = s->sex;
    voice.ch_masks = now.channel;
    voice.nm_masks = (UWORD)s->channels;
    voice.volume = s->volume;
    voice.sampfreq = s->frequency;
    voice.mouths = (UBYTE)s->alongside;
    voice.message.io_Command = CMD_WRITE;
    voice.message.io_Data = spoken;
    voice.message.io_Length = (ULONG)text->n;
    mouth = voice;
    busy = 1;
    SendIO((struct IORequest *)&voice);
    if (!s->alongside) {
        finish(0);
        return voice.message.io_Error == ND_PhonErr ? 5 : 0;
    }
    return 0;
}

/* A piece of sound as narrator.device made it */
struct piece {
    struct piece *next;
    ULONG size, length;
};
static struct piece *pieces, **last_piece;
static struct Unit  *voice_unit;                 /* it writes the same for left and right */
static UWORD         period;
static int           no_room;
static APTR          begin_io;

/* BeginIO() of audio.device meanwhile; runs in the task of the caller. */
static void listen(struct IOAudio *io __asm__("a1"), struct Device *d __asm__("a6"))
{
    register struct IOAudio *a1 __asm__("a1");
    register struct Device *a6 __asm__("a6");
    register APTR a0 __asm__("a0");
    const char *name = FindTask(NULL)->tc_Node.ln_Name;
    struct piece *p;
    ULONG size;

    if (io->ioa_Request.io_Command == CMD_WRITE && name && !strcmp(name, "narrator.device")) {
        if (!voice_unit) {
            voice_unit = io->ioa_Request.io_Unit;
            period = io->ioa_Period;
        }
        if (voice_unit == io->ioa_Request.io_Unit) {
            size = sizeof *p + io->ioa_Length;
            p = AllocMem(size, MEMF_PUBLIC);
            if (p) {
                p->next = NULL;
                p->size = size;
                p->length = io->ioa_Length;
                CopyMem(io->ioa_Data, p + 1, p->length);
                *last_piece = p;
                last_piece = &p->next;
            } else {
                no_room = 1;
            }
        }
        io->ioa_Request.io_Flags &= ~IOF_QUICK;
        io->ioa_Request.io_Error = 0;
        ReplyMsg(&io->ioa_Request.io_Message);
        return;
    }
    a1 = io;
    a6 = d;
    a0 = begin_io;
    __asm__ volatile ("jsr (%0)" : "+a"(a0), "+a"(a1) : "a"(a6) : "d0", "d1", "cc", "memory");
}

int say_record(const struct mb5_arg *text, const struct mb5_speech *s,
               signed char **samples, long *count, long *rate)
{
    static struct IOAudio audio;
    struct mb5_speech wait = *s;
    struct piece *p;
    signed char *to;
    BYTE result;
    int error;

    *samples = NULL;
    *count = 0;
    if (!open_narrator()) {
        hint = " (SAYSAVE needs narrator.device: copy it from the Workbench 1.3 disk to DEVS:)";
        return 5;
    }
    finish(0);
    memset(&audio, 0, sizeof audio);             /* no voices */
    if (OpenDevice((CONST_STRPTR)AUDIONAME, 0, (struct IORequest *)&audio, 0))
        return 5;
    last_piece = &pieces;
    voice_unit = NULL;
    period = 0;
    no_room = 0;
    wait.alongside = wait.control = 0;
    Forbid();
    begin_io = SetFunction((struct Library *)audio.ioa_Request.io_Device, -30, (APTR)listen);
    Permit();
    error = speak(text, &wait);
    Forbid();
    SetFunction((struct Library *)audio.ioa_Request.io_Device, -30, begin_io);
    Permit();
    CloseDevice((struct IORequest *)&audio);
    result = voice.message.io_Error;
    for (p = pieces; p; p = p->next)
        *count += p->length;
    *rate = period ? SysBase->ex_EClockFrequency * 5 / period : 0;
    if (!error && result && result != IOERR_ABORTED)
        error = result == ND_NoMem ? 7 : 57;
    if (!error && no_room)
        error = 7;
    if (!error && !result) {
        *samples = malloc(*count + 1);
        if (!*samples)
            error = 7;
    }
    to = *samples;
    while ((p = pieces) != NULL) {
        pieces = p->next;
        if (to) {
            memcpy(to, p + 1, p->length);
            to += p->length;
        }
        FreeMem(p, p->size);
    }
    return error;
}

/* SAY(n) of ACE: 0 does it speak, 1 and 2 width and height of the mouth then. */
static void look(struct mb5_arg *a)
{
    static long width, height;

    if (a->n == 0) {
        width = height = 0;
        if (busy && !CheckIO((struct IORequest *)&voice)) {
            mouth.message.io_Message.mn_ReplyPort = mouth_port;
            mouth.message.io_Command = CMD_READ;
            mouth.message.io_Error = 0;
            mouth.width = mouth.height = 0;
            DoIO((struct IORequest *)&mouth);
            a->n = mouth.message.io_Error ? 0 : -1;
            width = mouth.width;
            height = mouth.height;
        }
    } else {
        a->n = a->n == 1 ? width : height;
    }
}

static int translate(struct mb5_arg *a)
{
    static const long most = 32767;
    struct Library *TranslatorBase;
    long room = a[0].n * 16 + 256;
    LONG rest;

    free(translated);
    translated = malloc((size_t)(room > most ? most : room) + 1);
    if (!translated)
        return 7;
    memset(translated, 0, (size_t)(room > most ? most : room) + 1);
    nat_quiet(1);
    TranslatorBase = OpenLibrary((CONST_STRPTR)"translator.library", 0);
    nat_quiet(0);
    if (!TranslatorBase) {
        hint = " (TRANSLATE$ needs translator.library: copy it from the Workbench 1.3 disk to LIBS:)";
        return 5;
    }
    {
        register LONG result __asm__("d0") = a[0].n;
        register CONST_STRPTR from __asm__("a0") = (CONST_STRPTR)a[0].s;
        register char *to __asm__("a1") = translated;
        register LONG size __asm__("d1") = room > most ? most : room;
        register struct Library *base __asm__("a6") = TranslatorBase;

        __asm__ volatile ("jsr a6@(-30:W)" : "+r"(result), "+r"(from), "+r"(to), "+r"(size)
                          : "r"(base) : "d2", "d3", "a2", "a3", "fp0", "fp1", "cc", "memory");
        rest = result;
    }
    CloseLibrary(TranslatorBase);
    a[1].type = '$';
    a[1].s = translated;
    a[1].n = (long)strlen(translated);
    return rest < 0 && room > most ? 5 : 0;
}

int say_command(int keyword, struct mb5_arg *a, int count)
{
    struct mb5_speech s;
    int error;

    if (keyword == MB5_K_TRANSLATE_S)
        return translate(a);
    if (count == 1) {
        look(a);
        return 0;
    }
    error = mb5_speech(&s, &a[1]);
    return error ? error : speak(&a[0], &s);
}

void say_close(int wait)
{
    free(translated);
    translated = NULL;
    if (!opened)
        return;
    finish(!wait);
    CloseDevice((struct IORequest *)&voice);
    DeleteMsgPort(port);
    DeleteMsgPort(mouth_port);
    port = mouth_port = NULL;
    opened = 0;
}
