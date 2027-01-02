/*
 * MUIBasic5 - find and replace in the text of the active tab, go to a line.
 */
#include <stdio.h>
#include <string.h>
#include "ide.h"

static Object *window, *text, *with, *exact;
static Object *line_window, *line_label, *line_number;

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

Object *find_window(void)
{
    window = WindowObject,
        MUIA_Window_Title, (Tag)txt(MSG_FIND_TITLE),
        MUIA_Window_ID, MAKE_ID('F', 'I', 'N', 'D'),
        WindowContents, VGroup,
            Child, ColGroup(2),
                GroupFrame,
                MUIA_Background, MUII_GroupBack,
                Child, Label2(txt(MSG_FIND_TEXT)),
                Child, text = String(NULL, 120),         /* limit of TextEditor.mcc */
                Child, Label2(txt(MSG_FIND_REPLACE)),
                Child, with = String(NULL, 256),
                Child, HSpace(0),
                Child, HGroup,
                    Child, exact = CheckMark(FALSE),
                    Child, LLabel1(txt(MSG_FIND_CASE)),
                    Child, HSpace(0),
                End,
            End,
            Child, HGroup,
                MUIA_Group_SameSize, TRUE,
                Child, push(MSG_FIND_NEXT, ID_FIND_NEXT),
                Child, push(MSG_FIND_REPLACE_ONE, ID_FIND_REPLACE),
                Child, push(MSG_FIND_REPLACE_ALL, ID_FIND_ALL),
            End,
        End,
    End;
    if (!window)
        return NULL;
    SetAttrs(text, MUIA_CycleChain, TRUE, MUIA_String_AdvanceOnCR, FALSE, TAG_DONE);
    set(with, MUIA_CycleChain, TRUE);
    set(exact, MUIA_CycleChain, TRUE);
    DoMethod(window, MUIM_Notify, MUIA_Window_CloseRequest, TRUE,
             MUIV_Notify_Self, 3, MUIM_Set, MUIA_Window_Open, FALSE);
    DoMethod(text, MUIM_Notify, MUIA_String_Acknowledge, MUIV_EveryTime,
             MUIV_Notify_Application, 2, MUIM_Application_ReturnID, ID_FIND_NEXT);
    return window;
}

void find_open(BOOL replace)
{
    set(window, MUIA_Window_Open, TRUE);
    set(window, MUIA_Window_ActiveObject,
        replace && *(char *)value(text, MUIA_String_Contents) ? with : text);
}

void find_set(const char *what, const char *other, BOOL case_counts)
{
    set(text, MUIA_String_Contents, what);
    set(with, MUIA_String_Contents, other ? other : "");
    set(exact, MUIA_Selected, case_counts);
}

static BOOL find(Object *editor, ULONG flags)
{
    return DoMethod(editor, MUIM_TextEditor_Search, value(text, MUIA_String_Contents),
                    flags | (value(exact, MUIA_Selected) ?
                             MUIF_TextEditor_Search_CaseSensitive : 0)) != 0;
}

BOOL find_next(void)
{
    struct doc *d = doc_current();
    BOOL good;

    if (!*(char *)value(text, MUIA_String_Contents)) {
        find_open(FALSE);
        return FALSE;
    }
    good = find(d->editor, MUIF_TextEditor_Search_Next) ||
           find(d->editor, MUIF_TextEditor_Search_FromTop);     /* once around */
    if (!good)
        gui_status(txt(MSG_STATUS_NOTFOUND), (char *)value(text, MUIA_String_Contents));
    gui_position();
    return good;
}

/* Is what was found still marked? */
static BOOL marked(Object *editor)
{
    LONG x1 = 0, y1 = 0, x2 = 0, y2 = 0;

    return DoMethod(editor, MUIM_TextEditor_BlockInfo, (IPTR)&x1, (IPTR)&y1, (IPTR)&x2,
                    (IPTR)&y2) && y1 == y2 &&
           x2 - x1 == (LONG)strlen((char *)value(text, MUIA_String_Contents));
}

void find_replace(void)
{
    struct doc *d = doc_current();

    if (*(char *)value(text, MUIA_String_Contents) && marked(d->editor))
        DoMethod(d->editor, MUIM_TextEditor_Replace, value(with, MUIA_String_Contents), 0);
    find_next();
}

/* From the top to the end, never the same place twice. */
LONG find_replace_all(void)
{
    struct doc *d = doc_current();
    Object *e = d->editor;
    LONG count = 0, x1, y1, x2, y2, line = 0, column = 0;
    LONG length = strlen((char *)value(with, MUIA_String_Contents));

    if (!*(char *)value(text, MUIA_String_Contents)) {
        find_open(TRUE);
        return 0;
    }
    set(e, MUIA_TextEditor_Quiet, TRUE);
    while (find(e, count ? 0 : MUIF_TextEditor_Search_FromTop)) {
        x1 = y1 = x2 = y2 = 0;
        if (!DoMethod(e, MUIM_TextEditor_BlockInfo, (IPTR)&x1, (IPTR)&y1, (IPTR)&x2, (IPTR)&y2) ||
            y1 < line || (y1 == line && x1 < column) ||
            !DoMethod(e, MUIM_TextEditor_Replace, value(with, MUIA_String_Contents), 0))
            break;
        count++;
        line = y1;
        column = x1 + length;
        set(e, MUIA_TextEditor_CursorY, line);
        set(e, MUIA_TextEditor_CursorX, column);
    }
    set(e, MUIA_TextEditor_Quiet, FALSE);
    gui_status(txt(MSG_STATUS_REPLACED), count);
    gui_position();
    return count;
}

/* ------------------------------------------------------- go to a line --- */

Object *goto_window(void)
{
    line_window = WindowObject,
        MUIA_Window_Title, (Tag)txt(MSG_GOTO_TITLE),
        MUIA_Window_ID, MAKE_ID('G', 'O', 'T', 'O'),
        WindowContents, VGroup,
            Child, HGroup,
                GroupFrame,
                MUIA_Background, MUII_GroupBack,
                Child, line_label = Label2(""),
                Child, line_number = StringObject,
                    StringFrame,
                    MUIA_String_MaxLen, 10,
                    MUIA_FixWidthTxt, (Tag)"0000000000",    /* room for the title, too */
                End,
            End,
            Child, HGroup,
                MUIA_Group_SameSize, TRUE,
                Child, push(MSG_GOTO_OK, ID_GOTO_OK),
                Child, push(MSG_PREFS_CANCEL, ID_GOTO_CANCEL),
            End,
        End,
    End;
    if (!line_window)
        return NULL;
    SetAttrs(line_number, MUIA_CycleChain, TRUE, MUIA_String_AdvanceOnCR, FALSE,
             MUIA_String_Accept, (Tag)"0123456789", TAG_DONE);
    DoMethod(line_window, MUIM_Notify, MUIA_Window_CloseRequest, TRUE,
             MUIV_Notify_Application, 2, MUIM_Application_ReturnID, ID_GOTO_CANCEL);
    DoMethod(line_number, MUIM_Notify, MUIA_String_Acknowledge, MUIV_EveryTime,
             MUIV_Notify_Application, 2, MUIM_Application_ReturnID, ID_GOTO_OK);
    return line_window;
}

void goto_open(void)
{
    static char label[64];

    snprintf(label, sizeof label, txt(MSG_GOTO_LINE),
             (long)value(doc_current()->editor, MUIA_MB5Editor_Lines));
    set(line_label, MUIA_Text_Contents, label);
    set(line_number, MUIA_String_Contents, "");
    set(line_window, MUIA_Window_Open, TRUE);
    set(line_window, MUIA_Window_ActiveObject, line_number);
}

/* A number behind the last line goes there. */
void goto_close(BOOL jump)
{
    LONG line = value(line_number, MUIA_String_Integer), last;
    struct doc *d;

    set(line_window, MUIA_Window_Open, FALSE);
    if (jump && line > 0) {
        d = doc_current();
        last = value(d->editor, MUIA_MB5Editor_Lines);
        doc_goto(d, line > last ? last : line, 1, FALSE);
    }
    set(win, MUIA_Window_Activate, TRUE);
}
