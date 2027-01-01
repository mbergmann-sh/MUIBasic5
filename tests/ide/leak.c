/*
 * MUIBasic5 - which part of a MUI program costs memory each time?
 *
 *   leak [WHAT [TIMES]]
 *   leak WHAT 1 ONCE      one round, prints nothing
 *
 * Opens muimaster.library, an application with one window and the part, and
 * closes all of it, TIMES times; then prints what a round has lost. Without
 * WHAT it goes through all parts. Uses nothing of the IDE.
 */
#include <stdio.h>
#include <stdlib.h>
#include <proto/exec.h>
#include <proto/dos.h>
#include <proto/intuition.h>
#include <proto/graphics.h>
#include <proto/locale.h>
#include <proto/muimaster.h>
#include <clib/alib_protos.h>
#include <libraries/mui.h>
#include <mui/TextEditor_mcc.h>

#ifndef IPTR
#define IPTR ULONG
#endif

struct Library *MUIMasterBase;
unsigned long __stack = 65536;

static const char *const names[] = {
    "library only", "application", "empty window", "text", "menu", "pixmap",
    "tabs", "list", "TextEditor", "TextEditor, not opened", "string", "slider",
    "AREXX commands", "catalogue", "balance", "short help", "TextEditor, active",
    "bitmap without MUI", "window without MUI", "two pixmaps", "pixmap, CLUT8",
    "as in the IDE"
};

static ULONG pixels[400];

static ULONG nothing(void) { return 0; }
static struct Hook hook = {{NULL, NULL}, (HOOKFUNC)nothing, NULL, NULL};
static const struct MUI_Command commands[] = {
    {(CONST_STRPTR)"NOTHING", NULL, 0, &hook, {0, 0, 0, 0, 0}},
    {NULL, NULL, 0, NULL, {0, 0, 0, 0, 0}}
};

static Object *part(int what)
{
    switch (what) {
    case 5: return PixmapObject,
        MUIA_FixWidth, 20, MUIA_FixHeight, 20,
        MUIA_Pixmap_Width, 20, MUIA_Pixmap_Height, 20,
        MUIA_Pixmap_Format, MUIV_Pixmap_Format_ARGB32,
        MUIA_Pixmap_Data, (Tag)pixels, End;
    case 21: return VGroup,
        Child, HGroup,
            Child, part(5), Child, part(5), Child, part(5), Child, part(5),
            Child, part(5), Child, part(5), Child, part(5), Child, part(5),
            Child, part(5), Child, part(5), Child, part(5), Child, part(5),
        End,
        Child, part(6), Child, part(8), Child, part(11), Child, part(11), Child, part(14),
        Child, part(7), End;
    case 19: return HGroup, Child, part(5), Child, part(5), End;
    case 20: return PixmapObject,
        MUIA_FixWidth, 20, MUIA_FixHeight, 20,
        MUIA_Pixmap_Width, 20, MUIA_Pixmap_Height, 20,
        MUIA_Pixmap_Format, MUIV_Pixmap_Format_CLUT8,
        MUIA_Pixmap_CLUT, (Tag)pixels,
        MUIA_Pixmap_Data, (Tag)pixels, End;
    case 6: return VGroup,
        Child, TitleObject, Child, TextObject, MUIA_Text_Contents, (Tag)"one", End, End,
        Child, HVSpace, End;
    case 7: return ListviewObject, MUIA_Listview_List, (Tag)ListObject, End, End;
    case 8: case 9: case 16: return TextEditorObject, MUIA_CycleChain, TRUE, End;
    case 10: return StringObject, End;
    case 11: return ScrollbarObject, End;
    case 14: return VGroup, Child, HVSpace, Child, BalanceObject, End, Child, HVSpace, End;
    case 15: return TextObject, MUIA_ShortHelp, (Tag)"help", End;
    }
    return TextObject, MUIA_Text_Contents, (Tag)"text", End;
}

static int once(int what)
{
    Object *app, *win = NULL, *inside;
    struct Catalog *catalog = NULL;
    IPTR open = 0;

    if (what == 17 || what == 18) {
        struct Screen *s = LockPubScreen(NULL);
        struct Window *w;
        struct BitMap *b;

        if (what == 17) {
            b = AllocBitMap(20, 20, GetBitMapAttr(s->RastPort.BitMap, BMA_DEPTH), BMF_MINPLANES,
                            s->RastPort.BitMap);
            WaitBlit();
            FreeBitMap(b);
        } else if ((w = OpenWindowTags(NULL, WA_Width, 300, WA_Height, 200, TAG_DONE))) {
            CloseWindow(w);
        }
        UnlockPubScreen(NULL, s);
        return 1;
    }
    MUIMasterBase = OpenLibrary((CONST_STRPTR)MUIMASTER_NAME, MUIMASTER_VMIN);
    if (!MUIMasterBase)
        return 0;
    if (what == 13)
        catalog = OpenCatalog(NULL, (CONST_STRPTR)"MUIBasic5.catalog", TAG_DONE);
    if (what > 0) {
        app = ApplicationObject,
            MUIA_Application_Title, (Tag)"leak",
            MUIA_Application_Base, (Tag)"MB5LEAK",
            what == 12 ? MUIA_Application_Commands : TAG_IGNORE, (Tag)commands,
        End;
        if (app && what > 1) {
            win = WindowObject,
                MUIA_Window_Title, (Tag)"leak",
                what == 4 ? MUIA_Window_Menustrip : TAG_IGNORE, what != 4 ? 0 : (Tag)
                    (MenustripObject, Child, MenuObject, MUIA_Menu_Title, (Tag)"Menu",
                        Child, MenuitemObject, MUIA_Menuitem_Title, (Tag)"Item", End, End, End),
                WindowContents, VGroup,
                    Child, inside = what == 2 ? HVSpace : part(what),
                End,
            End;
            if (win) {
                DoMethod(app, OM_ADDMEMBER, (IPTR)win);
                if (what != 9)
                    set(win, MUIA_Window_Open, TRUE);
                if (what == 16)
                    set(win, MUIA_Window_ActiveObject, inside);
                get(win, MUIA_Window_Open, &open);
                set(win, MUIA_Window_Open, FALSE);
            }
        }
        if (app)
            MUI_DisposeObject(app);
        if (!app || (what > 1 && !win) || (what > 1 && what != 9 && !open))
            puts("FAIL: not opened");
    }
    if (catalog)
        CloseCatalog(catalog);
    CloseLibrary(MUIMasterBase);
    return 1;
}

static ULONG memory(void)
{
    int i;

    for (i = 0; i < 3; i++) {
        FreeVec(AllocVec(0x7fffffff, MEMF_PUBLIC));         /* flushes libraries */
        Delay(5);
    }
    return AvailMem(MEMF_ANY);
}

int main(int argc, char **argv)
{
    int first = argc > 1 ? atoi(argv[1]) : 0;
    int last = argc > 1 ? first : (int)(sizeof names / sizeof *names) - 1;
    int times = argc > 2 ? atoi(argv[2]) : 20, i, what;
    ULONG before;

    if (argc > 3)
        return once(first) ? 0 : 20;
    for (what = first; what <= last; what++) {
        for (i = 0; i < 2; i++)
            once(what);
        before = memory();
        for (i = 0; i < times; i++)
            once(what);
        printf("%-24s %6ld bytes a round\n", names[what],
               ((long)before - (long)memory()) / times);
        fflush(stdout);
    }
    return 0;
}
