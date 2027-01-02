/*
 * MUIBasic5 - moves the mouse and presses keys, for tests in the emulator.
 *
 *   hand COMMAND...    each one followed by a tenth of a second
 *     mX,Y  pointer to X,Y of the front screen     l L  left button down, up
 *     r R   right button down, up                  kN   key with raw code N
 *     aX,Y  pointer to X,Y of the active window, below 0 counted from right and bottom
 *     iX,Y  the same without its borders
 *     dX,Y  moves the pointer like a mouse, in small steps: only this can drag in MUI
 *     wN    wait N ticks (1/50 s)                 o    open a window, show its clicks
 */
#include <devices/input.h>
#include <devices/inputevent.h>
#include <dos/dos.h>
#include <intuition/intuitionbase.h>
#include <proto/dos.h>
#include <proto/exec.h>
#include <proto/intuition.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

unsigned long __stack = 8192;

struct IntuitionBase *IntuitionBase;
static struct IOStdReq *io;

static void send(int class, int code, int qualifier, APTR address, int subclass)
{
    static struct InputEvent e;

    memset(&e, 0, sizeof e);
    e.ie_Class = class;
    e.ie_SubClass = subclass;
    e.ie_Code = code;
    e.ie_Qualifier = qualifier;
    if (address)
        e.ie_EventAddress = address;
    io->io_Command = IND_WRITEEVENT;
    io->io_Flags = 0;
    io->io_Length = sizeof e;
    io->io_Data = &e;
    DoIO((struct IORequest *)io);
}

static void move(int x, int y, int held)
{
    static struct InputEvent e;
    int step;

    while (x || y) {
        memset(&e, 0, sizeof e);
        e.ie_Class = IECLASS_RAWMOUSE;
        e.ie_Code = IECODE_NOBUTTON;
        e.ie_Qualifier = IEQUALIFIER_RELATIVEMOUSE | held;
        step = x > 2 ? 2 : x < -2 ? -2 : x;
        x -= step;
        e.ie_X = step;
        step = y > 2 ? 2 : y < -2 ? -2 : y;
        y -= step;
        e.ie_Y = step;
        io->io_Command = IND_WRITEEVENT;
        io->io_Flags = 0;
        io->io_Length = sizeof e;
        io->io_Data = &e;
        DoIO((struct IORequest *)io);
        Delay(1);
    }
}

static void button(int code, int qualifier)
{
    send(IECLASS_RAWMOUSE, code, IEQUALIFIER_RELATIVEMOUSE | qualifier, NULL, 0);
}

/* What Intuition tells about clicks: times and DoubleClick(). */
static void show(struct Window *w)
{
    struct IntuiMessage *m;
    ULONG secs = 0, micros = 0;

    while (w && (m = (struct IntuiMessage *)GetMsg(w->UserPort)) != NULL) {
        printf("class %lx code %x at %lu.%06lu double %d\n", m->Class, m->Code, m->Seconds,
               m->Micros, DoubleClick(secs, micros, m->Seconds, m->Micros));
        if (m->Code == SELECTDOWN) {
            secs = m->Seconds;
            micros = m->Micros;
        }
        ReplyMsg(&m->ExecMessage);
    }
    if (w)
        CloseWindow(w);
}

int main(int argc, char **argv)
{
    struct MsgPort *port = CreateMsgPort();
    static struct IEPointerPixel to;
    const char *s;
    struct Window *w = NULL, *a;
    int i, key, held = 0;

    IntuitionBase = (struct IntuitionBase *)OpenLibrary((CONST_STRPTR)"intuition.library", 37);
    io = port ? (struct IOStdReq *)CreateIORequest(port, sizeof *io) : NULL;
    if (!IntuitionBase || !io ||
        OpenDevice((CONST_STRPTR)"input.device", 0, (struct IORequest *)io, 0))
        return 20;
    for (i = 1; i < argc; i++) {
        s = argv[i];
        switch (*s) {
        case 'm': case 'a': case 'i':
            to.iepp_Screen = IntuitionBase->FirstScreen;
            to.iepp_Position.X = atoi(s + 1);
            to.iepp_Position.Y = strchr(s, ',') ? atoi(strchr(s, ',') + 1) : 0;
            a = IntuitionBase->ActiveWindow;
            if (*s != 'm' && a) {
                to.iepp_Screen = a->WScreen;
                to.iepp_Position.X += a->LeftEdge + (to.iepp_Position.X < 0 ? a->Width : 0);
                to.iepp_Position.Y += a->TopEdge + (to.iepp_Position.Y < 0 ? a->Height : 0);
                if (*s == 'i') {
                    to.iepp_Position.X += a->BorderLeft;
                    to.iepp_Position.Y += a->BorderTop;
                }
            }
            send(IECLASS_NEWPOINTERPOS, IECODE_NOBUTTON, held, &to, IESUBCLASS_PIXEL);
            break;
        case 'd':
            move(atoi(s + 1), strchr(s, ',') ? atoi(strchr(s, ',') + 1) : 0, held);
            break;
        case 'l':
            held = IEQUALIFIER_LEFTBUTTON;
            button(IECODE_LBUTTON, held);
            break;
        case 'L':
            held = 0;
            button(IECODE_LBUTTON | IECODE_UP_PREFIX, 0);
            break;
        case 'r':
            held = IEQUALIFIER_RBUTTON;
            button(IECODE_RBUTTON, held);
            break;
        case 'R':
            held = 0;
            button(IECODE_RBUTTON | IECODE_UP_PREFIX, 0);
            break;
        case 'k':
            key = atoi(s + 1);
            send(IECLASS_RAWKEY, key, 0, NULL, 0);
            send(IECLASS_RAWKEY, key | IECODE_UP_PREFIX, 0, NULL, 0);
            break;
        case 'o':
            w = OpenWindowTags(NULL, WA_Left, 0, WA_Top, 20, WA_Width, 200, WA_Height, 100,
                               WA_IDCMP, IDCMP_MOUSEBUTTONS, WA_Activate, TRUE, TAG_DONE);
            break;
        case 'w':
            Delay(atoi(s + 1));
            continue;
        }
        Delay(5);
    }
    show(w);
    CloseDevice((struct IORequest *)io);
    DeleteIORequest((struct IORequest *)io);
    DeleteMsgPort(port);
    CloseLibrary((struct Library *)IntuitionBase);
    return 0;
}
