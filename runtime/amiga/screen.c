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
#include <libraries/asl.h>
#include <intuition/intuitionbase.h>
#include <intuition/screens.h>
#include <proto/asl.h>
#include <proto/diskfont.h>
#include <proto/dos.h>
#include <proto/exec.h>
#include <proto/graphics.h>
#include <proto/intuition.h>
#include <proto/keymap.h>
#include <proto/layers.h>
#include <proto/timer.h>
#include <string.h>
#include "mb5_circle.h"
#include "mb5_native.h"
#include "mb5_area.h"
#include "mb5_hook.h"
#include "mb5_object.h"
#include "mb5_pcdraw.h"
#include "mb5_screen.h"
#include "mb5_gadget.h"
#include "shadow.h"

#define POINTS  MB5_POINTS              /* of AREA */
#define SCREENS 9                               /* 4 in AmigaBASIC */
#define PC      SCREENS                 /* its place behind those of SCREEN */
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
    struct RastPort *rp;                /* of the window or its shadow */
    struct shadow    shadow;
    int              screen;            /* 1 to 9, 0: public screen, 10: of a PC */
    int              placed;
    WORD             x, y, width, height;       /* inside, or ... */
    int              outside;           /* ... as in ACE with the borders */
    char            *title;
    struct TextFont *font;              /* FONT, or NULL */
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
struct Library       *AslBase;           /* for request.c, too */
struct Library       *DiskfontBase;
struct Device        *TimerBase;

static struct win      *wins;
static struct win      *output;         /* or NULL: output goes nowhere */
static struct win      *closed;         /* the output window is this closed one */
static int              asks;           /* the program looks at WINDOW(7) */
static struct MsgPort   port;
static struct Task     *me;
static struct TextFont *font;
static struct Screen   *screens[SCREENS + 1];
static struct Screen   *shared;         /* public screen, locked */
static int              depths[SCREENS + 1];
static int              shadows;        /* for windows on the public screen */
static int              asks_mode;      /* for the screen of a PC */
static int              classic, foreign;       /* options, see prepare() */
static int              ready, ever;    /* was there ever a window */
static int              stopped;
static int              noticed;        /* something SLEEP wakes up for */
static UBYTE            pen_of[256];    /* of the public screen, for COLOR r,g,b */
static int              pens;
static int              close_clicks;   /* a close gadget is for the program */
static int              again;          /* an event waits: no SLEEP now */
static int              happened;       /* MB5_ON_..., for the next scr_poll() */
static UWORD            keys[KEYS];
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
    static char wish[40];
    LONG n;

    if (ready)
        return ready > 0;
    ready = -1;
    IntuitionBase = (struct IntuitionBase *)OpenLibrary((CONST_STRPTR)"intuition.library", 37);
    GfxBase = (struct GfxBase *)OpenLibrary((CONST_STRPTR)"graphics.library", 37);
    KeymapBase = OpenLibrary((CONST_STRPTR)"keymap.library", 37);
    LayersBase = OpenLibrary((CONST_STRPTR)"layers.library", 37);
    if (!IntuitionBase || !GfxBase || !KeymapBase || !LayersBase)
        return 0;
    font = OpenFont(&topaz);
    if (!font)
        return 0;
    /* What the user wants for all programs, as in SetEnv MUIBasic5 "classic rtg". */
    n = GetVar((CONST_STRPTR)"MUIBasic5", (STRPTR)wish, sizeof wish, 0);
    classic = n > 0 && strstr(wish, "classic") != NULL;
    foreign = n > 0 && strstr(wish, "rtg") != NULL;
    asks_mode = n > 0 && strstr(wish, "ask") != NULL;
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
    gad_forget(w->w);
    active = w->w == IntuitionBase->ActiveWindow;
    ClearMenuStrip(w->w);
    w->x = w->w->LeftEdge;
    w->y = w->w->TopEdge;
    w->width = w->outside ? w->w->Width : w->w->GZZWidth;
    w->height = w->outside ? w->w->Height : w->w->GZZHeight;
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
    sh_close(&w->shadow);
    CloseWindow(w->w);
    w->w = NULL;
    w->rp = NULL;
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
    if (w->font)
        CloseFont(w->font);
    w->font = NULL;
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
static void no_ticks(void);
static int planes(const struct win *w);
static int box(struct RastPort *rp, long x1, long y1, long x2, long y2);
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
    gad_end();
    no_ticks();
    free_menus();
    for (i = 0; i <= SCREENS; i++)
        shut_screen(i);
    sh_end();
    while (shared && pens)
        ReleasePen(shared->ViewPort.ColorMap, pen_of[--pens]);
    if (shared)
        UnlockPubScreen(NULL, shared);
    shared = NULL;
    shadows = 0;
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
    if (LayersBase)
        CloseLibrary(LayersBase);
    if (DiskfontBase)
        CloseLibrary(DiskfontBase);
    DiskfontBase = NULL;
    LayersBase = NULL;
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
        keys[key_in] = (UWORD)c;
        key_in = next;
    }
}

/* Second code of a special key on a PC, or 0. Page up, page down, Home and End
 * are the arrows with Shift. */
static int pc_code(UWORD code, UWORD qualifier)
{
    static const UBYTE arrow[2][4] = {{72, 80, 77, 75}, {73, 81, 79, 71}};

    if (code >= 0x50 && code <= 0x59)            /* F1 to F10 */
        return code - 0x50 + 59;
    if (code >= 0x4C && code <= 0x4F)
        return arrow[(qualifier & (IEQUALIFIER_LSHIFT | IEQUALIFIER_RSHIFT)) != 0][code - 0x4C];
    return code == 0x46 ? 83 : 0;                /* Del */
}

static void raw_key(const struct IntuiMessage *m)
{
    struct InputEvent e;
    UBYTE text[8];
    int i, n;

    if (m->Code & IECODE_UP_PREFIX)
        return;
    if (screens[PC] && (i = pc_code(m->Code, m->Qualifier)) != 0) {
        put_key(256 + i);
        return;
    }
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

/* One for ON TIMER, one for the objects, one to show what was drawn. */
struct alarm {
    struct MsgPort     port;
    struct timerequest request;
    int                open, runs;
    struct timeval     every, next;
};
static struct alarm clock, motion, ticks;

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

static void no_ticks(void)
{
    stop_alarm(&ticks);
}

/* Something was drawn here. If it has to be copied into the window, that is done
 * some times per second: a program draws thousands of dots. */
static void drawn(struct win *w, long x1, long y1, long x2, long y2)
{
    if (!w->shadow.layer)
        return;
    sh_touch(&w->shadow, x1, y1, x2, y2);
    if (!ticks.runs)
        start_alarm(&ticks, 0.04);
}

static void all_drawn(struct win *w)
{
    drawn(w, 0, 0, 32767, 32767);
}

void scr_changed(void)
{
    struct win *w;

    for (w = wins; w; w = w->next)
        if (w->w)
            all_drawn(w);
}

static void show_drawn(void)
{
    struct win *w;
    int any = 0;

    for (w = wins; w; w = w->next)
        if (w->w && sh_waits(&w->shadow)) {
            any = 1;
            sh_show(&w->shadow, w->w, gad_outside(w->w));
        }
    if (!any)
        no_ticks();
}

void scr_show_now(struct Window *window)
{
    struct win *w;

    for (w = wins; w; w = w->next)
        if (w->w == window && sh_waits(&w->shadow))
            sh_show(&w->shadow, window, gad_outside(window));
}

void scr_uncover(struct Window *window, const struct Rectangle *area)
{
    struct RastPort *rp = window->RPort;
    struct win *w;
    int pen;

    for (w = wins; w; w = w->next)
        if (w->w == window && w->shadow.layer) {
            drawn(w, area->MinX, area->MinY, area->MaxX, area->MaxY);
        } else if (w->w == window) {
            pen = rp->FgPen;
            SetAPen(rp, w->back);
            box(rp, area->MinX, area->MinY, area->MaxX, area->MaxY);
            SetAPen(rp, pen);
        }
}

/* Keyword 0: call scr_poll() soon. */
void scr_event(int keyword, double seconds)
{
    me = FindTask(NULL);
    if (!keyword) {
        again = 1;
        SetSignal(WAKE, WAKE);
    } else if (keyword == MB5_K_WINDOW) {
        close_clicks = seconds > 0;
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

/* DoubleClick() of AmigaOS 3.2 (intuition.library 47) was seen to leave other
 * values in d2 and d3, which a function has to keep. The compiler must know. */
static int double_click(ULONG secs, ULONG micros, ULONG now_secs, ULONG now_micros)
{
    register struct IntuitionBase *base __asm("a6") = IntuitionBase;
    register ULONG r0 __asm("d0") = secs;
    register ULONG r1 __asm("d1") = micros;
    register ULONG r2 __asm("d2") = now_secs;
    register ULONG r3 __asm("d3") = now_micros;

    __asm volatile ("jsr a6@(-102:W)"
                    : "+d"(r0), "+d"(r1), "+d"(r2), "+d"(r3)
                    : "a"(base) : "a0", "a1", "cc", "memory");
    return (WORD)r0 != 0;
}

static void button(const struct IntuiMessage *m)
{
    WORD x = m->MouseX - m->IDCMPWindow->BorderLeft;
    WORD y = m->MouseY - m->IDCMPWindow->BorderTop;

    if (m->Code == SELECTDOWN) {
        clicks = clicks && clicks < 3 &&
                 double_click(click_secs, click_micros, m->Seconds, m->Micros)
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
    struct Screen *s = output ? output->w->WScreen : NULL;
    struct TextAttr *attr = s ? s->Font : NULL;
    struct DrawInfo *info = s && s == shared ? GetScreenDrawInfo(s) : NULL;
    struct Menu **end = &strip;
    struct MenuItem **last;
    struct choice *c;
    UBYTE front = 0, back = 1;
    int i, k, left = 0, width, wide, top, high = (attr ? attr->ta_YSize : 8) + 2;

    if (info && info->dri_Version >= 2) {
        front = (UBYTE)info->dri_Pens[BARDETAILPEN];
        back = (UBYTE)info->dri_Pens[BARBLOCKPEN];
    }
    if (info)
        FreeScreenDrawInfo(s, info);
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
            c->text.FrontPen = front;
            c->text.BackPen = back;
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
        is = w->shadow.layer ? sh_rgb(i) : GetRGB4(map, i);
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
    int wide = o->sprite && (w->w->WScreen->ViewPort.Modes & HIRES ||
                             w->w->WScreen->Width >= 640) ? 2 : 1;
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
            BltBitMapRastPort(&l->under.bitmap, 0, 0, w->rp, l->x, l->y,
                              l->w, l->h, 0xC0);
            drawn(w, l->x, l->y, l->x + l->w - 1, l->y + l->h - 1);
            l->order = 0;
        }
}

static void draw_object(struct win *w, struct mb5_object *o)
{
    const struct mb5_objects *all = &w->objects;
    struct RastPort *rp = w->rp;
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
    drawn(w, left, top, right, bottom);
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
    struct RastPort *rp = w->rp;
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
    struct IntuiMessage *m, *filtered, copy;
    APTR dead;                                   /* for dead keys */
    struct win *w;
    int i;

    SetSignal(0, WAKE);
    if (ticked(&clock)) {
        happened |= MB5_ON_TIMER;
        noticed = 1;
    }
    if (ticked(&motion))
        move_objects();
    if (ticked(&ticks))
        show_drawn();
    if (ready <= 0)
        return;
    while ((m = (struct IntuiMessage *)GetMsg(&port)) != NULL) {
        filtered = gad_filter(m);
        if (!filtered) {
            ReplyMsg(&m->ExecMessage);
            continue;
        }
        copy = *filtered;
        if (copy.Class == IDCMP_RAWKEY && copy.IAddress) {
            dead = *(APTR *)copy.IAddress;
            copy.IAddress = &dead;
        }
        gad_seen(filtered);
        ReplyMsg(&m->ExecMessage);
        if (gad_message(&copy)) {
            happened |= MB5_ON_GADGET;
            noticed = 1;
            continue;
        }
        noticed |= (copy.Class & (IDCMP_NEWSIZE | IDCMP_MOUSEMOVE | IDCMP_INTUITICKS |
                                  IDCMP_GADGETDOWN | IDCMP_GADGETUP)) == 0;
        switch (copy.Class) {
        case IDCMP_NEWSIZE:
            for (w = wins; w; w = w->next)
                if (w->w == copy.IDCMPWindow) {
                    sh_fit(&w->shadow, w->w);
                    all_drawn(w);
                }
            break;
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
            i = gad_close_click();               /* GADGET WAIT 0 */
            if (close_clicks) {
                happened |= MB5_ON_WINDOW;
                break;
            }
            if (i)
                break;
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

int scr_listens(void) { return me != NULL; }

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
    if (happened || stopped || hook_asked())     /* the same signal, see hook.c */
        SetSignal(WAKE, WAKE);
}

/* For requesters */
int scr_ready(void) { return prepare(); }

struct Window *scr_window(void) { return output ? output->w : NULL; }

unsigned long scr_wait(unsigned long signals)
{
    ULONG got;

    do {
        got = Wait(signals | WAKE | SIGBREAKF_CTRL_C);
        if (got & WAKE)
            look_after();
    } while (!(got & (signals | SIGBREAKF_CTRL_C)));
    if (got & SIGBREAKF_CTRL_C)
        stopped = 1;
    keep();                                      /* for the next scr_poll() */
    return got & SIGBREAKF_CTRL_C ? 0 : got & signals;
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

    if (w->screen)
        return depths[w->screen - 1] > 8 ? 8 : depths[w->screen - 1];
    return depth > 2 || w->shadow.layer ? 2 : (int)depth;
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
        SA_SharePens, depth >= 8,                /* for COLOR r,g,b */
        SA_Title, (ULONG)(scr_title ? scr_title : "BASIC"),
        TAG_DONE);
    int i;

    for (i = 0; s && i < 8 && i < 1 << depth; i++)
        SetRGB4(&s->ViewPort, i, colour[i] >> 8, colour[i] >> 4 & 15, colour[i] & 15);
    return s;
}

static struct Screen *first_screen(void)
{
    if (!shared)
        shared = LockPubScreen(NULL);
    if (shared && !shadows && (classic || depth_of_screen(shared) > 8)) {
        sh_begin(shared, classic);
        shadows = 1;
    }
    return shared;
}

/* Gives w a shadow with all that is in the window. */
static int cast_shadow(struct win *w)
{
    struct Window *i = w->w;
    struct RastPort *from = i->RPort, *to;
    int sized = i->Flags & WFLG_SIZEGADGET;

    if (!sh_open(&w->shadow, i, sized ? i->MaxWidth : 0, sized ? i->MaxHeight : 0))
        return 0;
    to = w->rp = w->shadow.layer->rp;
    if (depth_of_screen(i->WScreen) <= 8)
        ClipBlit(from, 0, 0, to, 0, 0, i->GZZWidth, i->GZZHeight, 0xC0);
    SetFont(to, from->Font);
    SetSoftStyle(to, from->AlgoStyle, AskSoftStyle(to));
    SetAPen(to, from->FgPen);
    SetBPen(to, from->BgPen);
    SetDrMd(to, from->DrawMode);
    SetDrPt(to, from->LinePtrn);
    SetAfPt(to, from->AreaPtrn, from->AreaPtSz);
    to->TmpRas = from->TmpRas;
    Move(to, from->cp_x, from->cp_y);
    SetWrMsk(from, 0xFF);
    ModifyIDCMP(i, IDCMP | IDCMP_NEWSIZE);
    all_drawn(w);
    return 1;
}

static struct Screen *screen_of(int number)
{
    return number ? screens[number - 1] : first_screen();
}

/* A mode of a graphics card, as small as possible. */
static ULONG card_mode(long width, long height, long depth)
{
    struct DisplayInfo info;
    struct DimensionInfo size;
    ULONG id = INVALID_ID, best = INVALID_ID;
    long dots, least = 0x7FFFFFFF;

    while ((id = NextDisplayInfo(id)) != (ULONG)INVALID_ID) {
        if (!GetDisplayInfoData(NULL, (UBYTE *)&info, sizeof info, DTAG_DISP, id) ||
            !(info.PropertyFlags & DIPF_IS_FOREIGN || id >> 28) || info.NotAvailable ||
            !GetDisplayInfoData(NULL, (UBYTE *)&size, sizeof size, DTAG_DIMS, id) ||
            (depth > 8 ? size.MaxDepth != depth && !(depth == 24 && size.MaxDepth == 32)
                       : size.MaxDepth < depth || size.MaxDepth > 8) ||
            size.Nominal.MaxX - size.Nominal.MinX + 1 < width ||
            size.Nominal.MaxY - size.Nominal.MinY + 1 < height)
            continue;
        dots = (size.Nominal.MaxX - size.Nominal.MinX + 1L) *
               (size.Nominal.MaxY - size.Nominal.MinY + 1L);
        if (dots < least) {
            least = dots;
            best = id;
        }
    }
    return best;
}

/* Opens w again. Returns an error number. */
static int open_window(struct win *w, int type, int number, const char *title)
{
    struct Screen *s = screen_of(number);
    int sized = type & 1, right = sized ? 18 : 4, width, height;
    struct RastPort *rp;
    ULONG flags = WFLG_GIMMEZEROZERO | WFLG_ACTIVATE | (type & 15) |
                  (type & 32 ? WFLG_BORDERLESS : 0) |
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
        w->outside ? WA_Width : WA_InnerWidth, width,
        w->outside ? WA_Height : WA_InnerHeight, height,
        WA_AutoAdjust, TRUE,
        WA_Title, (ULONG)w->title,
        number ? WA_CustomScreen : WA_PubScreen, (ULONG)s,
        WA_NewLookMenus, !number,
        WA_Flags, flags | WFLG_SMART_REFRESH,
        WA_NoCareRefresh, TRUE,
        WA_MinWidth, w->outside && width < 100 ? width : 100,
        WA_MinHeight, w->outside && height < 40 ? height : 40,
        WA_MaxWidth, w->outside ? s->Width : type & 16 ? 640 : 1000,
        WA_MaxHeight, w->outside ? s->Height : type & 16 ? 200 : 400,
        TAG_DONE);
    if (!w->w) {
        FreeVec(w->title);
        w->title = NULL;
        return 7;
    }
    w->rp = w->w->RPort;
    w->w->UserPort = &port;
    ModifyIDCMP(w->w, IDCMP);
    w->placed = 1;
    w->screen = number;
    w->last_x = w->last_y = 0;
    w->front = 1;
    w->back = 0;
    w->points = 0;
    if (!number && shadows && !cast_shadow(w)) {
        shut(w);
        return 7;
    }
    rp = w->rp;
    SetFont(rp, font);
    SetSoftStyle(rp, FS_NORMAL, AskSoftStyle(rp));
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

/* SCREEN n,width,height,depth,13 of ACE: a graphics card, also with more than 256
 * colours; 0,0,0 for one like the Workbench */
static int card_screen(int id, long width, long height, long depth)
{
    ULONG mode = INVALID_ID;
    struct Screen *s;

    if (!width && !height && !depth) {
        s = LockPubScreen((CONST_STRPTR)"Workbench");
        if (!s)
            return 7;
        width = s->Width;
        height = s->Height;
        depth = (long)depth_of_screen(s);
        mode = GetVPModeID(&s->ViewPort);
        UnlockPubScreen(NULL, s);
    } else if (width > 0 && height > 0 && depth > 0 && depth <= 32) {
        mode = card_mode(width, height, depth);
    }
    if (mode == (ULONG)INVALID_ID)
        return 7;
    shut_screen(id);
    depths[id] = (int)depth;
    screens[id] = new_screen(width, height, depth, mode);
    return screens[id] ? 0 : 7;
}

/* ace: the rectangle has the borders in it, and it only has to fit on the screen */
static int window(int word, const struct mb5_arg *a, int ace)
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
    if (type < 0 || type > (ace ? 63 : 31) || number < 0 || number > (ace ? SCREENS : 4))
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
    if (ace && w->w && !a[2].type) {
        place[2] = w->w->Width;
        place[3] = w->w->Height;
    } else if (ace && a[2].type) {
        place[2]--;
        place[3]--;
    }
    placed = a[2].type || (w->placed && number == w->screen);
    /* the same borders as on the old system, whatever the fonts are now */
    fits = !placed || (place[0] >= 0 && place[1] >= 0 && place[2] > 0 && place[3] > 0 &&
                       place[0] + place[2] + (ace ? 0 : 4 + right) <= s->Width &&
                       place[1] + place[3] + (ace ? 0 : 11 + 2) <= s->Height);
    if (!fits && w->w)
        return 5;
    shut(w);
    w->placed = placed;                          /* kept even if it does not fit: */
    w->screen = number;                          /* measured */
    w->outside = ace && placed;
    w->x = (WORD)place[0];
    w->y = (WORD)place[1];
    w->width = (WORD)place[2];
    w->height = (WORD)place[3];
    if (!fits)
        return 5;
    return open_window(w, type, number, a[1].type ? a[1].s : NULL);
}

static int screen(int word, const struct mb5_arg *a, int ace)
{
    static const ULONG modes[] = {
        LORES_KEY, HIRES_KEY, LORESLACE_KEY, HIRESLACE_KEY,
        HAM_KEY, EXTRAHALFBRITE_KEY, LORES_KEY, HIRES_KEY, SUPER_KEY,    /* ACE */
        HAM_KEY, HIRESHAM_KEY, SUPERHAM_KEY
    };
    int id = (int)a[0].n - 1;
    ULONG card;

    if (id < 0 || id >= (ace ? SCREENS : 4))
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
    if (ace && a[4].n == 13)
        return card_screen(id, a[1].n, a[2].n, a[3].n);
    if (ace && a[4].n > 4 && a[4].n < 13) {
        if (a[1].n < 1 || a[2].n < 1 || a[3].n < 1 || a[3].n > (a[4].n < 7 ? 6 : 8))
            return 5;
        shut_screen(id);
        depths[id] = (int)a[3].n;
        screens[id] = new_screen(a[1].n, a[2].n, a[3].n, modes[a[4].n - 1]);
        return screens[id] ? 0 : 7;
    }
    if (a[3].n < 1 || a[3].n > 5 || a[4].n < 1 || a[4].n > 4)
        return 5;
    if (a[1].n < 1 || a[2].n < 1)
        return 14;                               /* measured */
    shut_screen(id);
    depths[id] = (int)a[3].n;
    card = foreign ? card_mode(a[1].n, a[2].n, a[3].n) : INVALID_ID;
    if (card != (ULONG)INVALID_ID)
        screens[id] = new_screen(a[1].n, a[2].n, a[3].n, card);
    if (!screens[id])
        screens[id] = new_screen(a[1].n, a[2].n, a[3].n, modes[a[4].n - 1]);
    if (!screens[id] && !foreign) {              /* only a graphics card here? */
        card = card_mode(a[1].n, a[2].n, a[3].n);
        if (card != (ULONG)INVALID_ID)
            screens[id] = new_screen(a[1].n, a[2].n, a[3].n, card);
    }
    return screens[id] ? 0 : 7;
}

/* Sixteenths, halves to the even number (measured with pal1.bas). */
static int part_of(double d)
{
    int n = (int)(d * 32), part = n >> 1;        /* n: halves of a sixteenth */

    if ((n & 1) && ((part & 1) || d * 32 > n))
        part++;
    return part < 15 ? part : 15;
}

static int palette(const struct mb5_arg *a)
{
    struct Screen *s = output->w->WScreen;
    int i, part[3], n = (int)a[0].n;
    struct win *w;

    if (n < 0 || (n > 31 && (s == shared || n > colours(output))))
        return 5;
    for (i = 0; i < 3; i++) {
        if (a[i + 1].d < 0 || a[i + 1].d > 1)
            return 5;
        part[i] = part_of(a[i + 1].d);
    }
    if (s == shared) {                           /* not those of other programs */
        if (n >= SHADOW_COLOURS)
            return 0;
        sh_begin(s, classic);
        sh_colour(n, (unsigned)(part[0] << 8 | part[1] << 4 | part[2]));
        shadows = 1;
        for (w = wins; w; w = w->next)
            if (w->w && w->w->WScreen == s) {
                if (!w->shadow.layer && !cast_shadow(w))
                    return 7;
                all_drawn(w);
            }
        return 0;
    }
    if (planes(output) > 5 && GfxBase->LibNode.lib_Version >= 39)
        SetRGB32(&s->ViewPort, (ULONG)n, (ULONG)(a[1].d * 255 + 0.5) * 0x01010101UL,
                 (ULONG)(a[2].d * 255 + 0.5) * 0x01010101UL,
                 (ULONG)(a[3].d * 255 + 0.5) * 0x01010101UL);
    else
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
    w->rp->TmpRas = w->raster ? InitTmpRas(&w->tmpras, w->raster, size) : NULL;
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
    struct RastPort *rp = w->rp;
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
    BltBitMapRastPort(&p->bitmap, left, top, w->rp, 0, 0, w->w->GZZWidth,
                      w->w->GZZHeight, 0xC0);
    WaitBlit();
    FreeMem(p->memory, p->size);
}

static int paint(struct win *w, const struct mb5_arg *a, long x, long y)
{
    struct RastPort *rp = w->rp;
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

static int fill_area(struct win *w, int invert)
{
    static WORD corner[MB5_CORNERS][2];
    static UWORD buffer[(MB5_CORNERS + 2) * 5 / 2 + 1];
    struct RastPort *rp = w->rp, *to = rp;
    struct AreaInfo info;
    struct picture p;
    WORD (*c)[2] = w->point;
    int i, n = w->points, left = 0, top = 0;

    w->points = 0;
    if (!n)
        return 0;
    if (invert)
        SetDrMd(rp, COMPLEMENT);
    for (i = 0; i < n && inside(c[i][0], c[i][1]); i++)
        ;
    if (i < n) {
        n = mb5_area_clip(c, n, corner, w->w->GZZWidth, w->w->GZZHeight);
        c = corner;
        left = 16;                               /* nobody clips in the copy */
        top = rp->AreaPtSz > 4 ? 1 << rp->AreaPtSz : 16;
    }
    if (rp->AreaPtrn) {
        if (n && !copy_out(w, &p, left, top)) {
            SetDrMd(rp, JAM2);
            return 7;
        }
        to = &p.rp;
    } else {
        if (!fill_memory(w, RASSIZE((ULONG)w->w->GZZWidth + 2 * MB5_MARGIN + 16,
                                    (ULONG)w->w->GZZHeight + 2 * MB5_MARGIN + 1))) {
            SetDrMd(rp, JAM2);
            return 7;
        }
        left = top = 0;
    }
    if (n) {
        memset(buffer, 0, sizeof buffer);
        InitArea(&info, buffer, MB5_CORNERS + 2);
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
    struct RastPort *rp = w->rp;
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
        ClipBlit(w->rp, x1, y1, &p.rp, left, top, x2 - x1 + 1, y2 - y1 + 1, 0xC0);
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
    BltBitMapRastPort(&p.bitmap, 0, 0, w->rp, x, y, width, height, minterm);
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
    ScrollRaster(w->rp, -dx, -dy, x1, y1, x2, y2);
    return 0;
}

/* GADGET WAIT */
static int wait_gadget(long id)
{
    if (id < 0 || id > 255)
        return 5;
    gad_wait();
    while (!stopped && !gad_used(id)) {
        if (Wait(WAKE | SIGBREAKF_CTRL_C) & SIGBREAKF_CTRL_C)
            stopped = 1;
        look_after();
    }
    keep();
    return 0;
}

/* FONT: "opal" or "opal.font"; no window: nothing to do. */
static int set_font(struct win *w, const struct mb5_arg *a)
{
    char name[64];
    struct TextAttr wish = {(STRPTR)name, (UWORD)a[1].n, FS_NORMAL, 0};
    struct TextFont *f;
    long n = a[0].n;

    if (a[1].n < 1 || a[1].n > 255 || !n || n > (long)sizeof name - 6)
        return 5;
    strcpy(name, a[0].s);
    if (n < 5 || strcmp(name + n - 5, ".font"))
        strcat(name, ".font");
    if (!DiskfontBase)
        DiskfontBase = OpenLibrary((CONST_STRPTR)"diskfont.library", 36);
    f = DiskfontBase ? OpenDiskFont(&wish) : OpenFont(&wish);
    if (!f)
        return 53;
    Move(w->rp, w->rp->cp_x, w->rp->cp_y - w->rp->Font->tf_Baseline + f->tf_Baseline);
    SetFont(w->rp, f);                           /* the line begins where it was */
    if (w->font)
        CloseFont(w->font);
    w->font = f;
    return 0;
}

/* STYLE: 1 underlined, 2 bold, 4 italic; 8 extended only if the font has that */
static int set_style(struct win *w, long n)
{
    if (n < 0 || n > 15)
        return 5;
    SetSoftStyle(w->rp, (ULONG)n, AskSoftStyle(w->rp));
    return 0;
}

static void edges(struct RastPort *rp, long x1, long y1, long x2, long y2, int light, int dark)
{
    SetAPen(rp, light);
    Move(rp, x1, y2);
    Draw(rp, x1, y1);
    Draw(rp, x2, y1);
    SetAPen(rp, dark);
    Move(rp, x2, y1 + 1);
    Draw(rp, x2, y2);
    Draw(rp, x1 + 1, y2);
}

/* BEVELBOX: 1 raised, 2 recessed, 3 like a string gadget. On the public screen in its
 * colours, with colours of the program in 2 and 1, those of Workbench 2. */
static int bevel(struct win *w, const struct mb5_arg *a, long x1, long y1, long x2, long y2)
{
    struct DrawInfo *info = w->screen || w->shadow.layer ? NULL : GetScreenDrawInfo(w->w->WScreen);
    int light = info ? info->dri_Pens[SHINEPEN] : 2, dark = info ? info->dri_Pens[SHADOWPEN] : 1;
    int style = (int)a[4].n, max = colours(w);

    if (info)
        FreeScreenDrawInfo(w->w->WScreen, info);
    if (style < 1 || style > 3)
        return 5;
    if (light > max || dark > max) {
        light = 2 & max;
        dark = 1;
    }
    order(&x1, &x2);
    order(&y1, &y2);
    if (style == 2)
        edges(w->rp, x1, y1, x2, y2, dark, light);
    else
        edges(w->rp, x1, y1, x2, y2, light, dark);
    if (style == 3 && x2 - x1 > 3 && y2 - y1 > 3)
        edges(w->rp, x1 + 1, y1 + 1, x2 - 1, y2 - 1, dark, light);
    SetAPen(w->rp, w->front);
    return 0;
}

/* SCREEN(n) of ACE */
static long screen_function(long n)
{
    struct Window *w = output ? output->w : NULL;
    struct Screen *s = w ? w->WScreen : IntuitionBase->ActiveScreen;

    return n == 0 ? (long)w : n == 1 ? (long)s : n == 2 ? (w ? (long)output->rp : (long)&s->RastPort)
         : n == 3 ? (long)&s->ViewPort : n == 4 ? (long)s->RastPort.BitMap
         : n == 5 ? s->RastPort.Font->tf_XSize : s->RastPort.Font->tf_YSize;
}

static int function(int keyword, struct mb5_arg *a)
{
    struct win *w = output, *k;
    long n = a[0].n;

    if (keyword == MB5_K_POINT) {
        a[0].n = w && inside(a[0].n, a[1].n)
               ? (long)ReadPixel(w->rp, a[0].n, a[1].n) & colours(w) : -1;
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
               : n == 4 ? w->rp->cp_x : n == 5 ? w->rp->cp_y
               : n == 6 ? colours(w) : n == 7 ? (long)w->w : (long)w->rp;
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
    long x = a[0].n, y = a[1].n, x2 = a[2].n, y2 = a[3].n, from_x = 0, from_y = 0;
    struct RastPort *rp;
    WORD text_x, text_y;
    UWORD dots;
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
    if (keyword == MB5_K_SCREEN && !form && count == 1) {
        if (a[0].n < 0 || a[0].n > 6)
            return 5;
        if (!prepare())
            return -1;
        a[0].n = screen_function(a[0].n);
        return 0;
    }
    if (keyword == MB5_K_SCREEN)
        return prepare() ? screen(word, a, form & MB5_STEP1) : -1;
    if (keyword == MB5_K_WINDOW && !form && count == 1 && !need_window())
        return function(keyword, a);
    if (keyword == MB5_K_WINDOW)                 /* ACE: it need not be the first */
        return prepare() ? window(word, a, form & MB5_STEP1) : -1;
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
    if (keyword == MB5_K_GADGET && count < 3 && !form)
        return gad_function(a, count);
    if (keyword == MB5_K_GADGET && word == MB5_K_WAIT)
        return wait_gadget(a[0].n);
    if (keyword == MB5_K_GADGET)
        return output ? gad_command(output->w, word, a, count) : 5;
    w = output;
    if (!w) {                                    /* its objects are gone, too */
        if (is_object(keyword))
            return count && keyword != MB5_K_OBJECT_CLIP ? 5 : 0;
        return 0;
    }
    if (keyword == MB5_K_PTAB) {                 /* form: n is a column */
        x = form ? x * w->rp->Font->tf_XSize : x > 0 ? x : 0;
        Move(w->rp, x, w->rp->cp_y);
        a[0].n = x / w->rp->Font->tf_XSize;
        return 0;
    }
    if (keyword == MB5_K_FONT)
        return set_font(w, a);
    if (keyword == MB5_K_STYLE)
        return set_style(w, a[0].n);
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
    if (keyword == MB5_K_PAINT && a[2].type == '$')
        return 5;                                /* a pattern: only after SCREEN 1 to 13 */
    rp = w->rp;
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
    sh_fit(&w->shadow, w->w);
    text_x = rp->cp_x;                           /* PRINT goes on from there */
    text_y = rp->cp_y;
    if (colour != w->front)
        SetAPen(rp, colour);
    switch (keyword) {
    case MB5_K_PSET: case MB5_K_PRESET:
        plot(rp, x, y);
        break;
    case MB5_K_LINE:
        dots = rp->LinePtrn;
        if (count > 5 && a[5].type)
            SetDrPt(rp, (UWORD)a[5].n);          /* dialect MB5, as in QBasic */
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
        SetDrPt(rp, dots);
        from_x = x;
        from_y = y;
        x = x2;
        y = y2;
        break;
    case MB5_K_CIRCLE:
        error = circle(rp, a, x, y);
        break;
    case MB5_K_PAINT:
        error = paint(w, a, x, y);
        break;
    case MB5_K_BEVELBOX:
        error = bevel(w, a, x, y, x2, y2);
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
    if (output != w || !w->w)
        return error;
    rp = w->rp;                                  /* PALETTE may change it */
    if (colour != w->front)
        SetAPen(rp, w->front);
    Move(rp, text_x, text_y);
    if (keyword == MB5_K_PSET || keyword == MB5_K_PRESET)
        drawn(w, x, y, x, y);
    else if (keyword == MB5_K_LINE)
        drawn(w, from_x, from_y, x2, y2);
    else if (keyword != MB5_K_AREA && keyword != MB5_K_PATTERN && keyword != MB5_K_GET &&
             keyword != MB5_K_PALETTE)
        all_drawn(w);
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
    struct RastPort *rp = w->rp;
    const struct TextFont *f = rp->Font;
    int high = f->tf_YSize, y = rp->cp_y + high;
    int last = w->w->GZZHeight - (high - f->tf_Baseline) - 1;

    if (y > last) {
        all_drawn(w);
        ScrollRaster(rp, 0, y - last < high ? y - last : high, 0, 0,
                     w->w->GZZWidth - 1, w->w->GZZHeight - 1);
        y = last;
    }
    Move(rp, 0, y);
}

void scr_write(const char *s, long length)
{
    struct win *w = output;
    const struct TextFont *f;
    struct RastPort *rp;
    long n;

    if (!w)
        return;
    if (w->objects.first) {
        w->dirty = 1;
        touched(w);
    }
    sh_fit(&w->shadow, w->w);
    rp = w->rp;
    f = rp->Font;
    while (length > 0) {
        for (n = 0; n < length && (UBYTE)s[n] >= 32; n++)
            ;
        if (n) {
            drawn(w, rp->cp_x, rp->cp_y - f->tf_Baseline, 32767,
                  rp->cp_y - f->tf_Baseline + f->tf_YSize - 1);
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
            Move(rp, (rp->cp_x / (8 * f->tf_XSize) + 1) * 8 * f->tf_XSize, rp->cp_y);
            break;
        case '\b':
            if (rp->cp_x >= f->tf_XSize)
                Move(rp, rp->cp_x - f->tf_XSize, rp->cp_y);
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
    struct RastPort *rp = w->rp;
    const struct TextFont *f = rp->Font;
    WORD x = rp->cp_x, y = rp->cp_y;

    drawn(w, x, y - f->tf_Baseline, x + f->tf_XSize - 1,
          y - f->tf_Baseline + f->tf_YSize - 1);
    SetDrMd(rp, COMPLEMENT);
    box(rp, x, y - f->tf_Baseline, x + f->tf_XSize - 1,
        y - f->tf_Baseline + f->tf_YSize - 1);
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

/* A pen for this colour, or the one that is most like it. Those of the public
 * screen go back at the end. */
static int best_pen(const struct win *w, const long *rgb)
{
    struct ColorMap *map = w->w->WScreen->ViewPort.ColorMap;
    LONG pen;
    int i, seen;

    for (i = 0; i < 3; i++)
        if (rgb[i] < 0 || rgb[i] > 255)
            return -1;
    if (GfxBase->LibNode.lib_Version < 39)
        return -1;
    if (w->shadow.layer)                         /* it has four colours of its own */
        return sh_nearest((unsigned)(rgb[0] >> 4 << 8 | rgb[1] >> 4 << 4 | rgb[2] >> 4));
    if (w->screen && planes(w) < 8)
        return (int)FindColor(map, (ULONG)rgb[0] * 0x01010101UL, (ULONG)rgb[1] * 0x01010101UL,
                              (ULONG)rgb[2] * 0x01010101UL, colours(w));
    pen = ObtainBestPen(map, (ULONG)rgb[0] * 0x01010101UL, (ULONG)rgb[1] * 0x01010101UL,
                        (ULONG)rgb[2] * 0x01010101UL, OBP_Precision, PRECISION_EXACT, TAG_DONE);
    if (pen < 0 || w->screen)
        return (int)pen;
    for (i = seen = 0; i < pens; i++)
        seen |= pen_of[i] == pen;
    if (seen || pens == (int)sizeof pen_of)
        ReleasePen(map, (ULONG)pen);             /* once is enough */
    else
        pen_of[pens++] = (UBYTE)pen;
    return (int)pen;
}

int scr_console(int keyword, const long *arg, int count)
{
    struct win *w = output;
    const struct TextFont *f;
    struct RastPort *rp;
    int i;

    if (!w)
        return keyword == MB5_K_CSRLIN;
    rp = w->rp;
    f = rp->Font;
    switch (keyword) {
    case MB5_K_CLS:
        if (w->objects.first) {
            w->dirty = 1;
            touched(w);
        }
        sh_fit(&w->shadow, w->w);
        SetRast(rp, w->back);
        all_drawn(w);
        if (!w->shadow.layer)
            gad_refresh(w->w);
        Move(rp, 0, f->tf_Baseline);
        break;
    case MB5_K_CSRLIN:
        /* rounded up (measured) */
        return (rp->cp_y - f->tf_Baseline + f->tf_YSize - 1) / f->tf_YSize + 1;
    case MB5_K_LOCATE:
        if (count > 0 && arg[0] != -1) {
            if (arg[0] < 1)
                return 5;
            Move(rp, rp->cp_x, (arg[0] - 1) * f->tf_YSize + f->tf_Baseline);
        }
        if (count > 1 && arg[1] != -1) {
            if (arg[1] < 1)
                return 5;
            Move(rp, (arg[1] - 1) * f->tf_XSize, rp->cp_y);
        }
        break;
    case MB5_K_COLOR:
        if (count > 2) {                         /* ACE: COLOR r,g,b */
            i = best_pen(w, arg);
            if (i < 0)
                return 5;
            w->front = (UBYTE)i;
            SetAPen(rp, w->front);
            if (!w->screen)
                SetWrMsk(rp, 0xFF);              /* not only the first four */
            break;
        }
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

/* ------------------------------------------------- the screen of a PC --- */

static unsigned char   glyph[256][8];
static UBYTE          *strip_of_text;            /* chip memory, one line */
static struct win     *pc;
static int             high;                     /* of a character */

/* The letters come from topaz. */
static int make_glyphs(void)
{
    static UBYTE latin[256][8];
    const UBYTE *data = font->tf_CharData;
    const ULONG *place = font->tf_CharLoc;
    int c, y, i, bit, wide;

    if (!strip_of_text)
        strip_of_text = AllocMem(80 * 16, MEMF_CHIP);
    if (!strip_of_text)
        return 0;
    memset(latin, 0, sizeof latin);
    for (c = font->tf_LoChar; c <= font->tf_HiChar; c++) {
        bit = (int)(place[c - font->tf_LoChar] >> 16);
        wide = (int)(place[c - font->tf_LoChar] & 0xFFFF);
        for (y = 0; y < 8; y++)
            for (i = 0; i < wide && i < 8; i++)
                if (data[y * font->tf_Modulo + (bit + i) / 8] & (0x80 >> ((bit + i) & 7)))
                    latin[c][y] |= (UBYTE)(0x80 >> i);
    }
    pc_glyphs(glyph, latin);
    return 1;
}

static struct Screen *pc_try(const struct pc_mode *m, long height, ULONG id)
{
    struct Screen *s = id == (ULONG)INVALID_ID ? NULL
                     : new_screen(m->width, height, m->depth, id);

    if (s)
        high = (int)(height / m->rows);
    return s;
}

/* There a line may have 16 dots, as on a PC. */
static struct Screen *pc_card(const struct pc_mode *m)
{
    struct Screen *s = m->mode ? NULL
                     : pc_try(m, m->rows * 16L, card_mode(m->width, m->rows * 16L, m->depth));

    return s ? s : pc_try(m, m->height, card_mode(m->width, m->height, m->depth));
}

/* The user chooses. */
static struct Screen *pc_ask(const struct pc_mode *m)
{
    struct ScreenModeRequester *r;
    struct Screen *s = NULL;

    AslBase = OpenLibrary((CONST_STRPTR)"asl.library", 38);
    if (!AslBase)
        return NULL;
    r = AllocAslRequestTags(ASL_ScreenModeRequest,
        ASLSM_TitleText, (ULONG)(scr_title ? scr_title : "BASIC"),
        ASLSM_MinWidth, m->width, ASLSM_MinHeight, m->height, ASLSM_MinDepth, m->depth,
        ASLSM_InitialDisplayWidth, m->width, ASLSM_InitialDisplayHeight, m->height,
        ASLSM_InitialDisplayDepth, m->depth,
        TAG_DONE);
    if (r && AslRequestTags(r, TAG_DONE))
        s = pc_try(m, m->height, r->sm_DisplayID);
    if (r)
        FreeAslRequest(r);
    CloseLibrary(AslBase);
    AslBase = NULL;
    return s;
}

int dev_open(const struct pc_mode *m)
{
    int lines;
    struct Screen *s = NULL;

    dev_close();                                 /* frees the strip, too */
    if (!prepare() || !make_glyphs())
        return 0;
    lines = GfxBase->DisplayFlags & PAL ? 256 : 200;
    if (asks_mode)
        s = pc_ask(m);
    if (!s && foreign)
        s = pc_card(m);
    if (!s)
        s = pc_try(m, m->height, m->width <= 320 ? (m->height <= lines ? LORES_KEY : LORESLACE_KEY)
                                                 : m->height <= lines ? HIRES_KEY : HIRESLACE_KEY);
    if (!s && !foreign)
        s = pc_card(m);
    if (!s && !asks_mode)
        s = pc_ask(m);
    if (!s) {
        dev_close();
        return 0;
    }
    screens[PC] = s;
    depths[PC] = m->depth;
    ShowTitle(s, FALSE);
    pc = find(0);
    if (!pc)
        pc = new_win(0);
    if (pc)
        pc->w = OpenWindowTags(NULL,
            WA_Left, 0, WA_Top, 0, WA_Width, s->Width, WA_Height, s->Height,
            WA_CustomScreen, (ULONG)s,
            WA_Flags, WFLG_GIMMEZEROZERO | WFLG_BORDERLESS | WFLG_BACKDROP | WFLG_ACTIVATE |
                      WFLG_SMART_REFRESH | WFLG_RMBTRAP,
            WA_NoCareRefresh, TRUE,
            TAG_DONE);
    if (!pc || !pc->w) {
        dev_close();
        return 0;
    }
    pc->rp = pc->w->RPort;
    pc->w->UserPort = &port;
    ModifyIDCMP(pc->w, IDCMP & ~IDCMP_CLOSEWINDOW);
    pc->screen = PC + 1;
    pc->placed = 1;
    pc->front = m->depth == 8 ? 15 : m->depth > 3 ? 7 : colours(pc);
    pc->back = 0;
    SetFont(pc->rp, font);
    SetAPen(pc->rp, pc->front);
    SetDrMd(pc->rp, JAM2);
    pc->last_x = (WORD)(m->width / 2);
    pc->last_y = (WORD)(m->height / 2);
    output = pc;
    ever = 1;
    return 1;
}

void dev_close(void)
{
    if (ready > 0)
        shut_screen(PC);
    pc = NULL;
    if (strip_of_text) {
        WaitBlit();
        FreeMem(strip_of_text, 80 * 16);
    }
    strip_of_text = NULL;
}

void dev_text(int column, int row, const unsigned char *s, int count, int front, int back)
{
    int i, y;
    UBYTE *to, g;

    if (!pc || !pc->w || !strip_of_text)
        return;
    WaitBlit();                                  /* the line before is drawn */
    for (y = 0; y < high; y++) {
        to = strip_of_text + y * 80;
        g = (UBYTE)(y * 8 / high);
        for (i = 0; i < count; i++)
            to[i] = glyph[s[i]][g];
    }
    SetAPen(pc->rp, front);
    SetBPen(pc->rp, back);
    BltTemplate((PLANEPTR)strip_of_text, 0, 80, pc->rp, column * 8, row * high,
                count * 8, high);
    SetAPen(pc->rp, pc->front);
    SetBPen(pc->rp, 0);
}

void dev_scroll(int from, int to, int back)
{
    if (!pc || !pc->w)
        return;
    SetBPen(pc->rp, back);
    ScrollRaster(pc->rp, 0, high, 0, from * high, pc->w->GZZWidth - 1, to * high - 1);
    SetBPen(pc->rp, 0);
}

void dev_clear(int back)
{
    if (pc && pc->w)
        SetRast(pc->rp, back);
}

void dev_cursor(int column, int row)
{
    if (!pc || !pc->w)
        return;
    SetDrMd(pc->rp, COMPLEMENT);
    box(pc->rp, column * 8, (row + 1) * high - high / 4, column * 8 + 7, (row + 1) * high - 1);
    SetDrMd(pc->rp, JAM2);
}

void dev_colour(int number, int red, int green, int blue)
{
    struct ViewPort *v;

    if (!screens[PC] || number >= 1 << depths[PC])
        return;
    v = &screens[PC]->ViewPort;
    if (GfxBase->LibNode.lib_Version >= 39)
        SetRGB32(v, number, red * 0x01010101UL, green * 0x01010101UL, blue * 0x01010101UL);
    else if (number < 32)
        SetRGB4(v, number, red >> 4, green >> 4, blue >> 4);
}

/* The pen for graphics; 0 if there is no window. */
static int pc_pen(int colour)
{
    if (!pc || !pc->w)
        return 0;
    SetAPen(pc->rp, colour);
    return 1;
}

static int pc_inside(long x, long y)
{
    return pc && pc->w && x >= 0 && y >= 0 && x < pc->w->GZZWidth && y < pc->w->GZZHeight;
}

void dev_plot(long x, long y, int colour)
{
    if (pc_inside(x, y) && pc_pen(colour)) {
        WritePixel(pc->rp, x, y);
        SetAPen(pc->rp, pc->front);
    }
}

void dev_line(long x1, long y1, long x2, long y2, int colour)
{
    if (!pc_pen(colour))
        return;
    Move(pc->rp, x1, y1);
    Draw(pc->rp, x2, y2);
    SetAPen(pc->rp, pc->front);
}

void dev_box(long x1, long y1, long x2, long y2, int colour)
{
    if (!pc_pen(colour))
        return;
    box(pc->rp, x1, y1, x2, y2);
    SetAPen(pc->rp, pc->front);
}

int dev_paint(long x, long y, int colour, int border)
{
    if (!pc_inside(x, y))
        return 1;
    if (!fill_memory(pc, 0))
        return 0;
    pc_pen(colour);
    pc->rp->AOlPen = (UBYTE)border;
    Flood(pc->rp, 0, x, y);
    SetAPen(pc->rp, pc->front);
    return 1;
}

int dev_point(long x, long y)
{
    return pc_inside(x, y) ? (int)ReadPixel(pc->rp, x, y) & ((1 << depths[PC]) - 1) : -1;
}

int dev_get(long x, long y, long width, long height, unsigned char *to)
{
    struct picture p;
    const UBYTE *from;
    long i, k;
    int plane;

    if (!pc || !pc->w)
        return 1;
    if (!new_picture(&p, width, height, depths[PC]))
        return 0;
    ClipBlit(pc->rp, x, y, &p.rp, 0, 0, width, height, 0xC0);
    WaitBlit();
    for (plane = 0; plane < depths[PC]; plane++)
        for (k = 0; k < height; k++) {
            from = (const UBYTE *)p.bitmap.Planes[plane] + k * p.words * 2;
            for (i = 0; i < width; i++)
                if (from[i >> 3] & (0x80 >> (i & 7)))
                    to[k * width + i] |= (UBYTE)(1 << plane);
        }
    FreeMem(p.memory, p.size);
    return 1;
}

int dev_put(long x, long y, long width, long height, const unsigned char *from, int action)
{
    struct picture p;
    UBYTE *to;
    long i, k;
    int plane;
    ULONG minterm = action == MB5_K_PSET ? 0xC0 : action == MB5_K_PRESET ? 0x30
                  : action == MB5_K_AND ? 0x80 : action == MB5_K_OR ? 0xE0 : 0x60;

    if (!pc || !pc->w)
        return 1;
    if (!new_picture(&p, width, height, depths[PC]))
        return 0;
    for (plane = 0; plane < depths[PC]; plane++)
        for (k = 0; k < height; k++) {
            to = (UBYTE *)p.bitmap.Planes[plane] + k * p.words * 2;
            for (i = 0; i < width; i++)
                if (from[k * width + i] >> plane & 1)
                    to[i >> 3] |= (UBYTE)(0x80 >> (i & 7));
        }
    BltBitMapRastPort(&p.bitmap, 0, 0, pc->rp, x, y, width, height, minterm);
    WaitBlit();
    FreeMem(p.memory, p.size);
    return 1;
}

int  dev_key(int wait) { return scr_key(wait); }
void dev_beep(void) { DisplayBeep(screens[PC]); }

int dev_wait(double seconds)
{
    LONG n = seconds > .1 ? 5 : (LONG)(seconds * 50);

    Delay(n > 0 ? n : 1);
    if (me && (me->tc_SigRecvd & WAKE)) {
        look_after();
        keep();
    }
    return !stopped && !(SetSignal(0, 0) & SIGBREAKF_CTRL_C);
}
