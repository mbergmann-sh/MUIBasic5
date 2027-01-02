/*
 * MUIBasic5 - window for a new program: its language and its system.
 */
#include "ide.h"
#include "mb5_lex.h"

static Object *window, *language, *system_;

static Object *choices(ULONG id, LONG title, const char *const *entries)
{
    return RadioObject,
        GroupFrameT(txt(title)),
        MUIA_Background, MUII_GroupBack,
        MUIA_CycleChain, TRUE,
        MUIA_ObjectID, id,
        MUIA_Radio_Entries, (Tag)entries,
    End;
}

static Object *push(LONG label, ULONG id)
{
    Object *o = SimpleButton(txt(label));

    if (o) {
        set(o, MUIA_CycleChain, TRUE);
        DoMethod(o, MUIM_Notify, MUIA_Pressed, FALSE,
                 MUIV_Notify_Application, 2, MUIM_Application_ReturnID, id);
    }
    return o;
}

Object *new_window(void)
{
    static const char *const languages[] = {"AmigaBASIC", "MUIBasic5", "QuickBASIC", "ACE", NULL};
    static const char *const systems[] = {"AmigaOS 3.x", "AmigaOS 2.x", NULL};

    window = WindowObject,
        MUIA_Window_Title, (Tag)txt(MSG_NEW_TITLE),
        MUIA_Window_ID, MAKE_ID('N', 'E', 'W', 'P'),
        WindowContents, VGroup,
            Child, HGroup,
                Child, language = choices(MAKE_ID('N', 'L', 'N', 'G'), MSG_NEW_LANGUAGE, languages),
                Child, VGroup,
                    Child, system_ = choices(MAKE_ID('N', 'S', 'Y', 'S'), MSG_NEW_SYSTEM, systems),
                    Child, VSpace(0),
                End,
            End,
            Child, HGroup,
                MUIA_Group_SameSize, TRUE,
                Child, push(MSG_NEW_OK, ID_NEW_OK),
                Child, push(MSG_PREFS_CANCEL, ID_NEW_CANCEL),
            End,
        End,
    End;
    if (window)
        DoMethod(window, MUIM_Notify, MUIA_Window_CloseRequest, TRUE,
                 MUIV_Notify_Application, 2, MUIM_Application_ReturnID, ID_NEW_CANCEL);
    return window;
}

void new_open(int system)
{
    if (system)
        set(system_, MUIA_Radio_Active, system == 2);
    set(window, MUIA_Window_Open, TRUE);
    set(window, MUIA_Window_ActiveObject, language);
}

void new_close(void)
{
    set(window, MUIA_Window_Open, FALSE);
}

void new_make(void)
{
    static const int dialects[] = {MB5_AMIGABASIC, MB5_MB5, MB5_QBASIC, MB5_ACE};

    new_close();
    doc_template(value(system_, MUIA_Radio_Active) ? 2 : 3,
                 dialects[value(language, MUIA_Radio_Active) & 3]);
}
