/*
 * MUIBasic5 - main program of the IDE (M0: one empty window).
 *
 * Only the product name and version are shown here. Every translatable
 * string has to come from the locale catalogue.
 */
#include <proto/exec.h>
#include <proto/dos.h>
#include <proto/intuition.h>
#include <proto/utility.h>
#include <proto/muimaster.h>
#include <clib/alib_protos.h>
#include <libraries/mui.h>
#include <libraries/iffparse.h>

#ifndef IPTR
#define IPTR ULONG
#endif

#define MB5_NAME    "MUIBasic5"
#define MB5_VERSION "0.1"
#define MB5_DATE    "01.01.2027"

struct Library *MUIMasterBase;

/* Needs -Wl,-u,___stkinit, see the Makefile. MUI 5 wants at least 32000. */
unsigned long __stack = 65536;

int main(void)
{
    Object *app, *win;
    ULONG sigs = 0;
    ULONG opened = FALSE;

    MUIMasterBase = OpenLibrary((CONST_STRPTR)MUIMASTER_NAME, MUIMASTER_VMIN);
    if (!MUIMasterBase)
        return RETURN_FAIL;

    app = ApplicationObject,
        MUIA_Application_Title,   (Tag)MB5_NAME,
        MUIA_Application_Version, (Tag)("$VER: " MB5_NAME " " MB5_VERSION
                                        " (" MB5_DATE ")"),
        MUIA_Application_Author,  (Tag)"Michael Bergmann",
        MUIA_Application_Base,    (Tag)"MUIBASIC5",
        SubWindow, win = WindowObject,
            MUIA_Window_Title, (Tag)MB5_NAME,
            MUIA_Window_ID,    MAKE_ID('M', 'A', 'I', 'N'),
            WindowContents, VGroup,
                Child, TextObject,
                    TextFrame,
                    MUIA_Background,    MUII_TextBack,
                    MUIA_Text_Contents, (Tag)("\33c\33b" MB5_NAME "\33n\n"
                                              MB5_VERSION),
                End,
            End,
        End,
    End;

    if (!app) {
        CloseLibrary(MUIMasterBase);
        return RETURN_FAIL;
    }

    DoMethod(win, MUIM_Notify, MUIA_Window_CloseRequest, TRUE,
             (IPTR)app, 2, MUIM_Application_ReturnID,
             MUIV_Application_ReturnID_Quit);

    set(win, MUIA_Window_Open, TRUE);
    get(win, MUIA_Window_Open, &opened);

    while (opened &&
           DoMethod(app, MUIM_Application_NewInput, (IPTR)&sigs)
               != (ULONG)MUIV_Application_ReturnID_Quit) {
        if (sigs) {
            sigs = Wait(sigs | SIGBREAKF_CTRL_C);
            if (sigs & SIGBREAKF_CTRL_C)
                break;
        }
    }

    set(win, MUIA_Window_Open, FALSE);
    MUI_DisposeObject(app);
    CloseLibrary(MUIMasterBase);
    return opened ? RETURN_OK : RETURN_FAIL;
}
