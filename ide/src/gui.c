/*
 * MUIBasic5 - main window: menus, toolbar, tabs, messages, status line.
 */
#include <stdarg.h>
#include <stdio.h>
#include <string.h>
#include <libraries/asl.h>
#include <libraries/gadtools.h>
#include <workbench/workbench.h>
#include "ide.h"
#include "mb5_lex.h"
#include "toolbar_images.h"

Object *gui_pages, *gui_titles, *gui_messages;
static Object *strip, *status, *position, *language, *target;
static char status_text[256], hint_text[256], position_text[160], target_text[160], title_text[160];

/* ------------------------------------------------------------- menus --- */

enum { MENU, ITEM, CHECK, RADIO, BAR, SUB, END_SUB };

static const struct entry {
    UBYTE kind;
    UBYTE off;                      /* there is nothing behind it yet */
    UWORD id;
    LONG  text;
    const char *key;
} entries[] = {
    {MENU,  0, 0,               MSG_MENU_PROJECT,      NULL},
    {SUB,   0, 0,               MSG_MENU_NEW,          NULL},
    {ITEM,  0, ID_NEW3,         MSG_MENU_NEW3,         "N"},
    {ITEM,  0, ID_NEW2,         MSG_MENU_NEW2,         "E"},
    {END_SUB, 0, 0,             0,                     NULL},
    {ITEM,  0, ID_OPEN,         MSG_MENU_OPEN,         "O"},
    {BAR,   0, 0,               0,                     NULL},
    {ITEM,  0, ID_SAVE,         MSG_MENU_SAVE,         "S"},
    {ITEM,  0, ID_SAVEAS,       MSG_MENU_SAVEAS,       "A"},
    {BAR,   0, 0,               0,                     NULL},
    {ITEM,  0, ID_QUIT,         MSG_MENU_QUIT,         "Q"},

    {MENU,  0, 0,               MSG_MENU_EDIT,         NULL},
    {ITEM,  0, ID_UNDO,         MSG_MENU_UNDO,         "Z"},
    {ITEM,  0, ID_REDO,         MSG_MENU_REDO,         "Y"},
    {BAR,   0, 0,               0,                     NULL},
    {ITEM,  0, ID_CUT,          MSG_MENU_CUT,          "X"},
    {ITEM,  0, ID_COPY,         MSG_MENU_COPY,         "C"},
    {ITEM,  0, ID_PASTE,        MSG_MENU_PASTE,        "V"},
    {BAR,   0, 0,               0,                     NULL},
    {ITEM,  0, ID_FIND,         MSG_MENU_FIND,         "F"},
    {ITEM,  0, ID_FINDNEXT,     MSG_MENU_FINDNEXT,     "G"},
    {ITEM,  0, ID_REPLACE,      MSG_MENU_REPLACE,      "H"},
    {BAR,   0, 0,               0,                     NULL},
    {ITEM,  0, ID_GOTO,         MSG_MENU_GOTO,         "L"},

    {MENU,  0, 0,               MSG_MENU_BUILD,        NULL},
    {ITEM,  0, ID_RUN,          MSG_MENU_RUN,          "R"},
    {BAR,   0, 0,               0,                     NULL},
    {RADIO, 0, ID_CPU,          MSG_MENU_COMPILE,      "0"},
    {RADIO, 0, ID_CPU + 1,      MSG_MENU_COMPILE,      "2"},
    {RADIO, 0, ID_CPU + 2,      MSG_MENU_COMPILE,      "3"},
    {RADIO, 0, ID_CPU + 3,      MSG_MENU_COMPILE,      "4"},
    {RADIO, 0, ID_CPU + 4,      MSG_MENU_COMPILE,      "6"},
    {CHECK, 0, ID_FPU,          MSG_MENU_FPU,          "U"},
    {BAR,   0, 0,               0,                     NULL},
    {ITEM,  0, ID_DEBUG,        MSG_MENU_DEBUG,        "D"},
    {ITEM,  0, ID_STOP,         MSG_MENU_STOP,         "1"},
    {ITEM,  0, ID_DIRECT,       MSG_MENU_DIRECT,       "I"},

    {MENU,  0, 0,               MSG_MENU_TOOLS,        NULL},
    {ITEM,  0, ID_FDCONVERT,    MSG_MENU_FDCONVERT,    "B"},
    {ITEM,  0, ID_QBASIC,       MSG_MENU_QBASIC,       "5"},
    {BAR,   0, 0,               0,                     NULL},
    {ITEM,  0, ID_MUIGUI,       MSG_MENU_MUIGUI,       "J"},
    {ITEM,  1, ID_REACTION,     MSG_MENU_REACTION,     "W"},
    {ITEM,  1, ID_GADTOOLS,     MSG_MENU_GADTOOLS,     "T"},

    {MENU,  0, 0,               MSG_MENU_PREFS,        NULL},
    {ITEM,  0, ID_PREFS,        MSG_MENU_PREFERENCES,  "P"},
    {BAR,   0, 0,               0,                     NULL},
    {ITEM,  0, ID_PREFS_SAVE,   MSG_MENU_PREFS_SAVE,   "K"},
    {ITEM,  0, ID_PREFS_SAVEAS, MSG_MENU_PREFS_SAVEAS, "+"},
    {ITEM,  0, ID_PREFS_LOAD,   MSG_MENU_PREFS_LOAD,   "-"},
    {BAR,   0, 0,               0,                     NULL},
    {ITEM,  0, ID_PREFS_MUI,    MSG_MENU_PREFS_MUI,    "M"},

    {MENU,  0, 0,               MSG_MENU_HELP,         NULL},
    {ITEM,  0, ID_MANUAL,       MSG_MENU_MANUAL,       "?"},
    {ITEM,  0, ID_COMMANDS,     MSG_MENU_COMMANDS,     "#"},
    {BAR,   0, 0,               0,                     NULL},
    {ITEM,  0, ID_ABOUT,        MSG_MENU_ABOUT,        "."},
    {ITEM,  0, ID_ABOUTMUI,     MSG_MENU_ABOUTMUI,     ","}
};

static const char *const cpus[] = {"MC68000", "MC68020", "MC68030", "MC68040", "MC68060"};
static char cpu_titles[5][48];

static Object *make_menus(void)
{
    Object *all = MenustripObject, End, *menu = NULL, *sub = NULL, *o;
    LONG i, place = 0, first = 0, in_sub;
    const char *text;

    for (i = 0; all && i < (LONG)(sizeof entries / sizeof *entries); i++) {
        const struct entry *e = &entries[i];

        text = txt(e->text);
        in_sub = sub != NULL;
        switch (e->kind) {
        case MENU:
            o = menu = MenuObject, MUIA_Menu_Title, (Tag)text, End;
            if (o)
                DoMethod(all, MUIM_Family_AddTail, (IPTR)o);
            place = first = 0;
            continue;
        case END_SUB:
            sub = NULL;
            continue;
        case BAR:
            o = MenuitemObject, MUIA_Menuitem_Title, (Tag)NM_BARLABEL, End;
            break;
        case SUB:
            o = sub = MenuitemObject, MUIA_Menuitem_Title, (Tag)text, End;
            break;
        case RADIO:
            if (!first)
                first = place;
            snprintf(cpu_titles[e->id - ID_CPU], sizeof cpu_titles[0], text,
                     cpus[e->id - ID_CPU]);
            o = MenuitemObject,
                MUIA_Menuitem_Title, (Tag)cpu_titles[e->id - ID_CPU],
                MUIA_Menuitem_Shortcut, (Tag)e->key,
                MUIA_Menuitem_Checkit, TRUE,
                MUIA_Menuitem_Checked, e->id == ID_CPU,
                MUIA_Menuitem_Exclude, (31 << first) & ~(1 << place),
                MUIA_UserData, e->id,
            End;
            break;
        default:
            o = MenuitemObject,
                MUIA_Menuitem_Title, (Tag)text,
                MUIA_Menuitem_Shortcut, (Tag)e->key,
                MUIA_Menuitem_Enabled, !e->off,
                MUIA_Menuitem_Checkit, e->kind == CHECK,
                MUIA_Menuitem_Toggle, e->kind == CHECK,
                MUIA_UserData, e->id,
            End;
        }
        if (o)
            DoMethod(in_sub ? sub : menu, MUIM_Family_AddTail, (IPTR)o);
        place += !in_sub;
    }
    return all;
}

static Object *item(ULONG id)
{
    return (Object *)DoMethod(strip, MUIM_FindUData, id);
}

void gui_target(int cpu, int fpu)
{
    int i;

    for (i = 0; i < 5; i++)
        set(item(ID_CPU + i), MUIA_Menuitem_Checked, i == cpu);
    set(item(ID_FPU), MUIA_Menuitem_Checked, fpu != 0);
    gui_position();
}

void gui_get_target(int *cpu, int *fpu)
{
    int i;

    *cpu = 0;
    for (i = 0; i < 5; i++)
        if (value(item(ID_CPU + i), MUIA_Menuitem_Checked))
            *cpu = i;
    *fpu = value(item(ID_FPU), MUIA_Menuitem_Checked) != 0;
}

/* ----------------------------------------------------------- toolbar --- */

static Object *button(int which, ULONG id, LONG help)
{
    Object *o = PixmapObject,
        ImageButtonFrame,
        MUIA_Background, MUII_ImageButtonBack,
        MUIA_InputMode, MUIV_InputMode_RelVerify,
        MUIA_ShortHelp, (Tag)txt(help),
        MUIA_FixWidth, PICTURE_SIZE, MUIA_FixHeight, PICTURE_SIZE,
        MUIA_Pixmap_Width, PICTURE_SIZE, MUIA_Pixmap_Height, PICTURE_SIZE,
        MUIA_Pixmap_Format, MUIV_Pixmap_Format_ARGB32,
        MUIA_Pixmap_Data, (Tag)picture[which],
    End;

    if (o)
        DoMethod(o, MUIM_Notify, MUIA_Pressed, FALSE,
                 MUIV_Notify_Application, 2, MUIM_Application_ReturnID, id);
    return o;
}

static Object *gap(void)
{
    return RectangleObject, MUIA_FixWidth, 6, End;
}

static Object *make_toolbar(void)
{
    return HGroup,
        Child, button(PIC_NEW, ID_NEW, MSG_HELP_NEW),
        Child, button(PIC_OPEN, ID_OPEN, MSG_HELP_OPEN),
        Child, button(PIC_SAVE, ID_SAVE, MSG_HELP_SAVE),
        Child, gap(),
        Child, button(PIC_UNDO, ID_UNDO, MSG_HELP_UNDO),
        Child, button(PIC_REDO, ID_REDO, MSG_HELP_REDO),
        Child, gap(),
        Child, button(PIC_CUT, ID_CUT, MSG_HELP_CUT),
        Child, button(PIC_COPY, ID_COPY, MSG_HELP_COPY),
        Child, button(PIC_PASTE, ID_PASTE, MSG_HELP_PASTE),
        Child, gap(),
        Child, button(PIC_FIND, ID_FIND, MSG_HELP_FIND),
        Child, gap(),
        Child, button(PIC_BUILD, ID_COMPILE, MSG_HELP_BUILD),
        Child, button(PIC_RUN, ID_RUN, MSG_HELP_RUN),
        Child, gap(),
        Child, button(PIC_HELP, ID_COMMANDS, MSG_HELP_COMMANDS),
        Child, HSpace(0),
    End;
}

/* ------------------------------------------------------------ window --- */

static Object *field(const char *widest)
{
    return TextObject,
        TextFrame,
        MUIA_Background, MUII_TextBack,
        MUIA_Text_SetMin, FALSE,
        MUIA_FixWidthTxt, (Tag)widest,
    End;
}

BOOL gui_open(void)
{
    static const char *head[4];
    static char widest[64];
    Object *(*const others[])(void) = {find_window, goto_window, new_window, prefs_window, commands_window,
                                       commands_text_window, debug_window, builder_window};
    Object *o;
    int i;

    head[0] = txt(MSG_LIST_FILE);
    head[1] = txt(MSG_LIST_LINE);
    head[2] = txt(MSG_LIST_MESSAGE);
    snprintf(widest, sizeof widest, txt(MSG_STATUS_POSITION), 88888L, 888L);
    strip = make_menus();
    gui_messages = ListObject,
        InputListFrame,
        MUIA_List_Format, (Tag)"BAR,P=\033r BAR,",
        MUIA_List_TitleArray, (Tag)head,
        MUIA_List_Title, TRUE,
        MUIA_List_ConstructHook, MUIV_List_ConstructHook_StringArray,
        MUIA_List_DestructHook, MUIV_List_DestructHook_StringArray,
        MUIA_List_DisplayHook, MUIV_List_DisplayHook_StringArray,
    End;
    win = WindowObject,
        MUIA_Window_Title, (Tag)MB5_NAME,
        MUIA_Window_ID, MAKE_ID('M', 'A', 'I', 'N'),
        MUIA_Window_Width, MUIV_Window_Width_Visible(75),
        MUIA_Window_Height, MUIV_Window_Height_Visible(80),
        MUIA_Window_Menustrip, (Tag)strip,
        WindowContents, VGroup,
            Child, make_toolbar(),
            Child, VGroup,
                MUIA_Weight, 400,
                Child, gui_pages = VGroup,
                    Child, gui_titles,
                End,
            End,
            Child, BalanceObject, End,
            Child, ListviewObject,
                MUIA_Weight, 80,
                MUIA_ShortHelp, (Tag)txt(MSG_LIST_HELP),
                MUIA_Listview_List, (Tag)gui_messages,
            End,
            Child, HGroup,
                Child, status = TextObject,
                    TextFrame,
                    MUIA_Background, MUII_TextBack,
                    MUIA_Text_SetMin, FALSE,
                    MUIA_Text_Shorten, MUIV_Text_Shorten_ElideRight,
                    MUIA_Text_Contents, (Tag)txt(MSG_STATUS_READY),
                End,
                Child, position = field(widest),
                Child, language = field("AmigaBASIC__"),
                Child, target = field("MC68060 + FPU_"),
            End,
        End,
    End;
    if (!win)
        return FALSE;
    DoMethod(win, MUIM_Notify, MUIA_Window_InputEvent, (IPTR)"help",
             MUIV_Notify_Application, 2, MUIM_Application_ReturnID, ID_COMMANDS_WORD);
    DoMethod(win, MUIM_Notify, MUIA_Window_CloseRequest, TRUE,
             (IPTR)app, 2, MUIM_Application_ReturnID, MUIV_Application_ReturnID_Quit);
    DoMethod(gui_messages, MUIM_Notify, MUIA_List_DoubleClick, TRUE,
             (IPTR)app, 2, MUIM_Application_ReturnID, ID_JUMP);
    DoMethod(gui_pages, MUIM_Notify, MUIA_Group_ActivePage, MUIV_EveryTime,
             (IPTR)app, 3, MUIM_CallHook, (IPTR)&docs_changed, 1);
    DoMethod(app, OM_ADDMEMBER, (IPTR)win);
    for (i = 0; i < (int)(sizeof others / sizeof *others); i++)
        if ((o = others[i]()))
            DoMethod(app, OM_ADDMEMBER, (IPTR)o);
        else
            return FALSE;
    return TRUE;
}

/* ------------------------------------------------------- status line --- */

void gui_status(const char *format, ...)
{
    va_list args;

    va_start(args, format);
    vsnprintf(status_text, sizeof status_text, format, args);
    va_end(args);
    *hint_text = '\0';
    set(status, MUIA_Text_Contents, status_text);
}

void gui_hint(const char *text)
{
    if (!*text && !*hint_text)
        return;
    snprintf(hint_text, sizeof hint_text, "%s", text);
    set(status, MUIA_Text_Contents, *hint_text ? hint_text : status_text);
}

const char *gui_hint_text(void) { return hint_text; }

const char *gui_status_text(void) { return status_text; }

static void show(Object *o, char *old, size_t size, const char *text)
{
    if (strcmp(old, text)) {
        snprintf(old, size, "%s", text);
        set(o, MUIA_Text_Contents, old);
    }
}

void gui_position(void)
{
    struct doc *d = doc_current();
    char text[160];
    int cpu, fpu, dialect;

    if (!d || !win)
        return;
    snprintf(text, sizeof text, txt(MSG_STATUS_POSITION),
             (long)value(d->editor, MUIA_TextEditor_CursorY) + 1,
             (long)value(d->editor, MUIA_TextEditor_CursorX) + 1);
    show(position, position_text, sizeof position_text, text);
    gui_get_target(&cpu, &fpu);
    snprintf(text, sizeof text, "%s%s", cpus[cpu], fpu ? " + FPU" : "");
    show(target, target_text, sizeof target_text, text);
    dialect = build_dialect(d);
    set(language, MUIA_Text_Contents, dialect == MB5_ACE ? "ACE"
        : dialect == MB5_MB5 ? "MUIBasic5"
        : dialect == MB5_QBASIC ? "QuickBASIC" : "AmigaBASIC");
    snprintf(text, sizeof text, "%s - %s%s", MB5_NAME, d->name, doc_changed(d) ? " *" : "");
    if (strcmp(text, title_text)) {
        strcpy(title_text, text);
        set(win, MUIA_Window_Title, title_text);
    }
}

/* ---------------------------------------------------- file requester --- */

static BOOL is_drawer(const char *path)
{
    BPTR lock = Lock((CONST_STRPTR)path, ACCESS_READ);
    struct FileInfoBlock *info = AllocDosObject(DOS_FIB, NULL);
    BOOL drawer = lock && info && Examine(lock, info) && info->fib_DirEntryType > 0;

    if (info)
        FreeDosObject(DOS_FIB, info);
    UnLock(lock);
    return drawer;
}

/* With more, several files can be chosen: it is called for each of them. */
BOOL gui_file(char *path, LONG title, BOOL save, const char *pattern,
              void (*more)(const char *path))
{
    struct FileRequester *r;
    char drawer[PATH_SIZE];
    const char *file = "";
    BOOL good = FALSE;
    LONG i;

    strcpy(drawer, path);
    if (!is_drawer(path)) {
        *PathPart((STRPTR)drawer) = '\0';
        file = (const char *)FilePart((STRPTR)path);
    }
    r = MUI_AllocAslRequestTags(ASL_FileRequest,
        ASLFR_Window, value(win, MUIA_Window_Window),
        ASLFR_TitleText, (Tag)txt(title),
        ASLFR_InitialDrawer, (Tag)drawer,
        ASLFR_InitialFile, (Tag)file,
        ASLFR_InitialPattern, (Tag)pattern,
        ASLFR_DoPatterns, TRUE,
        ASLFR_DoSaveMode, save,
        ASLFR_DoMultiSelect, more != NULL,
        ASLFR_RejectIcons, TRUE,
        TAG_DONE);
    if (!r)
        return FALSE;
    set(app, MUIA_Application_Sleep, TRUE);
    if (MUI_AslRequestTags(r, TAG_DONE) && strlen((char *)r->fr_Drawer) < PATH_SIZE) {
        strcpy(path, (char *)r->fr_Drawer);
        if (more && r->fr_NumArgs) {
            for (i = 0; i < r->fr_NumArgs; i++) {
                strcpy(path, (char *)r->fr_Drawer);
                if (AddPart((STRPTR)path, r->fr_ArgList[i].wa_Name, PATH_SIZE))
                    more(path);
            }
            good = TRUE;
        } else if (*r->fr_File) {
            good = AddPart((STRPTR)path, r->fr_File, PATH_SIZE);
            if (good && more)
                more(path);
        }
    }
    set(app, MUIA_Application_Sleep, FALSE);
    MUI_FreeAslRequest(r);
    return good;
}
