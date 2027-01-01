/*
 * MUIBasic5 - windows, screens and drawing on AmigaOS (V37 or newer).
 *
 * Windows are as those of AmigaBASIC: GimmeZeroZero, and the coordinates of
 * WINDOW are those of the inside. What is not in the manual was measured, see
 * docs/DECISIONS.md and tests/amigabasic/original.
 */
#include <exec/memory.h>
#include <exec/tasks.h>
#include <devices/inputevent.h>
#include <devices/timer.h>
#include <graphics/gfxbase.h>
#include <graphics/gfxmacros.h>
#include <graphics/modeid.h>
#include <intuition/intuitionbase.h>
#include <intuition/screens.h>
#include <proto/dos.h>
#include <proto/exec.h>
#include <proto/graphics.h>
#include <proto/intuition.h>
#include <proto/keymap.h>
#include <proto/timer.h>
#include <string.h>
#include "mb5_circle.h"
#include "mb5_native.h"
#include "mb5_object.h"
#include "mb5_screen.h"

#define POINTS  20                      /* of AREA */
#define SCREENS 4
#define KEYS    64

/* The port for all messages uses this signal. mb5_68k.c knows it, too: bit 5
 * of the byte where Ctrl-C has bit 4. */
#define WAKE_BIT SIGBREAKB_CTRL_E
#define WAKE     SIGBREAKF_CTRL_E
_Static_assert(WAKE_BIT == 8 + MB5_WAKE_BIT && SIGBREAKB_CTRL_C == 8 + MB5_BREAK_BIT,
               "compiled code tests other signals");

#define IDCMP (IDCMP_CLOSEWINDOW | IDCMP_RAWKEY | IDCMP_MOUSEBUTTONS | IDCMP_MENUPICK)

/* Also kept for a closed window: its place. */
struct win {
    struct win      *next;
    int              id;
    struct Window   *w;
    int              screen;            /* 1 to 4, 0: public screen */
    int              placed;
    WORD             x, y, width, height;       /* inside */
    char            *title;
    UWORD           *pattern;
    ULONG            pattern_size;
    PLANEPTR         raster;            /* for the filling */
    ULONG            raster_size;
    struct TmpRas    tmpras;
    WORD             last_x, last_y;    /* for STEP */
    UBYTE            front, back;
    int              points;
    WORD             point[POINTS][2];
    struct mb5_objects objects;
    int              drawn;             /* so many objects are to be seen */
    int              dirty;             /* something was drawn over them */
};

const char *scr_title;

/* Not opened by the startup code: most programs need none of them. */
struct IntuitionBase *IntuitionBase;
struct GfxBase       *GfxBase;
struct Library       *KeymapBase;
struct Device        *TimerBase;

static struct win      *wins;
static struct win      *output;         /* or NULL: output goes nowhere */
static struct win      *closed;         /* the output window is this closed one */
static int              asks;           /* the program looks at WINDOW(7) */
static struct MsgPort   port;
static struct Task     *me;
static struct TextFont *font;
static struct Screen   *screens[SCREENS];
static struct Screen   *shared;         /* public screen, locked */
static struct Screen   *own;            /* in its place, see first_screen() */
static UWORD            old_colour[32];
static ULONG            changed;        /* colours of the public screen */
static int              ready, ever;    /* was there ever a window */
static int              stopped;
static int              noticed;        /* something SLEEP wakes up for */
static int              again;          /* an event waits: no SLEEP now */
static int              happened;       /* MB5_ON_..., for the next scr_poll() */
static UBYTE            keys[KEYS];
static int              key_in, key_out;

/* ------------------------------------------------------ start and end --- */

static void start_port(struct MsgPort *p)
{
    me = FindTask(NULL);
    p->mp_Node.ln_Type = NT_MSGPORT;
    p->mp_Flags = PA_SIGNAL;
    p->mp_SigBit = WAKE_BIT;
    p->mp_SigTask = me;
    p->mp_MsgList.lh_Head = (struct Node *)&p->mp_MsgList.lh_Tail;
    p->mp_MsgList.lh_Tail = NULL;
    p->mp_MsgList.lh_TailPred = (struct Node *)&p->mp_MsgList.lh_Head;
    p->mp_MsgList.lh_Type = NT_MESSAGE;
}

static int prepare(void)
{
    static struct TextAttr topaz = {(STRPTR)"topaz.font", 8, FS_NORMAL, FPF_ROMFONT};

    if (ready)
        return ready > 0;
    ready = -1;
    IntuitionBase = (struct IntuitionBase *)OpenLibrary((CONST_STRPTR)"intuition.library", 37);
    GfxBase = (struct GfxBase *)OpenLibrary((CONST_STRPTR)"graphics.library", 37);
    KeymapBase = OpenLibrary((CONST_STRPTR)"keymap.library", 37);
    if (!IntuitionBase || !GfxBase || !KeymapBase)
        return 0;
    font = OpenFont(&topaz);
    if (!font)
        return 0;
    start_port(&port);
    ready = 1;
    return 1;
}

static struct win *find(int id)
{
    struct win *w;

    for (w = wins; w && w->id != id; w = w->next)
        ;
    return w;
}

static void no_objects(struct win *w);

static void shut(struct win *w)
{
    struct IntuiMessage *m;
    struct Node *next;
    struct win *k;
    int active;

    if (!w->w)
        return;
    no_objects(w);
    active = w->w == IntuitionBase->ActiveWindow;
    ClearMenuStrip(w->w);
    w->x = w->w->LeftEdge;
    w->y = w->w->TopEdge;
    w->width = w->w->GZZWidth;
    w->height = w->w->GZZHeight;
    Forbid();
    for (m = (struct IntuiMessage *)port.mp_MsgList.lh_Head;
         (next = m->ExecMessage.mn_Node.ln_Succ) != NULL;
         m = (struct IntuiMessage *)next)
        if (m->IDCMPWindow == w->w) {
            Remove(&m->ExecMessage.mn_Node);
            ReplyMsg(&m->ExecMessage);
        }
    w->w->UserPort = NULL;
    ModifyIDCMP(w->w, 0);
    Permit();
    CloseWindow(w->w);
    w->w = NULL;
    if (w->raster) {
        WaitBlit();
        FreeMem(w->raster, w->raster_size);
    }
    w->raster = NULL;
    if (w->pattern)
        FreeMem(w->pattern, w->pattern_size);
    w->pattern = NULL;
    FreeVec(w->title);
    w->title = NULL;
    if (output != w)
        return;
    closed = NULL;
    /* The active one. If that was this one, none is active on the old system
     * and window 1 is next. AmigaOS since 2.0 would activate another one. */
    output = NULL;
    for (k = wins; k; k = k->next)
        if (k->w && (!output || (active ? k->id == 1
                                        : k->w == IntuitionBase->ActiveWindow)))
            output = k;
}

static void shut_screen(int i)
{
    struct win *w;

    if (!screens[i])
        return;
    for (w = wins; w; w = w->next)
        if (w->screen == i + 1)
            shut(w);
    CloseScreen(screens[i]);
    screens[i] = NULL;
}

static void free_menus(void);
static void no_motion(void);
static int planes(const struct win *w);
static int colours(const struct win *w);

void scr_close(int wait)
{
    struct win *w;
    int i;

    scr_event(MB5_K_TIMER, 0);
    no_motion();
    if (wait && output) {
        key_in = key_out;
        stopped = 0;
        scr_key(1);
    }
    while (wins) {
        w = wins;
        shut(w);
        wins = w->next;
        FreeVec(w);
    }
    free_menus();
    for (i = 0; i < SCREENS; i++)
        shut_screen(i);
    if (own)
        CloseScreen(own);
    own = NULL;
    if (shared) {
        for (i = 0; i < 32; i++)
            if (changed & 1UL << i)
                SetRGB4(&shared->ViewPort, i, old_colour[i] >> 8 & 15,
                        old_colour[i] >> 4 & 15, old_colour[i] & 15);
        UnlockPubScreen(NULL, shared);
    }
    shared = NULL;
    changed = 0;
    if (font)
        CloseFont(font);
    font = NULL;
    mb5_no_collisions();
    if (KeymapBase)
        CloseLibrary(KeymapBase);
    if (GfxBase)
        CloseLibrary((struct Library *)GfxBase);
    if (IntuitionBase)
        CloseLibrary((struct Library *)IntuitionBase);
    KeymapBase = NULL;
    GfxBase = NULL;
    IntuitionBase = NULL;
    closed = NULL;
    ready = ever = happened = asks = 0;
}

/* ------------------------------------------------------------- events --- */

static void put_key(int c)
{
    int next = (key_in + 1) % KEYS;

    if (c == 3)
        stopped = 1;
    else if (next != key_out) {
        keys[key_in] = (UBYTE)c;
        key_in = next;
    }
}

static void raw_key(const struct IntuiMessage *m)
{
    struct InputEvent e;
    UBYTE text[8];
    int i, n;

    if (m->Code & IECODE_UP_PREFIX)
        return;
    switch (m->Code) {
    case 0x4C: put_key(28); return;              /* up, down, right, left */
    case 0x4D: put_key(29); return;
    case 0x4E: put_key(30); return;
    case 0x4F: put_key(31); return;
    case 0x5F: put_key(139); return;             /* Help */
    }
    if (m->Code >= 0x50 && m->Code <= 0x59) {    /* F1 to F10 */
        put_key(m->Code - 0x50 + 129);
        return;
    }
    memset(&e, 0, sizeof e);
    e.ie_Class = IECLASS_RAWKEY;
    e.ie_Code = m->Code;
    e.ie_Qualifier = m->Qualifier;
    e.ie_EventAddress = m->IAddress ? *(APTR *)m->IAddress : NULL;
    n = MapRawKey(&e, (STRPTR)text, sizeof text, NULL);
    for (i = 0; i < n; i++)
        put_key(text[i]);
}

/* ------------------------------------------------------------- timer --- */

/* One for ON TIMER, one for the objects. */
struct alarm {
    struct MsgPort     port;
    struct timerequest request;
    int                open, runs;
    struct timeval     every, next;
};
static struct alarm clock, motion;

static void send_tick(struct alarm *a)
{
    struct timeval now;

    GetSysTime(&now);
    AddTime(&a->next, &a->every);
    if (CmpTime(&a->next, &now) > 0)             /* late: leave some out */
        a->next = now;
    a->request.tr_node.io_Command = TR_ADDREQUEST;
    a->request.tr_time = a->next;
    SendIO(&a->request.tr_node);
    a->runs = 1;
}

static int ticked(struct alarm *a)
{
    if (!a->runs || !GetMsg(&a->port))
        return 0;
    send_tick(a);
    return 1;
}

static void stop_alarm(struct alarm *a)
{
    if (!a->open)
        return;
    if (a->runs) {
        AbortIO(&a->request.tr_node);
        WaitIO(&a->request.tr_node);
        SetSignal(WAKE, WAKE);                   /* WaitIO() may have taken it */
    }
    CloseDevice(&a->request.tr_node);
    a->open = a->runs = 0;
}

static void start_alarm(struct alarm *a, double seconds)
{
    stop_alarm(a);
    start_port(&a->port);
    a->request.tr_node.io_Message.mn_ReplyPort = &a->port;
    a->request.tr_node.io_Message.mn_Length = sizeof a->request;
    if (OpenDevice((CONST_STRPTR)TIMERNAME, UNIT_WAITUNTIL, &a->request.tr_node, 0))
        return;
    TimerBase = a->request.tr_node.io_Device;
    a->open = 1;
    a->every.tv_secs = (ULONG)seconds;
    a->every.tv_micro = (ULONG)((seconds - a->every.tv_secs) * 1000000);
    GetSysTime(&a->next);
    send_tick(a);
}

static void no_motion(void)
{
    stop_alarm(&motion);
}

/* Keyword 0: call scr_poll() soon. */
void scr_event(int keyword, double seconds)
{
    me = FindTask(NULL);
    if (!keyword) {
        again = 1;
        SetSignal(WAKE, WAKE);
    } else if (seconds > 0) {
        start_alarm(&clock, seconds);
    } else {
        stop_alarm(&clock);
        happened &= ~MB5_ON_TIMER;
    }
}

void scr_sleep(void)
{
    if (clock.runs && !happened &&
        (Wait(WAKE | SIGBREAKF_CTRL_C) & SIGBREAKF_CTRL_C))
        stopped = 1;
    if (me)
        SetSignal(WAKE, WAKE);
}

/* ------------------------------------------------------------- mouse --- */

static struct { WORD x, y; } seen, pressed_at, let_go;
static int   held, clicks, fresh;
static ULONG click_secs, click_micros;
static WORD  mouse[7];

static struct win *active_win(void)
{
    struct win *w;

    for (w = wins; w; w = w->next)
        if (w->w && w->w == IntuitionBase->ActiveWindow)
            return w;
    return output;
}

#ifdef CLICKLOG
#include <stdio.h>
#endif
static void button(const struct IntuiMessage *m)
{
    WORD x = m->MouseX - m->IDCMPWindow->BorderLeft;
    WORD y = m->MouseY - m->IDCMPWindow->BorderTop;

#ifdef CLICKLOG
    {
        FILE *f = fopen("click.log", "a");

        fprintf(f, "code %x at %lu.%06lu before %lu.%06lu clicks %d double %d\n", m->Code,
                m->Seconds, m->Micros, click_secs, click_micros, clicks,
                DoubleClick(click_secs, click_micros, m->Seconds, m->Micros));
        fclose(f);
    }
#endif
    if (m->Code == SELECTDOWN) {
        clicks = clicks && clicks < 3 &&
                 DoubleClick(click_secs, click_micros, m->Seconds, m->Micros)
               ? clicks + 1 : 1;
        click_secs = m->Seconds;
        click_micros = m->Micros;
        held = fresh = 1;
        pressed_at.x = x;
        pressed_at.y = y;
        happened |= MB5_ON_MOUSE;
    } else if (m->Code == SELECTUP) {
        held = 0;
        let_go.x = x;
        let_go.y = y;
    }
}

/* MOUSE(0) looks at the mouse, the others tell what it has seen then. */
static int mouse_function(long n)
{
    const struct win *w = active_win();

    if (n)
        return mouse[n];
    if (w && w->w) {
        seen.x = w->w->GZZMouseX;
        seen.y = w->w->GZZMouseY;
    }
    mouse[1] = seen.x;
    mouse[2] = seen.y;
    mouse[3] = pressed_at.x;
    mouse[4] = pressed_at.y;
    mouse[5] = held ? seen.x : let_go.x;
    mouse[6] = held ? seen.y : let_go.y;
    n = held ? -clicks : fresh ? clicks : 0;
    fresh = 0;
    return (int)n;
}

/* The joystick. STICK(0) and (1) belong to the port of the mouse. That one is in
 * use by the system, so they are always 0. */
static int joystick(int keyword, long n)
{
    static int was;
    UWORD joy = *(volatile UWORD *)0xDFF00C;     /* JOY1DAT */
    int fire = !(*(volatile UBYTE *)0xBFE001 & 0x80), now;

    if (n < 2)
        return 0;
    if (keyword == MB5_K_STRIG) {
        now = fire && (n == 3 || !was) ? -1 : 0;
        if (n == 2)
            was = fire;
        return now;
    }
    if (n == 2)
        return (joy >> 1 & 1) - (joy >> 9 & 1);
    return ((joy ^ joy >> 1) & 1) - ((joy >> 8 ^ joy >> 9) & 1);
}

/* ------------------------------------------------------------- menus --- */

#define MENUS 10
#define ITEMS 20                                 /* 0 is the title */

struct choice {
    struct MenuItem  item;
    struct IntuiText text;
    char            *name;
    int              state;
};
struct menu {
    struct Menu   menu;
    struct choice choice[ITEMS];
};

static struct menu *menus[MENUS];
static struct Menu *strip;
static int          chosen_menu, chosen_item;

static void hang_menus(int there)
{
    struct win *w;

    for (w = wins; w; w = w->next)
        if (w->w) {
            if (there && strip)
                SetMenuStrip(w->w, strip);
            else
                ClearMenuStrip(w->w);
        }
}

static void link_menus(void)
{
    struct TextAttr *attr = output ? output->w->WScreen->Font : NULL;
    struct Menu **end = &strip;
    struct MenuItem **last;
    struct choice *c;
    int i, k, left = 0, width, wide, top, high = (attr ? attr->ta_YSize : 8) + 2;

    strip = NULL;
    for (i = 0; i < MENUS; i++) {
        if (!menus[i] || !menus[i]->choice[0].name)
            continue;
        *end = &menus[i]->menu;
        end = &menus[i]->menu.NextMenu;
        last = &menus[i]->menu.FirstItem;
        top = wide = 0;
        for (k = 0; k < ITEMS; k++) {
            c = &menus[i]->choice[k];
            if (!c->name)
                continue;
            c->text.FrontPen = 0;
            c->text.BackPen = 1;
            c->text.DrawMode = JAM1;
            c->text.TopEdge = 1;
            c->text.ITextFont = attr;
            c->text.IText = (STRPTR)c->name;
            width = IntuiTextLength(&c->text) + 8;
            if (!k) {
                menus[i]->menu.LeftEdge = left;
                menus[i]->menu.Width = width;
                menus[i]->menu.Height = high;
                menus[i]->menu.Flags = c->state ? MENUENABLED : 0;
                menus[i]->menu.MenuName = (STRPTR)c->name;
                left += width + 8;
                continue;
            }
            if (width > wide)
                wide = width;
            *last = &c->item;
            last = &c->item.NextItem;
            c->item.TopEdge = top;
            c->item.Height = high;
            c->item.Flags = ITEMTEXT | HIGHCOMP | (c->state ? ITEMENABLED : 0) |
                            (c->state == 2 ? CHECKIT | CHECKED : 0);
            c->item.ItemFill = &c->text;
            top += high;
        }
        *last = NULL;
        for (k = 1; k < ITEMS; k++)
            menus[i]->choice[k].item.Width = wide;
    }
    *end = NULL;
}

static void free_menus(void)
{
    int i, k;

    hang_menus(0);
    strip = NULL;
    for (i = 0; i < MENUS; i++) {
        for (k = 0; menus[i] && k < ITEMS; k++)
            FreeVec(menus[i]->choice[k].name);
        FreeVec(menus[i]);
        menus[i] = NULL;
    }
    chosen_menu = chosen_item = 0;
}

static int menu(int word, const struct mb5_arg *a)
{
    struct choice *c;
    char *name = NULL;

    if (word == MB5_K_RESET) {
        free_menus();
        return 0;
    }
    if (a[0].n < 1 || a[0].n > MENUS || a[1].n < 0 || a[1].n >= ITEMS ||
        a[2].n < 0 || a[2].n > 2)
        return 5;
    if (!menus[a[0].n - 1])
        menus[a[0].n - 1] = AllocVec(sizeof **menus, MEMF_CLEAR);
    if (!menus[a[0].n - 1])
        return 7;
    c = &menus[a[0].n - 1]->choice[a[1].n];
    if (!a[3].type && !c->name)
        return 5;
    if (a[3].type) {
        name = AllocVec(a[3].n + 1, MEMF_ANY);
        if (!name)
            return 7;
        strcpy(name, a[3].s);
    }
    hang_menus(0);
    if (name) {
        FreeVec(c->name);
        c->name = name;
    }
    c->state = (int)a[2].n;
    link_menus();
    hang_menus(1);
    return 0;
}

static void pick(UWORD code)
{
    struct MenuItem *item;
    int i, k;

    while (strip && code != MENUNULL && (item = ItemAddress(strip, code)) != NULL) {
        for (i = 0; i < MENUS; i++)
            for (k = 1; menus[i] && k < ITEMS; k++)
                if (item == &menus[i]->choice[k].item) {
                    chosen_menu = i + 1;
                    chosen_item = k;
                    happened |= MB5_ON_MENU;
                }
        code = item->NextSelect;
    }
}

struct picture {
    struct BitMap   bitmap;
    struct RastPort rp;
    PLANEPTR        memory;
    ULONG           size;
    int             words;                       /* in a row */
};

static int new_picture(struct picture *p, long width, long height, int depth)
{
    int i;

    memset(p, 0, sizeof *p);
    p->words = (int)((width + 15) >> 4);
    p->size = (ULONG)p->words * 2 * (ULONG)height * (ULONG)depth;
    p->memory = AllocMem(p->size, MEMF_CHIP | MEMF_CLEAR);
    if (!p->memory)
        return 0;
    InitBitMap(&p->bitmap, depth, p->words * 16, height);
    for (i = 0; i < depth && i < 8; i++)
        p->bitmap.Planes[i] = p->memory + (ULONG)p->words * 2 * (ULONG)height * (ULONG)i;
    InitRastPort(&p->rp);
    p->rp.BitMap = &p->bitmap;
    return 1;
}

/* ----------------------------------------------------------- objects --- */

/* How an object looks: for each pen the dots that have it. That is slower than
 * one blit with a mask, but it works on every kind of screen. */
struct look {
    int            width, words;        /* dots on the screen, words per line */
    int            pens;
    UBYTE          pen[32];
    UWORD         *dots;                /* chip memory, one picture per pen */
    ULONG          size;
    int            order;               /* 1 is the lowest one drawn, 0 not drawn */
    WORD           x, y, w, h;          /* there, */
    struct picture under;               /* and this was there before */
};

static UWORD *dots_of(const struct look *l, const struct mb5_object *o, int pen)
{
    return l->dots + (long)pen * l->words * o->height;
}

/* The pen of the screen that looks most like colour. */
static int nearest(struct win *w, unsigned colour)
{
    struct ColorMap *map = w->w->WScreen->ViewPort.ColorMap;
    int i, best = 1, found = 1000, r, g, b, far;
    ULONG is;

    for (i = 0; i <= colours(w); i++) {
        is = GetRGB4(map, i);
        r = (int)(is >> 8 & 15) - (int)(colour >> 8 & 15);
        g = (int)(is >> 4 & 15) - (int)(colour >> 4 & 15);
        b = (int)(is & 15) - (int)(colour & 15);
        far = r * r + g * g + b * b;
        if (far < found) {
            found = far;
            best = i;
        }
    }
    return best;
}

static void free_look(struct look *l)
{
    if (!l)
        return;
    WaitBlit();
    if (l->dots)
        FreeMem(l->dots, l->size);
    if (l->under.memory)
        FreeMem(l->under.memory, l->under.size);
    FreeVec(l);
}

/* Colour number of a dot, 0 is transparent. */
static int value(const struct mb5_object *o, long at, int bit)
{
    int k, n = 0;

    for (k = 0; k < o->depth; k++)
        n |= (o->image[k * o->row * o->height + at] >> bit & 1) << k;
    return n;
}

static struct look *new_look(struct win *w, struct mb5_object *o)
{
    /* The dots of a sprite are as wide as in low resolution. */
    int wide = o->sprite && w->w->WScreen->ViewPort.Modes & HIRES ? 2 : 1;
    struct look *l = AllocVec(sizeof *l, MEMF_CLEAR);
    int number[32], n, k, next, pen, x, y, i;
    UWORD *row;

    if (!l)
        return NULL;
    l->width = o->width * wide;
    l->words = (l->width + 15) >> 4;
    for (n = 1; n < 1 << o->depth; n++) {
        if (o->sprite) {
            pen = nearest(w, o->colour[(n - 1) % 3]);
        } else {                                 /* planes as for a Bob */
            for (pen = k = next = 0; k < 8; k++)
                if (o->pick >> k & 1)
                    pen |= (n >> next++ & 1) << k;
                else
                    pen |= (int)(o->onoff & 1U << k);
            pen &= colours(w);
        }
        for (i = 0; i < l->pens && l->pen[i] != pen; i++)
            ;
        number[n] = i;
        if (i == l->pens)
            l->pen[l->pens++] = (UBYTE)pen;
    }
    l->size = (ULONG)l->words * 2 * (ULONG)o->height * (ULONG)l->pens;
    l->dots = AllocMem(l->size, MEMF_CHIP | MEMF_CLEAR);
    if (!l->dots || !new_picture(&l->under, l->width, o->height, planes(w))) {
        free_look(l);
        return NULL;
    }
    for (y = 0; y < o->height; y++)
        for (x = 0; x < l->width; x++) {
            n = value(o, y * o->row + x / wide / 8, 7 - x / wide % 8);
            if (!n)
                continue;
            row = dots_of(l, o, number[n]) + (long)y * l->words;
            row[x >> 4] |= (UWORD)(0x8000 >> (x & 15));
        }
    o->picture = l;
    return l;
}

/* Puts back what was under the objects, the last one drawn first. */
static void hide(struct win *w)
{
    struct mb5_object *o;
    struct look *l;

    for (; w->drawn; w->drawn--)
        for (o = w->objects.first; o; o = o->next) {
            l = o->picture;
            if (!l || l->order != w->drawn)
                continue;
            BltBitMapRastPort(&l->under.bitmap, 0, 0, w->w->RPort, l->x, l->y,
                              l->w, l->h, 0xC0);
            l->order = 0;
        }
}

static void draw_object(struct win *w, struct mb5_object *o)
{
    const struct mb5_objects *all = &w->objects;
    struct RastPort *rp = w->w->RPort;
    struct look *l = o->picture ? o->picture : new_look(w, o);
    long x = mb5_dots(o->x), y = mb5_dots(o->y);
    long left = x, top = y, right, bottom, in;
    int i;

    if (!l)
        return;
    right = x + l->width - 1;
    bottom = y + o->height - 1;
    left = left < all->left ? all->left : left;
    top = top < all->top ? all->top : top;
    right = right > all->right ? all->right : right;
    bottom = bottom > all->bottom ? all->bottom : bottom;
    if (right >= w->w->GZZWidth)
        right = w->w->GZZWidth - 1;
    if (bottom >= w->w->GZZHeight)
        bottom = w->w->GZZHeight - 1;
    if (left > right || top > bottom)
        return;
    l->x = (WORD)left;
    l->y = (WORD)top;
    l->w = (WORD)(right - left + 1);
    l->h = (WORD)(bottom - top + 1);
    ClipBlit(rp, left, top, &l->under.rp, 0, 0, l->w, l->h, 0xC0);
    l->order = ++w->drawn;
    in = left - x;
    for (i = 0; i < l->pens; i++) {
        SetAPen(rp, l->pen[i]);
        BltTemplate((PLANEPTR)(dots_of(l, o, i) + (top - y) * l->words + (in >> 4)),
                    in & 15, l->words * 2, rp, left, top, l->w, l->h);
    }
}

/* All again. What the program has drawn over them is lost, as in the original. */
static void show(struct win *w)
{
    struct RastPort *rp = w->w->RPort;
    struct mb5_object *o, *next;
    int pen = rp->FgPen, mode = rp->DrawMode, lowest = -32768, above;

    hide(w);
    SetDrMd(rp, JAM1);
    for (;;) {
        above = 32768;
        for (o = w->objects.first; o; o = o->next)
            if (o->on && o->priority >= lowest && o->priority < above)
                above = o->priority;
        if (above > 32767)
            break;
        for (o = w->objects.first; o; o = next) {
            next = o->next;
            if (o->on && o->priority == above)
                draw_object(w, o);
        }
        lowest = above + 1;
    }
    SetDrMd(rp, mode);
    SetAPen(rp, pen);
    w->dirty = 0;
}

static void move_objects(void)
{
    struct mb5_object *o;
    struct win *w;
    int any = 0, moving;

    for (w = wins; w; w = w->next) {
        if (!w->w)
            continue;
        for (moving = 0, o = w->objects.first; o; o = o->next) {
            any |= o->on;
            moving |= o->on && o->started;
        }
        if (moving && mb5_object_step(&w->objects)) {
            happened |= MB5_ON_COLLISION;
            noticed = 1;
        }
        if (moving || w->dirty)
            show(w);
    }
    if (!any)
        no_motion();
}

static void no_objects(struct win *w)
{
    struct mb5_object *o;

    hide(w);
    while ((o = w->objects.first) != NULL) {
        free_look(o->picture);
        mb5_object_close(&w->objects, o);
    }
}

static int object_shape(struct win *w, const struct mb5_arg *a)
{
    struct mb5_object *old = mb5_object_find(&w->objects, a[0].n);
    const struct mb5_object *other = NULL;
    struct look *look;
    int error;

    if (!w->objects.first) {                     /* does not follow the size later */
        w->objects.window = w->id;
        w->objects.left = w->objects.top = 0;
        w->objects.right = w->w->GZZWidth - 1;
        w->objects.bottom = w->w->GZZHeight - 1;
    }
    if (a[1].type != '$')
        other = mb5_object_find(&w->objects, a[1].n);
    if (old)
        hide(w);
    look = old ? old->picture : NULL;
    error = mb5_object_shape(&w->objects, a[0].n, a[1].type == '$' ? a[1].s : NULL,
                             a[1].n, other);
    if (!error)
        free_look(look);
    w->dirty = 1;
    return error;
}

/* OBJECT.ON and the others that take any number of objects, or none for all. */
static int object_switch(struct win *w, int keyword, const struct mb5_arg *a, int count)
{
    struct mb5_object *o, *next, *one = count ? mb5_object_find(&w->objects, a[0].n) : NULL;

    if (count && !one)
        return 5;
    if (keyword == MB5_K_OBJECT_CLOSE)
        hide(w);
    for (o = w->objects.first; o; o = next) {
        next = o->next;
        if (one && o != one)
            continue;
        switch (keyword) {
        case MB5_K_OBJECT_ON:
            o->on = 1;
            break;
        case MB5_K_OBJECT_OFF:
            o->on = 0;
            break;
        case MB5_K_OBJECT_START:
            o->started = 1;
            break;
        case MB5_K_OBJECT_STOP:
            o->started = 0;
            break;
        default:
            free_look(o->picture);
            mb5_object_close(&w->objects, o);
        }
    }
    w->dirty = 1;
    return 0;
}

static int object(struct win *w, int keyword, struct mb5_arg *a, int count)
{
    struct mb5_objects *all = &w->objects;
    struct mb5_object *o;
    long *at;

    if (keyword == MB5_K_OBJECT_CLIP) {
        if (a[2].n < a[0].n || a[3].n < a[1].n)
            return 5;
        all->left = a[0].n;
        all->top = a[1].n;
        all->right = a[2].n;
        all->bottom = a[3].n;
        w->dirty = 1;
        return 0;
    }
    if (keyword == MB5_K_OBJECT_SHAPE)
        return object_shape(w, a);
    if (keyword == MB5_K_OBJECT_ON || keyword == MB5_K_OBJECT_OFF ||
        keyword == MB5_K_OBJECT_START || keyword == MB5_K_OBJECT_STOP ||
        keyword == MB5_K_OBJECT_CLOSE)
        return object_switch(w, keyword, a, count);
    o = mb5_object_find(all, a[0].n);
    if (!o)
        return 5;
    switch (keyword) {
    case MB5_K_OBJECT_X: case MB5_K_OBJECT_Y:
        at = keyword == MB5_K_OBJECT_X ? &o->x : &o->y;
        if (count == 1)
            a[0].n = mb5_dots(*at);
        else
            *at = a[1].n * 10;
        break;
    case MB5_K_OBJECT_VX: case MB5_K_OBJECT_VY: case MB5_K_OBJECT_AX: case MB5_K_OBJECT_AY:
        at = keyword == MB5_K_OBJECT_VX ? &o->vx : keyword == MB5_K_OBJECT_VY ? &o->vy
           : keyword == MB5_K_OBJECT_AX ? &o->ax : &o->ay;
        if (count == 1)
            a[0].n = *at;
        else
            *at = a[1].n;
        return 0;
    case MB5_K_OBJECT_HIT:
        if (a[1].type)
            o->me = (unsigned)a[1].n & 0xFFFF;
        if (a[2].type)
            o->hit = (unsigned)a[2].n & 0xFFFF;
        return 0;
    case MB5_K_OBJECT_PRIORITY:
        o->priority = (int)a[1].n;
        break;
    case MB5_K_OBJECT_PLANES:
        if (a[1].type)
            o->pick = (unsigned)a[1].n;
        if (a[2].type)
            o->onoff = (unsigned)a[2].n;
        hide(w);
        free_look(o->picture);
        o->picture = NULL;
        break;
    default:
        return -1;
    }
    if (count > 1)
        w->dirty = 1;
    return 0;
}

static int is_object(int keyword)
{
    return keyword >= MB5_K_OBJECT_AX && keyword <= MB5_K_OBJECT_Y;
}

/* After OBJECT.ON or something drawn over an object. */
static void touched(struct win *w)
{
    if (!motion.runs && w && w->objects.first)
        start_alarm(&motion, 0.1);
}

/* -------------------------------------------------------- all events --- */

static void look_after(void)
{
    struct IntuiMessage *m, copy;
    APTR dead;                                   /* for dead keys */
    struct win *w;

    SetSignal(0, WAKE);
    if (ticked(&clock)) {
        happened |= MB5_ON_TIMER;
        noticed = 1;
    }
    if (ticked(&motion))
        move_objects();
    if (ready <= 0)
        return;
    while ((m = (struct IntuiMessage *)GetMsg(&port)) != NULL) {
        copy = *m;
        if (copy.Class == IDCMP_RAWKEY && copy.IAddress) {
            dead = *(APTR *)copy.IAddress;
            copy.IAddress = &dead;
        }
        ReplyMsg(&m->ExecMessage);
        noticed = 1;
        switch (copy.Class) {
        case IDCMP_MOUSEBUTTONS:
            button(&copy);
            break;
        case IDCMP_MENUPICK:
            pick(copy.Code);
            break;
        case IDCMP_RAWKEY:
            raw_key(&copy);
            break;
        case IDCMP_CLOSEWINDOW:
            for (w = wins; w; w = w->next)
                if (w->w == copy.IDCMPWindow)
                    shut(w);
            /* Nothing left to look at. But a program that asks for WINDOW(7)
             * wants to end by itself. */
            for (w = wins; w && !w->w; w = w->next)
                ;
            if (!w && !asks)
                stopped = 1;
            break;
        }
    }
}

int scr_poll(void)
{
    int was;

    again = 0;
    if (me && (me->tc_SigRecvd & WAKE))
        look_after();
    was = happened | (stopped ? MB5_ON_BREAK : 0);
    stopped = happened = 0;
    return was;
}

/* What was seen on the way is for scr_poll(); compiled programs only call that
 * if there is the signal. */
static void keep(void)
{
    if (happened || stopped)
        SetSignal(WAKE, WAKE);
}

int scr_key(int wait)
{
    int c = -1;

    while (output) {
        if (me->tc_SigRecvd & WAKE)
            look_after();
        if (key_in != key_out) {
            c = keys[key_out];
            key_out = (key_out + 1) % KEYS;
            break;
        }
        if (!wait || stopped)
            break;
        if (Wait(WAKE | SIGBREAKF_CTRL_C) & SIGBREAKF_CTRL_C)
            stopped = 1;
        else
            SetSignal(WAKE, WAKE);
    }
    keep();
    return c;
}

/* ------------------------------------------------------------ windows --- */

static ULONG depth_of_screen(const struct Screen *s)
{
    return GfxBase->LibNode.lib_Version >= 39
         ? GetBitMapAttr(s->RastPort.BitMap, BMA_DEPTH) : s->RastPort.BitMap->Depth;
}

/* On the Workbench a program only gets the four colours it had in AmigaBASIC,
 * however many there are: its arrays for GET are not made for more. */
static int planes(const struct win *w)
{
    ULONG depth = depth_of_screen(w->w->WScreen);

    return !w->screen && depth > 2 ? 2 : (int)depth;
}

static int colours(const struct win *w) { return (1 << planes(w)) - 1; }

static struct Screen *new_screen(long width, long height, long depth, ULONG mode)
{
    /* those of Workbench 1.3, measured */
    static const UWORD colour[] = {0x05A, 0xFFF, 0x002, 0xF80, 0x00F, 0xF0F, 0x0FF, 0xFFF};
    static struct TextAttr topaz = {(STRPTR)"topaz.font", 8, FS_NORMAL, FPF_ROMFONT};
    struct Screen *s = OpenScreenTags(NULL,
        SA_Width, width, SA_Height, height, SA_Depth, depth, SA_DisplayID, mode,
        SA_Type, CUSTOMSCREEN, SA_Font, (ULONG)&topaz,
        SA_DetailPen, 0, SA_BlockPen, 1,
        SA_Title, (ULONG)(scr_title ? scr_title : "BASIC"),
        TAG_DONE);
    int i;

    for (i = 0; s && i < 8 && i < 1 << depth; i++)
        SetRGB4(&s->ViewPort, i, colour[i] >> 8, colour[i] >> 4 & 15, colour[i] & 15);
    return s;
}

/* The Workbench. With more than 256 colours it has no colour numbers any more:
 * POINT, GET and PUT cannot work there, so the program gets a screen like the
 * Workbench of AmigaBASIC. */
static struct Screen *first_screen(void)
{
    if (!shared)
        shared = LockPubScreen(NULL);
    if (shared && !own && depth_of_screen(shared) > 8)
        own = new_screen(640, GfxBase->DisplayFlags & PAL ? 256 : 200, 2, HIRES_KEY);
    return own ? own : shared;
}

static struct Screen *screen_of(int number)
{
    return number ? screens[number - 1] : first_screen();
}

/* Opens w again. Returns an error number. */
static int open_window(struct win *w, int type, int number, const char *title)
{
    struct Screen *s = screen_of(number);
    int sized = type & 1, right = sized ? 18 : 4, width, height;
    struct RastPort *rp;
    ULONG flags = WFLG_GIMMEZEROZERO | WFLG_ACTIVATE | (type & 15) |
                  (sized ? WFLG_SIZEBRIGHT : 0);

    if (!s)
        return number ? 5 : 7;
    if (title) {
        w->title = AllocVec(strlen(title) + 1, MEMF_ANY);
        if (!w->title)
            return 7;
        strcpy(w->title, title);
    }
    width = w->width;
    height = w->height;
    if (!w->placed) {
        /* 640 x 200 on the Workbench, or the whole screen */
        w->x = w->y = 0;
        width = (number || s->Width < 640 ? s->Width : 640) - 4 -
                (sized && s->Width < 640 ? 13 : right);
        height = (number || s->Height < 200 ? s->Height : 200) - 2 - s->BarHeight - 1;
        if (!number && s->Height >= 187 + 2 + s->BarHeight + 1)
            height = 187;                        /* with a larger font, too */
    }
    /* The old system has a bitmap of 640 x 200 behind a window of type 16. GET and
     * PAINT do not work in such a window with Picasso96 (graphics.library 47.10),
     * so it is a normal one here with the same limits. */
    w->w = OpenWindowTags(NULL,
        WA_Left, w->x, WA_Top, w->y,
        WA_InnerWidth, width, WA_InnerHeight, height,
        WA_AutoAdjust, TRUE,
        WA_Title, (ULONG)w->title,
        number ? WA_CustomScreen : WA_PubScreen, (ULONG)s,
        WA_Flags, flags | WFLG_SMART_REFRESH,
        WA_NoCareRefresh, TRUE,
        WA_MinWidth, 100, WA_MinHeight, 40,
        WA_MaxWidth, type & 16 ? 640 : 1000,
        WA_MaxHeight, type & 16 ? 200 : 400,
        TAG_DONE);
    if (!w->w) {
        FreeVec(w->title);
        w->title = NULL;
        return 7;
    }
    w->w->UserPort = &port;
    ModifyIDCMP(w->w, IDCMP);
    w->placed = 1;
    w->screen = number;
    w->last_x = w->last_y = 0;
    w->front = 1;
    w->back = 0;
    w->points = 0;
    rp = w->w->RPort;
    SetFont(rp, font);
    SetWrMsk(rp, colours(w));
    SetAPen(rp, 1);
    SetBPen(rp, 0);
    SetDrMd(rp, JAM2);
    Move(rp, 0, font->tf_Baseline);
    output = w;
    ever = 1;
    if (strip)
        SetMenuStrip(w->w, strip);
    return 0;
}

static struct win *new_win(int id)
{
    struct win *w = AllocVec(sizeof *w, MEMF_CLEAR | MEMF_PUBLIC);

    if (w) {
        w->id = id;
        w->next = wins;
        wins = w;
    }
    return w;
}

/* The first window, if the program has never had one. */
static int need_window(void)
{
    struct win *w;

    if (ever)
        return 0;
    if (!prepare())
        return -1;
    w = find(1);
    if (!w)
        w = new_win(1);
    return w && !open_window(w, 31, 0, scr_title ? scr_title : "BASIC") ? 0 : -1;
}

static int window(int word, const struct mb5_arg *a)
{
    struct win *w = find((int)a[0].n);
    int type = a[6].type ? (int)a[6].n : 31, right = type & 1 ? 18 : 4;
    int number = a[7].type && a[7].n != -1 ? (int)a[7].n : 0, placed, fits;
    long place[4];
    struct Screen *s;

    if (word == MB5_K_OUTPUT) {
        if (!w)
            return 5;
        /* A closed one is allowed: the demo of the Extras disk does that and
         * looks at WINDOW(7) then. */
        output = w->w ? w : NULL;
        closed = w;
        return 0;
    }
    if (word == MB5_K_CLOSE) {
        if (w)
            shut(w);
        return 0;
    }
    if (word >= 0)
        return -1;
    if (a[0].n < 1)
        return 5;
    if (w && w->w && !a[1].type && !a[2].type && !a[6].type && !a[7].type) {
        output = w;
        WindowToFront(w->w);
        ActivateWindow(w->w);
        return 0;
    }
    if (type < 0 || type > 31 || number < 0 || number > SCREENS)
        return 5;
    s = screen_of(number);
    if (!s)
        return number ? 5 : 7;
    if (!w)
        w = new_win((int)a[0].n);
    if (!w)
        return 7;
    place[0] = a[2].type ? a[2].n : w->w ? w->w->LeftEdge : w->x;
    place[1] = a[2].type ? a[3].n : w->w ? w->w->TopEdge : w->y;
    place[2] = a[2].type ? a[4].n - a[2].n + 1 : w->w ? w->w->GZZWidth : w->width;
    place[3] = a[2].type ? a[5].n - a[3].n + 1 : w->w ? w->w->GZZHeight : w->height;
    placed = a[2].type || (w->placed && number == w->screen);
    /* the same borders as on the old system, whatever the fonts are now */
    fits = !placed || (place[0] >= 0 && place[1] >= 0 && place[2] > 0 && place[3] > 0 &&
                       place[0] + place[2] + 4 + right <= s->Width &&
                       place[1] + place[3] + 11 + 2 <= s->Height);
    if (!fits && w->w)
        return 5;
    shut(w);
    w->placed = placed;                          /* kept even if it does not fit: */
    w->screen = number;                          /* measured */
    w->x = (WORD)place[0];
    w->y = (WORD)place[1];
    w->width = (WORD)place[2];
    w->height = (WORD)place[3];
    if (!fits)
        return 5;
    return open_window(w, type, number, a[1].type ? a[1].s : NULL);
}

static int screen(int word, const struct mb5_arg *a)
{
    static const ULONG modes[] = {LORES_KEY, HIRES_KEY, LORESLACE_KEY, HIRESLACE_KEY};
    int id = (int)a[0].n - 1;

    if (id < 0 || id >= SCREENS)
        return 5;
    if (word == MB5_K_CLOSE) {
        shut_screen(id);
        return 0;
    }
    if (word >= 0) {
        if (!screens[id])
            return 5;
        if (word == MB5_K_FORWARD)
            ScreenToFront(screens[id]);
        else
            ScreenToBack(screens[id]);
        return 0;
    }
    if (a[3].n < 1 || a[3].n > 5 || a[4].n < 1 || a[4].n > 4)
        return 5;
    if (a[1].n < 1 || a[2].n < 1)
        return 14;                               /* measured */
    shut_screen(id);
    screens[id] = new_screen(a[1].n, a[2].n, a[3].n, modes[a[4].n - 1]);
    return screens[id] ? 0 : 7;
}

static int palette(const struct mb5_arg *a)
{
    struct Screen *s = output->w->WScreen;
    int i, part[3], n = (int)a[0].n;

    if (n < 0 || n > 31)
        return 5;
    for (i = 0; i < 3; i++) {
        if (a[i + 1].d < 0 || a[i + 1].d > 1)
            return 5;
        part[i] = (int)(a[i + 1].d * 15 + 0.5);
    }
    if (s == shared && !(changed & 1UL << n)) {
        old_colour[n] = (UWORD)GetRGB4(s->ViewPort.ColorMap, n);
        changed |= 1UL << n;
    }
    SetRGB4(&s->ViewPort, n, part[0], part[1], part[2]);
    return 0;
}

/* ------------------------------------------------------------ drawing --- */

static int inside(long x, long y)
{
    return x >= 0 && y >= 0 && x < output->w->GZZWidth && y < output->w->GZZHeight;
}

static void plot(void *ctx, long x, long y)
{
    if (inside(x, y))
        WritePixel(ctx, x, y);
}

static void side(void *ctx, long x1, long y1, long x2, long y2)
{
    Move(ctx, x2, y2);                           /* from the edge, measured */
    Draw(ctx, x1, y1);
}

static void order(long *a, long *b)
{
    long c = *a;

    if (c > *b) {
        *a = *b;
        *b = c;
    }
}

/* Memory the blitter needs to fill something in this window. */
static int fill_memory(struct win *w, ULONG least)
{
    ULONG size = RASSIZE((ULONG)w->w->GZZWidth + 16, (ULONG)w->w->GZZHeight + 1);

    if (size < least)
        size = least;

    if (w->raster && w->raster_size >= size)
        return 1;
    if (w->raster) {
        WaitBlit();
        FreeMem(w->raster, w->raster_size);
    }
    w->raster = AllocMem(size, MEMF_CHIP);
    w->raster_size = size;
    w->w->RPort->TmpRas = w->raster ? InitTmpRas(&w->tmpras, w->raster, size) : NULL;
    return w->raster != NULL;
}

static int box(struct RastPort *rp, long x1, long y1, long x2, long y2)
{
    order(&x1, &x2);
    order(&y1, &y2);
    if (x1 < 0)
        x1 = 0;
    if (y1 < 0)
        y1 = 0;
    if (x2 >= output->w->GZZWidth)
        x2 = output->w->GZZWidth - 1;
    if (y2 >= output->w->GZZHeight)
        y2 = output->w->GZZHeight - 1;
    if (x1 <= x2 && y1 <= y2)
        RectFill(rp, x1, y1, x2, y2);
    return 0;
}

/* Each side begins the line pattern at twice the length drawn before: found out
 * with boxes.bas in the original. */
static void frame(struct RastPort *rp, long x1, long y1, long x2, long y2)
{
    UWORD line = rp->LinePtrn;
    int i, turn;
    long start[4];

    order(&x1, &x2);
    order(&y1, &y2);
    start[0] = 0;
    start[1] = x2 - x1;
    start[2] = start[1] + y2 - y1;
    start[3] = start[2] + x2 - x1;
    for (i = 0; i < 4; i++) {
        turn = (int)(2 * start[i] & 15);
        SetDrPt(rp, (UWORD)((ULONG)line << turn | line >> ((16 - turn) & 31)));
        Move(rp, i == 0 || i == 3 ? x1 : x2, i < 2 ? y1 : y2);
        Draw(rp, i < 2 ? x2 : x1, i == 0 || i == 3 ? y1 : y2);
    }
    SetDrPt(rp, line);
}

static int circle(struct RastPort *rp, const struct mb5_arg *a, long x, long y)
{
    struct mb5_circle c;

    c.x = x;
    c.y = y;
    c.radius = a[2].n;
    c.arc = a[4].type || a[5].type;
    c.start = a[4].type ? a[4].d : 0;
    c.end = a[5].type ? a[5].d : 6.283185;
    c.aspect = a[6].type ? a[6].d : 0.44;
    c.plot = plot;
    c.line = side;
    c.ctx = rp;
    return mb5_circle(&c);
}

/* A bitmap in chip memory. */
/* graphics.library 47.10 with Picasso96 draws nothing if a shape is filled with a
 * pattern in a window. Without a layer it works: fill a copy and put that back.
 * left and top are added to all coordinates, both keep the pattern in place. */
static int copy_out(struct win *w, struct picture *p, int left, int top)
{
    struct RastPort *rp = w->w->RPort;
    long width = w->w->GZZWidth, height = w->w->GZZHeight;
    long need = RASSIZE((ULONG)width + 2 * left + 16, (ULONG)height + 2 * top + 1);

    if (!fill_memory(w, need) ||
        !new_picture(p, width + 2 * left, height + 2 * top, planes(w)))
        return 0;
    ClipBlit(rp, 0, 0, &p->rp, left, top, width, height, 0xC0);
    WaitBlit();
    SetAPen(&p->rp, rp->FgPen);
    SetBPen(&p->rp, rp->BgPen);
    SetDrMd(&p->rp, rp->DrawMode);
    SetAfPt(&p->rp, rp->AreaPtrn, rp->AreaPtSz);
    p->rp.AOlPen = rp->AOlPen;
    p->rp.TmpRas = &w->tmpras;
    return 1;
}

static void copy_back(struct win *w, struct picture *p, int left, int top)
{
    WaitBlit();
    BltBitMapRastPort(&p->bitmap, left, top, w->w->RPort, 0, 0, w->w->GZZWidth,
                      w->w->GZZHeight, 0xC0);
    WaitBlit();
    FreeMem(p->memory, p->size);
}

static int paint(struct win *w, const struct mb5_arg *a, long x, long y)
{
    struct RastPort *rp = w->w->RPort;
    struct picture p;

    if (!inside(x, y))
        return 0;
    rp->AOlPen = (UBYTE)(a[3].type ? a[3].n : a[2].type ? a[2].n : w->front);
    if (!rp->AreaPtrn) {
        if (!fill_memory(w, 0))
            return 7;
        Flood(rp, 0, x, y);
        return 0;
    }
    if (!copy_out(w, &p, 0, 0))
        return 7;
    Flood(&p.rp, 0, x, y);
    copy_back(w, &p, 0, 0);
    return 0;
}

/* Cuts off what is beyond one border: axis 0 or 1, above or below limit. */
static int clip(WORD (*from)[2], int n, WORD (*to)[2], int axis, long limit, int above)
{
    int i, k = 0, in, was;
    const WORD *a, *b;

    for (i = 0; i < n; i++) {
        a = from[i ? i - 1 : n - 1];
        b = from[i];
        was = above ? a[axis] <= limit : a[axis] >= limit;
        in = above ? b[axis] <= limit : b[axis] >= limit;
        if (was != in) {
            to[k][axis] = (WORD)limit;
            to[k++][!axis] = (WORD)(a[!axis] + ((double)b[!axis] - a[!axis]) *
                                    (limit - a[axis]) / ((double)b[axis] - a[axis]));
        }
        if (in) {
            to[k][0] = b[0];
            to[k++][1] = b[1];
        }
    }
    return k;
}

static int fill_area(struct win *w, int invert)
{
    enum { MOST = POINTS * 8 };                  /* with new corners, and to spare */
    static WORD corner[2][MOST][2];
    static UWORD buffer[(MOST + 2) * 5 / 2 + 1];
    struct RastPort *rp = w->w->RPort, *to = rp;
    struct AreaInfo info;
    struct picture p;
    WORD (*c)[2] = w->point;
    int i, n = w->points, left = 0, top = 0;

    w->points = 0;
    if (!n)
        return 0;
    if (invert)
        SetDrMd(rp, COMPLEMENT);
    if (rp->AreaPtrn) {
        for (i = 0; i < n && inside(c[i][0], c[i][1]); i++)
            ;
        if (i < n) {                             /* nobody clips in the copy */
            left = 16;
            top = rp->AreaPtSz > 4 ? 1 << rp->AreaPtSz : 16;
            n = clip(c, n, corner[0], 0, -8, 0);
            n = clip(corner[0], n, corner[1], 0, w->w->GZZWidth + 7, 1);
            n = clip(corner[1], n, corner[0], 1, -8, 0);
            n = clip(corner[0], n, corner[1], 1, w->w->GZZHeight + 7, 1);
            c = corner[1];
        }
        if (n && !copy_out(w, &p, left, top)) {
            SetDrMd(rp, JAM2);
            return 7;
        }
        to = &p.rp;
    } else if (!fill_memory(w, 0)) {
        SetDrMd(rp, JAM2);
        return 7;
    }
    if (n) {
        memset(buffer, 0, sizeof buffer);
        InitArea(&info, buffer, MOST + 2);
        to->AreaInfo = &info;
        AreaMove(to, c[0][0] + left, c[0][1] + top);
        for (i = 1; i < n; i++)
            AreaDraw(to, c[i][0] + left, c[i][1] + top);
        AreaEnd(to);
        WaitBlit();
        to->AreaInfo = NULL;
        if (to != rp)
            copy_back(w, &p, left, top);
    }
    SetDrMd(rp, JAM2);
    return 0;
}

static int pattern(struct win *w, const struct mb5_arg *a, int word)
{
    struct RastPort *rp = w->w->RPort;
    long words = a[1].n / 2;
    int power = 0;
    UWORD *p;

    if (a[1].type) {
        while (1L << power < words)
            power++;
        if (words < 2 || 1L << power != words || power > 8)
            return 5;
        p = AllocMem(words * 2, MEMF_CHIP);
        if (!p)
            return 7;
        memcpy(p, a[1].p, words * 2);
        WaitBlit();
        SetAfPt(rp, p, power);
        if (w->pattern)
            FreeMem(w->pattern, w->pattern_size);
        w->pattern = p;
        w->pattern_size = words * 2;
    }
    if (a[0].type)
        SetDrPt(rp, (UWORD)a[0].n);
    if (word == MB5_K_RESTORE) {                 /* ACE */
        SetDrPt(rp, 0xFFFF);
        SetAfPt(rp, NULL, 0);
    }
    return 0;
}

/* ------------------------------------------------------- GET and PUT --- */

/* The bits behind the right edge of the picture stay as they are in the array:
 * so does AmigaBASIC. */
static int get(struct win *w, const struct mb5_arg *a, long x1, long y1, long x2, long y2)
{
    long width, height, left = 0, top = 0, i, n;
    int depth = planes(w), k;
    struct picture p;
    const UWORD *from;
    UWORD *to = a[4].p, mask;

    order(&x1, &x2);
    order(&y1, &y2);
    width = x2 - x1 + 1;
    height = y2 - y1 + 1;
    if (!a[4].type || 6 + ((width + 15) >> 4) * 2 * height * depth > a[4].n)
        return 5;
    if (!new_picture(&p, width, height, depth))
        return 7;
    to[0] = (UWORD)width;
    to[1] = (UWORD)height;
    to[2] = (UWORD)depth;
    to += 3;
    if (x1 < 0) {
        left = -x1;
        x1 = 0;
    }
    if (y1 < 0) {
        top = -y1;
        y1 = 0;
    }
    if (x2 >= w->w->GZZWidth)
        x2 = w->w->GZZWidth - 1;
    if (y2 >= w->w->GZZHeight)
        y2 = w->w->GZZHeight - 1;
    if (x1 <= x2 && y1 <= y2) {
        ClipBlit(w->w->RPort, x1, y1, &p.rp, left, top, x2 - x1 + 1, y2 - y1 + 1, 0xC0);
        WaitBlit();
    }
    mask = (UWORD)(0xFFFF << (-width & 15));
    from = (const UWORD *)p.memory;
    for (n = height * depth; n > 0; n--) {
        for (k = 1; k < p.words; k++)
            *to++ = *from++;
        i = *from++;
        *to = (UWORD)((i & mask) | (*to & ~mask));
        to++;
    }
    FreeMem(p.memory, p.size);
    return 0;
}

static int put(struct win *w, const struct mb5_arg *a, long x, long y, int word)
{
    const UWORD *from = a[2].p;
    struct picture p;
    long width, height, depth, size;
    ULONG minterm = word == MB5_K_PSET ? 0xC0 : word == MB5_K_PRESET ? 0x30
                  : word == MB5_K_AND ? 0x80 : word == MB5_K_OR ? 0xE0 : 0x60;

    if (!a[2].type || a[2].n < 6)
        return 5;
    width = from[0];
    height = from[1];
    depth = from[2];
    if (!width || !height || !depth)
        return 0;                                /* measured */
    size = ((width + 15) >> 4) * 2 * height;
    if (width > 32767 || height > 32767 || depth > 8 || size > (a[2].n - 6) / depth)
        return 5;
    if (!new_picture(&p, width, height, (int)depth))
        return 7;
    memcpy(p.memory, from + 3, p.size);
    BltBitMapRastPort(&p.bitmap, 0, 0, w->w->RPort, x, y, width, height, minterm);
    WaitBlit();
    FreeMem(p.memory, p.size);
    return 0;
}

static int scroll(struct win *w, const struct mb5_arg *a)
{
    long x1 = a[0].n, y1 = a[1].n, x2 = a[2].n, y2 = a[3].n, dx = a[4].n, dy = a[5].n;

    order(&x1, &x2);
    order(&y1, &y2);
    if (x1 < 0)
        x1 = 0;
    if (y1 < 0)
        y1 = 0;
    if (x2 >= w->w->GZZWidth)
        x2 = w->w->GZZWidth - 1;
    if (y2 >= w->w->GZZHeight)
        y2 = w->w->GZZHeight - 1;
    /* farther than the area is wide: the original does nothing */
    if (x1 > x2 || y1 > y2 || dx > x2 - x1 || -dx > x2 - x1 || dy > y2 - y1 ||
        -dy > y2 - y1)
        return 0;
    ScrollRaster(w->w->RPort, -dx, -dy, x1, y1, x2, y2);
    return 0;
}

static int function(int keyword, struct mb5_arg *a)
{
    struct win *w = output, *k;
    long n = a[0].n;

    if (keyword == MB5_K_POINT) {
        a[0].n = w && inside(a[0].n, a[1].n)
               ? (long)ReadPixel(w->w->RPort, a[0].n, a[1].n) & colours(w) : -1;
        return 0;
    }
    if (keyword == MB5_K_MOUSE || keyword == MB5_K_MENU) {
        if (n < 0 || n > (keyword == MB5_K_MOUSE ? 6 : 1))
            return 5;
        a[0].n = keyword == MB5_K_MOUSE ? mouse_function(n) : n ? chosen_item : chosen_menu;
        if (keyword == MB5_K_MENU && !n)
            chosen_menu = 0;
        return 0;
    }
    if (n < 0 || n > 8)
        return 5;
    asks |= n == 7;
    a[0].n = 0;
    if (n == 0) {
        for (k = wins; k; k = k->next)
            if (k->w && k->w == IntuitionBase->ActiveWindow)
                a[0].n = k->id;
    } else if (w) {
        a[0].n = n == 1 ? w->id : n == 2 ? w->w->GZZWidth : n == 3 ? w->w->GZZHeight
               : n == 4 ? w->w->RPort->cp_x : n == 5 ? w->w->RPort->cp_y
               : n == 6 ? colours(w) : n == 7 ? (long)w->w : (long)w->w->RPort;
    } else if (n <= 3 && (k = closed ? closed : find(1)) != NULL) {
        /* all closed: window 1 (measured) */
        a[0].n = n == 1 ? k->id : n == 2 ? k->width : k->height;
    }
    return 0;
}

int scr_graphic(int keyword, int form, struct mb5_arg *a, int count)
{
    static const struct { short keyword, place; } coloured[] = {
        {MB5_K_PSET, 2}, {MB5_K_PRESET, 2}, {MB5_K_LINE, 4}, {MB5_K_CIRCLE, 3},
        {MB5_K_PAINT, 2}, {MB5_K_PAINT, 3}
    };
    int word = MB5_WORD(form), error = 0, colour, max;
    long x = a[0].n, y = a[1].n, x2 = a[2].n, y2 = a[3].n;
    struct RastPort *rp;
    WORD text_x, text_y;
    struct win *w;
    unsigned i;

    if (ready > 0 && (me->tc_SigRecvd & WAKE)) {
        look_after();
        keep();
    }
    if (keyword == MB5_K_STICK || keyword == MB5_K_STRIG) {
        if (a[0].n < 0 || a[0].n > 3)
            return 5;
        a[0].n = joystick(keyword, a[0].n);
        return 0;
    }
    if (keyword == MB5_K_ERROR) {                /* measured: window 1 is next */
        w = find(1);
        if (w && w->w)
            output = w;
        return 0;
    }
    if (keyword == MB5_K_SCREEN)
        return prepare() ? screen(word, a) : -1;
    if (keyword == MB5_K_WINDOW && !form && count == 1 && !need_window())
        return function(keyword, a);
    if (keyword == MB5_K_WINDOW)                 /* ACE: it need not be the first */
        return prepare() ? window(word, a) : -1;
    if (need_window())
        return -1;
    if (!keyword)
        return 0;
    if (keyword == MB5_K_POINT || keyword == MB5_K_MOUSE ||
        (keyword == MB5_K_MENU && count == 1))
        return function(keyword, a);
    if (keyword == MB5_K_MENU)
        return menu(word, a);
    if (keyword == MB5_K_COLLISION) {
        a[0].n = mb5_collision(a[0].n);
        return 0;
    }
    w = output;
    if (!w) {                                    /* its objects are gone, too */
        if (is_object(keyword))
            return count && keyword != MB5_K_OBJECT_CLIP ? 5 : 0;
        return 0;
    }
    if (is_object(keyword)) {
        error = object(w, keyword, a, count);
        if (w->dirty)
            touched(w);
        return error;
    }
    if (w->objects.first) {
        w->dirty = 1;
        touched(w);
    }
    rp = w->w->RPort;
    max = colours(w);
    colour = keyword == MB5_K_PRESET ? w->back : w->front;
    for (i = 0; i < sizeof coloured / sizeof *coloured; i++)
        if (coloured[i].keyword == keyword && a[coloured[i].place].type) {
            if (a[coloured[i].place].n < 0 || a[coloured[i].place].n > max)
                return 5;
            if (coloured[i].place != 3 || keyword != MB5_K_PAINT)
                colour = (int)a[coloured[i].place].n;
        }
    if ((form & MB5_STEP1) || !a[0].type) {
        x += w->last_x;
        y += w->last_y;
    }
    if (form & MB5_STEP2) {
        x2 += x;
        y2 += y;
    }
    text_x = rp->cp_x;                           /* PRINT goes on from there */
    text_y = rp->cp_y;
    if (colour != w->front)
        SetAPen(rp, colour);
    switch (keyword) {
    case MB5_K_PSET: case MB5_K_PRESET:
        plot(rp, x, y);
        break;
    case MB5_K_LINE:
        if (word == MB5_BOXFILL) {
            box(rp, x, y, x2, y2);
        } else {
            if (word == MB5_BOX) {
                frame(rp, x, y, x2, y2);
            } else {
                Move(rp, x, y);
                Draw(rp, x2, y2);
            }
        }
        x = x2;
        y = y2;
        break;
    case MB5_K_CIRCLE:
        error = circle(rp, a, x, y);
        break;
    case MB5_K_PAINT:
        error = paint(w, a, x, y);
        break;
    case MB5_K_AREA:
        if (w->points < POINTS) {
            w->point[w->points][0] = (WORD)x;
            w->point[w->points++][1] = (WORD)y;
        }
        break;
    case MB5_K_AREAFILL:
        error = a[0].type && (a[0].n < 0 || a[0].n > 1) ? 5
              : fill_area(w, a[0].n == 1);
        break;
    case MB5_K_PATTERN:
        error = pattern(w, a, word);
        break;
    case MB5_K_PALETTE:
        error = palette(a);
        break;
    case MB5_K_GET:
        error = get(w, a, x, y, x2, y2);
        break;
    case MB5_K_PUT:
        error = put(w, a, x, y, word);
        break;
    case MB5_K_SCROLL:
        error = scroll(w, a);
        break;
    default:
        error = -1;
    }
    if (colour != w->front)
        SetAPen(rp, w->front);
    Move(rp, text_x, text_y);
    if (!error && (keyword == MB5_K_PSET || keyword == MB5_K_PRESET ||
                   keyword == MB5_K_LINE || keyword == MB5_K_CIRCLE ||
                   keyword == MB5_K_PAINT || keyword == MB5_K_AREA)) {
        w->last_x = (WORD)x;
        w->last_y = (WORD)y;
    }
    return error;
}

/* --------------------------------------------------------------- text --- */

/* Without a window after the last one was closed output goes nowhere, and that
 * is no error (measured). */
int scr_active(void) { return ever; }

/* The line of letters ends one dot above the lower edge at most; the text moves
 * up by what is missing, but never by more than one line (measured). */
static void new_line(struct win *w)
{
    struct RastPort *rp = w->w->RPort;
    int high = font->tf_YSize, y = rp->cp_y + high;
    int last = w->w->GZZHeight - (high - font->tf_Baseline) - 1;

    if (y > last) {
        ScrollRaster(rp, 0, y - last < high ? y - last : high, 0, 0,
                     w->w->GZZWidth - 1, w->w->GZZHeight - 1);
        y = last;
    }
    Move(rp, 0, y);
}

void scr_write(const char *s, long length)
{
    struct win *w = output;
    struct RastPort *rp;
    long n;

    if (!w)
        return;
    if (w->objects.first) {
        w->dirty = 1;
        touched(w);
    }
    rp = w->w->RPort;
    while (length > 0) {
        for (n = 0; n < length && (UBYTE)s[n] >= 32; n++)
            ;
        if (n) {
            Text(rp, (CONST_STRPTR)s, n);
            s += n;
            length -= n;
            continue;
        }
        switch (*s) {
        case '\n': case '\r':                    /* both, measured */
            new_line(w);
            break;
        case '\f':
            scr_console(MB5_K_CLS, NULL, 0);
            break;
        case '\t':
            Move(rp, (rp->cp_x / (8 * font->tf_XSize) + 1) * 8 * font->tf_XSize, rp->cp_y);
            break;
        case '\b':
            if (rp->cp_x >= font->tf_XSize)
                Move(rp, rp->cp_x - font->tf_XSize, rp->cp_y);
            break;
        case '\a':
            DisplayBeep(w->w->WScreen);
            break;
        }
        s++;
        length--;
    }
}

static void cursor(struct win *w)
{
    struct RastPort *rp = w->w->RPort;
    WORD x = rp->cp_x, y = rp->cp_y;

    SetDrMd(rp, COMPLEMENT);
    box(rp, x, y - font->tf_Baseline, x + font->tf_XSize - 1,
        y - font->tf_Baseline + font->tf_YSize - 1);
    SetDrMd(rp, JAM2);
}

long scr_read_line(char *buffer, long size)
{
    struct win *w = output;
    long n = 0;
    char c;
    int k;

    while (w) {
        cursor(w);
        k = scr_key(1);
        if (output != w)
            return -1;
        cursor(w);
        if (k < 0)
            return -1;
        c = (char)k;
        if (c == '\r' || c == '\n') {
            scr_write("\n", 1);
            return n;
        }
        if (c == '\b' && n) {
            n--;
            scr_write("\b \b", 3);
        } else if ((UBYTE)c >= 32 && n < size) {
            buffer[n++] = c;
            scr_write(&c, 1);
        }
    }
    return -1;
}

int scr_console(int keyword, const long *arg, int count)
{
    struct win *w = output;
    struct RastPort *rp;
    int i;

    if (!w)
        return keyword == MB5_K_CSRLIN;
    rp = w->w->RPort;
    switch (keyword) {
    case MB5_K_CLS:
        if (w->objects.first) {
            w->dirty = 1;
            touched(w);
        }
        SetRast(rp, w->back);
        Move(rp, 0, font->tf_Baseline);
        break;
    case MB5_K_CSRLIN:
        /* rounded up (measured) */
        return (rp->cp_y - font->tf_Baseline + font->tf_YSize - 1) / font->tf_YSize + 1;
    case MB5_K_LOCATE:
        if (count > 0 && arg[0] != -1) {
            if (arg[0] < 1)
                return 5;
            Move(rp, rp->cp_x, (arg[0] - 1) * font->tf_YSize + font->tf_Baseline);
        }
        if (count > 1 && arg[1] != -1) {
            if (arg[1] < 1)
                return 5;
            Move(rp, (arg[1] - 1) * font->tf_XSize, rp->cp_y);
        }
        break;
    case MB5_K_COLOR:
        for (i = 0; i < count && i < 2; i++)
            if (arg[i] != -1 && (arg[i] < 0 || arg[i] > colours(w)))
                return 5;
        if (count > 0 && arg[0] != -1)
            w->front = (UBYTE)arg[0];
        if (count > 1 && arg[1] != -1)
            w->back = (UBYTE)arg[1];
        SetAPen(rp, w->front);
        SetBPen(rp, w->back);
        break;
    case MB5_K_BEEP:
        DisplayBeep(w->w->WScreen);
        break;
    case MB5_K_SLEEP:
        /* not for every move of an object */
        for (noticed = again || happened; !noticed && !stopped; )
            if (!(me->tc_SigRecvd & WAKE) &&
                (Wait(WAKE | SIGBREAKF_CTRL_C) & SIGBREAKF_CTRL_C))
                stopped = 1;
            else
                look_after();
        keep();
        break;
    }
    return 0;
}
