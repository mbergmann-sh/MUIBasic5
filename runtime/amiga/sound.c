/*
 * MUIBasic5 - SOUND and WAVE with audio.device. Every voice plays its tones one
 * after the other while the program goes on.
 */
#include <devices/audio.h>
#include <dos/dos.h>
#include <exec/execbase.h>
#include <exec/memory.h>
#include <proto/exec.h>
#include <clib/alib_protos.h>
#include <string.h>
#include "mb5_code.h"
#include "mb5_sound.h"

#define LIMIT 14                        /* tones of a voice, measured */
#define HELD  12                        /* the same after SOUND WAIT (held1.bas) */

struct wave {
    int   users;                        /* tones, and WAVE itself */
    long  own;                          /* length if it is none of AmigaBASIC */
    ULONG size;
    BYTE  data[2];                      /* the rest follows */
};

struct note {
    struct IOAudio io;                  /* first: that is what comes back */
    struct wave   *wave;
    struct note   *next;
    int            voice;
};

static struct IOAudio  device;
static struct MsgPort *port;
static int             ready;           /* -1: no sound here */
static unsigned        ours;            /* the voices we have got */
static struct wave    *wave[4];
static int             queued[4];
static int             waiting[4];      /* in held */
static int             limit = LIMIT;
static int             holds;           /* after SOUND WAIT */
static struct note    *held, **last = &held;

static void release(struct wave *w)
{
    if (w && !--w->users)
        FreeMem(w, w->size);
}

static struct wave *new_wave(long bytes)
{
    ULONG size = sizeof(struct wave) + (ULONG)bytes;
    struct wave *w = AllocMem(size, MEMF_CHIP);

    if (w) {
        w->users = 1;
        w->own = 0;
        w->size = size;
    }
    return w;
}

static void free_note(struct note *n)
{
    release(n->wave);
    FreeMem(n, sizeof *n);
}

/* Tones that are over. */
static void sweep(void)
{
    struct note *n;

    while ((n = (struct note *)GetMsg(port)) != NULL) {
        queued[n->voice]--;
        free_note(n);
    }
}

static int command(int what, unsigned voices)
{
    struct IOAudio io = device;

    io.ioa_Request.io_Command = (UWORD)what;
    io.ioa_Request.io_Flags = IOF_QUICK;
    io.ioa_Request.io_Unit = (struct Unit *)(ULONG)voices;
    BeginIO((struct IORequest *)&io);
    return io.ioa_Request.io_Error;
}

static int prepare(void)
{
    if (ready)
        return ready > 0;
    ready = -1;
    port = CreateMsgPort();
    if (!port)
        return 0;
    memset(&device, 0, sizeof device);
    device.ioa_Request.io_Message.mn_ReplyPort = port;
    device.ioa_Request.io_Message.mn_Length = sizeof device;
    if (OpenDevice((CONST_STRPTR)AUDIONAME, 0, (struct IORequest *)&device, 0)) {
        DeleteMsgPort(port);
        port = NULL;
        return 0;
    }
    ready = 1;
    return 1;
}

/* Other programs may have the voice: then it stays silent. */
static int get_voice(int voice)
{
    UBYTE want = (UBYTE)(1 << voice);
    struct IOAudio io;

    if (ours & want)
        return 1;
    io = device;
    io.ioa_Request.io_Command = ADCMD_ALLOCATE;
    io.ioa_Request.io_Flags = ADIOF_NOWAIT | IOF_QUICK;
    io.ioa_Data = &want;
    io.ioa_Length = 1;
    BeginIO((struct IORequest *)&io);
    if (io.ioa_Request.io_Error)
        return 0;
    device.ioa_AllocKey = io.ioa_AllocKey;
    ours |= want;
    return 1;
}

static void send(struct note *n)
{
    n->io.ioa_AllocKey = device.ioa_AllocKey;
    queued[n->voice]++;
    BeginIO((struct IORequest *)&n->io);
}

/* After SOUND RESUME all voices begin at the same time. */
static void send_held(void)
{
    unsigned together = 0;
    struct note *n, *next;

    for (n = held; n; n = n->next)
        if (!queued[n->voice])
            together |= 1U << n->voice;
    if (together)
        command(CMD_STOP, together);
    for (n = held; n; n = next) {
        next = n->next;
        send(n);
    }
    if (together)
        command(CMD_START, together);
    held = NULL;
    last = &held;
    memset(waiting, 0, sizeof waiting);
}

/* Until there is room in the queue. After SOUND WAIT, too, as long as older tones
 * are heard: the original waits there as well, measured with wait1.bas. Ctrl-C ends
 * that; the program sees it, too. */
static int room(int voice)
{
    ULONG mine = 1UL << port->mp_SigBit;

    for (sweep(); queued[voice] && queued[voice] + waiting[voice] >= limit; sweep())
        if (Wait(mine | SIGBREAKF_CTRL_C) & SIGBREAKF_CTRL_C) {
            SetSignal(SIGBREAKF_CTRL_C, SIGBREAKF_CTRL_C);
            return 0;
        }
    return 1;
}

static int play(const struct mb5_tone *t)
{
    long cycles = t->cycles, part;
    struct note *n;

    for (; cycles > 0; cycles -= part) {
        part = cycles > 65535 ? 65535 : cycles;
        if (!room(t->voice))
            return 0;
        if (holds && waiting[t->voice] >= HELD)
            return 14;
        n = AllocMem(sizeof *n, MEMF_PUBLIC | MEMF_CLEAR);
        if (!n)
            return holds ? 14 : 7;               /* measured */
        n->io = device;
        n->io.ioa_Request.io_Command = CMD_WRITE;
        n->io.ioa_Request.io_Flags = ADIOF_PERVOL;
        n->io.ioa_Request.io_Unit = (struct Unit *)(1UL << t->voice);
        n->io.ioa_Data = (UBYTE *)wave[t->voice]->data + t->from;
        n->io.ioa_Length = (ULONG)t->length;
        n->io.ioa_Period = (UWORD)t->period;
        n->io.ioa_Volume = (UWORD)t->volume;
        n->io.ioa_Cycles = (UWORD)part;
        n->voice = t->voice;
        n->wave = wave[t->voice];
        n->wave->users++;
        if (holds) {
            *last = n;
            last = &n->next;
            waiting[n->voice]++;
        } else {
            send(n);
        }
    }
    return 0;
}

static int set_wave(int voice, const struct mb5_arg *a, int count)
{
    long own = a && count == 3 && a[2].type == 'n' ? a[2].n & ~1L : 0;
    struct wave *w = new_wave(own ? own : MB5_WAVES);

    if (!w)
        return 7;
    if (own)
        CopyMem((APTR)a[1].n, w->data, (ULONG)own);
    else
        mb5_wave((signed char *)w->data, a ? a[1].p : NULL);
    w->own = own;
    release(wave[voice]);
    wave[voice] = w;
    return 0;
}

int snd_play(int keyword, int form, struct mb5_arg *a, int count)
{
    /* the clock of Paula: five times that of the timer chips */
    long clock = (long)SysBase->ex_EClockFrequency * 5;
    int word = MB5_WORD(form), error, voice;
    struct mb5_tone t;

    if (keyword == MB5_K_WAVE) {
        error = mb5_wave_error(a, form, count);
        return error ? error : set_wave((int)a[0].n, word == MB5_K_SIN ? NULL : a, count);
    }
    if (word == MB5_K_WAIT) {
        holds = 1;
        return 0;
    }
    if (word == MB5_K_RESUME) {
        holds = 0;
        send_held();
        return 0;
    }
    voice = a[3].type && a[3].n >= 0 && a[3].n < 4 ? (int)a[3].n : 0;
    error = mb5_tone(&t, a, form, clock, wave[voice] ? wave[voice]->own : 0);
    if (error)
        return error;
    if (!wave[voice] && set_wave(voice, NULL, 0))
        return 7;
    return prepare() && get_voice(voice) ? play(&t) : 0;
}

void snd_limit(int tones) { limit = tones ? tones : LIMIT; }

void snd_quiet(int wait)
{
    struct note *n;

    for (; held; held = n) {                     /* nobody said SOUND RESUME */
        n = held->next;
        free_note(held);
    }
    last = &held;
    memset(waiting, 0, sizeof waiting);
    holds = 0;
    if (ready > 0) {
        for (sweep(); wait && queued[0] + queued[1] + queued[2] + queued[3]; sweep())
            if (Wait(1UL << port->mp_SigBit | SIGBREAKF_CTRL_C) & SIGBREAKF_CTRL_C)
                wait = 0;
        if (ours) {
            command(CMD_FLUSH, ours);
            while (queued[0] + queued[1] + queued[2] + queued[3]) {
                sweep();
                if (queued[0] + queued[1] + queued[2] + queued[3])
                    WaitPort(port);
            }
            command(ADCMD_FREE, ours);
        }
        CloseDevice((struct IORequest *)&device);
        DeleteMsgPort(port);
    }
    port = NULL;
    ready = 0;
    ours = 0;
}

void snd_close(int wait)
{
    int i;

    snd_quiet(wait);
    for (i = 0; i < 4; i++) {
        release(wave[i]);
        wave[i] = NULL;
    }
}
