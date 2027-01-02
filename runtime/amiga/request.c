/*
 * MUIBasic5 - requesters of ACE: MSGBOX, INPUTBOX$, FILEBOX$. They open on the
 * screen of the output window, or on the public screen. Timer, windows and tasks
 * of the program go on behind MSGBOX and INPUTBOX$.
 */
#include <dos/dos.h>
#include <intuition/intuition.h>
#include <libraries/asl.h>
#include <libraries/gadtools.h>
#include <proto/asl.h>
#include <proto/dos.h>
#include <proto/exec.h>
#include <proto/gadtools.h>
#include <proto/graphics.h>
#include <proto/intuition.h>
#include <string.h>
#include "mb5_code.h"
#include "mb5_request.h"
#include "mb5_screen.h"

enum {FIELD = 1, OK, CANCEL};

extern struct Library *GadToolsBase;     /* gadget.c; GADGET may be using it */
extern struct Library *AslBase;

static char answer[1024];

static int message(struct Window *behind, struct mb5_arg *arg, int count)
{
    struct EasyStruct easy = {sizeof easy, 0, NULL, (STRPTR)"%s", (STRPTR)"%s|%s"};
    CONST_STRPTR text[3];
    struct Window *w;
    LONG got;
    int i;

    for (i = 0; i < 3; i++)
        text[i] = (CONST_STRPTR)(i < count ? arg[i].s : "");
    if (count < 3)
        easy.es_GadgetFormat = (STRPTR)"%s";
    if (!behind || !behind->Title)
        easy.es_Title = (STRPTR)(scr_title ? scr_title : "BASIC");
    w = BuildEasyRequestArgs(behind, &easy, 0, (APTR)text);
    if ((ULONG)w < 2)                            /* no window */
        return 7;
    while ((got = SysReqHandler(w, NULL, FALSE)) == -2)
        if (!scr_wait(1UL << w->UserPort->mp_SigBit)) {
            got = 0;                             /* Ctrl-C */
            break;
        }
    FreeSysRequest(w);
    arg[0].n = count < 3 || got ? -1 : 0;
    return 0;
}

/* As many letters as fit */
static long fitting(struct RastPort *rp, const char *s, long width)
{
    long n = (long)strlen(s);

    while (n && TextLength(rp, (CONST_STRPTR)s, n) > width)
        n--;
    return n;
}

/* 1 OK, 0 cancelled */
static int ask(struct Window *w, struct Gadget *field)
{
    struct IntuiMessage *m;
    ULONG class;
    UWORD code, id;

    ActivateGadget(field, w, NULL);
    while (scr_wait(1UL << w->UserPort->mp_SigBit))
        while ((m = GT_GetIMsg(w->UserPort)) != NULL) {
            class = m->Class;
            code = m->Code;
            id = class == IDCMP_GADGETUP ? ((struct Gadget *)m->IAddress)->GadgetID : 0;
            GT_ReplyIMsg(m);
            if (class == IDCMP_REFRESHWINDOW) {
                GT_BeginRefresh(w);
                GT_EndRefresh(w, TRUE);
            }
            if (id == CANCEL || class == IDCMP_CLOSEWINDOW ||
                (class == IDCMP_VANILLAKEY && code == 27))
                return 0;
            if (id || (class == IDCMP_VANILLAKEY && code == 13))
                return 1;
        }
    return 0;
}

static int input(struct Window *behind, const struct mb5_arg *arg, int count)
{
    static char prompt[256];
    const char *title = count > 1 && arg[1].type ? arg[1].s : scr_title ? scr_title : "BASIC";
    const char *given = count > 2 && arg[2].type ? arg[2].s : "";
    struct Screen *s = behind ? behind->WScreen : LockPubScreen(NULL);
    struct Gadget *first = NULL, *g, *field = NULL;
    struct NewGadget n;
    struct RastPort rp;
    struct DrawInfo *info;
    struct Window *w = NULL;
    APTR visual;
    long wide, high, width, button, left, top, x, y, length;

    if (!s)
        return 7;
    info = GetScreenDrawInfo(s);
    visual = GetVisualInfo(s, TAG_DONE);
    if (info && visual) {
        InitRastPort(&rp);
        SetFont(&rp, info->dri_Font);
        left = s->WBorLeft;
        top = s->WBorTop + s->Font->ta_YSize + 1;
        high = info->dri_Font->tf_YSize + 6;
        button = TextLength(&rp, (CONST_STRPTR)"Cancel", 6) + 24;
        width = TextLength(&rp, (CONST_STRPTR)"nnnnnnnnnnnnnnnnnnnnnnnnnnnnnn", 30);
        length = TextLength(&rp, (CONST_STRPTR)arg[0].s, strlen(arg[0].s));
        if (length > width)
            width = length;
        length = TextLength(&rp, (CONST_STRPTR)title, strlen(title)) + 40;
        if (length > width)
            width = length;
        wide = s->Width - left - s->WBorRight - 16;
        if (width > wide)
            width = wide;
        length = fitting(&rp, arg[0].s, width);
        if (length > (long)sizeof prompt - 1)
            length = sizeof prompt - 1;
        memcpy(prompt, arg[0].s, length);
        prompt[length] = '\0';

        memset(&n, 0, sizeof n);
        n.ng_TextAttr = s->Font;
        n.ng_VisualInfo = visual;
        n.ng_LeftEdge = left + 8;
        n.ng_TopEdge = top + 4;
        n.ng_Width = width;
        n.ng_Height = high;
        g = CreateContext(&first);
        g = CreateGadget(TEXT_KIND, g, &n, GTTX_Text, (ULONG)prompt, TAG_DONE);
        n.ng_TopEdge += high;
        n.ng_GadgetID = FIELD;
        field = g = CreateGadget(STRING_KIND, g, &n, GTST_String, (ULONG)given,
                                 GTST_MaxChars, sizeof answer - 1, TAG_DONE);
        n.ng_TopEdge += high + 6;
        n.ng_Width = button;
        n.ng_GadgetID = OK;
        n.ng_GadgetText = (STRPTR)"OK";
        n.ng_Flags = PLACETEXT_IN;
        g = CreateGadget(BUTTON_KIND, g, &n, TAG_DONE);
        n.ng_LeftEdge = left + 8 + width - button;
        n.ng_GadgetID = CANCEL;
        n.ng_GadgetText = (STRPTR)"Cancel";
        g = CreateGadget(BUTTON_KIND, g, &n, TAG_DONE);
        wide = width + 16;
        high = n.ng_TopEdge + high + 4 - top;
        x = count > 3 && arg[3].type ? arg[3].n : (s->Width - wide) / 2;
        y = count > 4 && arg[4].type ? arg[4].n : (s->Height - high) / 3;
        if (g)
            w = OpenWindowTags(NULL,
                WA_Left, x < 0 ? 0 : x, WA_Top, y < 0 ? 0 : y,
                WA_InnerWidth, wide, WA_InnerHeight, high, WA_AutoAdjust, TRUE,
                behind ? WA_CustomScreen : WA_PubScreen, (ULONG)s,
                WA_Title, (ULONG)title, WA_Gadgets, (ULONG)first,
                WA_Flags, WFLG_DRAGBAR | WFLG_DEPTHGADGET | WFLG_CLOSEGADGET |
                          WFLG_ACTIVATE | WFLG_SMART_REFRESH | WFLG_RMBTRAP,
                WA_IDCMP, IDCMP_GADGETUP | IDCMP_CLOSEWINDOW | IDCMP_VANILLAKEY |
                          IDCMP_REFRESHWINDOW | STRINGIDCMP | BUTTONIDCMP,
                TAG_DONE);
    }
    answer[0] = '\0';
    if (w) {
        GT_RefreshWindow(w, NULL);
        if (ask(w, field))
            strcpy(answer, (char *)((struct StringInfo *)field->SpecialInfo)->Buffer);
        CloseWindow(w);
    }
    FreeGadgets(first);
    if (visual)
        FreeVisualInfo(visual);
    if (info)
        FreeScreenDrawInfo(s, info);
    if (!behind)
        UnlockPubScreen(NULL, s);
    return w ? 0 : 7;
}

/* The whole path, nothing if no file was chosen */
static int file(struct Window *behind, const struct mb5_arg *arg, int count, int save)
{
    struct FileRequester *r;
    BPTR lock;
    int error = 7;

    answer[0] = '\0';
    AslBase = OpenLibrary((CONST_STRPTR)"asl.library", 37);
    if (!AslBase)
        return 5;
    r = AllocAslRequestTags(ASL_FileRequest,
        ASLFR_TitleText, (ULONG)arg[0].s,
        save && AslBase->lib_Version >= 38 ? ASLFR_DoSaveMode : TAG_IGNORE, TRUE,
        ASLFR_InitialDrawer, (ULONG)(count > 1 ? arg[1].s : ""),
        behind ? ASLFR_Window : TAG_IGNORE, (ULONG)behind,
        ASLFR_PrivateIDCMP, TRUE,                /* the port has messages of all windows */
        TAG_DONE);
    if (r) {
        error = 0;
        if (AslRequestTags(r, TAG_DONE) && r->fr_File[0]) {
            lock = Lock(r->fr_Drawer, SHARED_LOCK);
            if (!lock || !NameFromLock(lock, (STRPTR)answer, sizeof answer))
                strncpy(answer, (char *)r->fr_Drawer, sizeof answer - 1);
            if (lock)
                UnLock(lock);
            if (!AddPart((STRPTR)answer, r->fr_File, sizeof answer)) {
                answer[0] = '\0';
                error = 5;
            }
        }
        FreeAslRequest(r);
    }
    CloseLibrary(AslBase);
    AslBase = NULL;
    return error;
}

int req_command(int keyword, struct mb5_arg *arg, int count)
{
    struct Library *was = GadToolsBase;
    struct Window *behind;
    int error;

    if (!scr_ready())
        return 5;
    behind = scr_window();
    if (keyword == MB5_K_MSGBOX)
        return message(behind, arg, count);
    if (keyword == MB5_K_FILEBOX_S || keyword == MB5_K_SAYSAVE) {
        error = file(behind, arg, count, keyword == MB5_K_SAYSAVE);
    } else {
        GadToolsBase = OpenLibrary((CONST_STRPTR)"gadtools.library", 37);
        if (!GadToolsBase) {
            GadToolsBase = was;
            return 5;
        }
        error = input(behind, arg, count);
        CloseLibrary(GadToolsBase);
        GadToolsBase = was;
    }
    arg[0].s = answer;
    arg[0].n = (long)strlen(answer);
    return error;
}
