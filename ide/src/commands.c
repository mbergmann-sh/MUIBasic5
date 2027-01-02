/*
 * MUIBasic5 - list of all commands, and a window with the syntax of one.
 *
 * The texts are in Help/commands.english and so on beside the program:
 *     @WORD           starts an entry
 *     >syntax         one line for each way to write it
 *     text            what it does, until the next entry
 */
#include <stdio.h>
#include <string.h>
#include "ide.h"

#define MOST 400

static Object *window, *list, *filter, *text_window, *text, *ok;
static BOOL by_help;                             /* the Help key opened the list */
static char *data;
static const char *names[MOST];
static char *bodies[MOST];
static LONG count;
static char title[80];

Object *commands_window(void)
{
    window = WindowObject,
        MUIA_Window_Title, (Tag)txt(MSG_COMMANDS_TITLE),
        MUIA_Window_ID, MAKE_ID('C', 'M', 'D', 'S'),
        MUIA_Window_Width, MUIV_Window_Width_Visible(25),
        MUIA_Window_Height, MUIV_Window_Height_Visible(50),
        WindowContents, VGroup,
            Child, ListviewObject,
                MUIA_CycleChain, TRUE,
                MUIA_ShortHelp, (Tag)txt(MSG_COMMANDS_HINT),
                MUIA_Listview_List, (Tag)(list = ListObject, InputListFrame, End),
            End,
            Child, HGroup,
                Child, Label2(txt(MSG_COMMANDS_FILTER)),
                Child, filter = String(NULL, 32),
            End,
        End,
    End;
    if (!window)
        return NULL;
    set(filter, MUIA_CycleChain, TRUE);
    set(filter, MUIA_String_AttachedList, list);         /* for the cursor keys */
    DoMethod(window, MUIM_Notify, MUIA_Window_CloseRequest, TRUE,
             MUIV_Notify_Self, 3, MUIM_Set, MUIA_Window_Open, FALSE);
    DoMethod(filter, MUIM_Notify, MUIA_String_Contents, MUIV_EveryTime,
             MUIV_Notify_Application, 2, MUIM_Application_ReturnID, ID_COMMANDS_FILTER);
    DoMethod(list, MUIM_Notify, MUIA_List_Active, MUIV_EveryTime,
             MUIV_Notify_Application, 2, MUIM_Application_ReturnID, ID_COMMANDS_SHOW);
    return window;
}

Object *commands_text_window(void)
{
    text_window = WindowObject,
        MUIA_Window_Title, (Tag)txt(MSG_COMMANDS_TITLE),
        MUIA_Window_ID, MAKE_ID('C', 'M', 'D', 'T'),
        MUIA_Window_Width, MUIV_Window_Width_Visible(45),
        MUIA_Window_Height, MUIV_Window_Height_Visible(30),
        WindowContents, VGroup,
            Child, ListviewObject,
                MUIA_Listview_Input, FALSE,
                MUIA_Listview_List, (Tag)(text = FloattextObject,
                    ReadListFrame,
                    MUIA_Background, MUII_ReadListBack,
                End),
            End,
            Child, HGroup,
                Child, HSpace(0),
                Child, ok = SimpleButton(txt(MSG_COMMANDS_OK)),
                Child, HSpace(0),
            End,
        End,
    End;
    if (text_window) {
        set(ok, MUIA_CycleChain, TRUE);
        DoMethod(ok, MUIM_Notify, MUIA_Pressed, FALSE,
                 MUIV_Notify_Application, 2, MUIM_Application_ReturnID, ID_COMMANDS_OK);
        DoMethod(text_window, MUIM_Notify, MUIA_Window_CloseRequest, TRUE,
                 MUIV_Notify_Self, 3, MUIM_Set, MUIA_Window_Open, FALSE);
    }
    return text_window;
}

/* Cuts the file into entries. */
static BOOL load(BOOL quiet)
{
    static BOOL missing;
    char path[PATH_SIZE], *s;
    LONG size;

    if (data)
        return TRUE;
    if (quiet && missing)                        /* not again for every word */
        return FALSE;
    own_path(path, txt(MSG_COMMANDS_FILE));
    if (!(data = read_file(path, &size))) {
        own_path(path, "Help/commands.english");
        data = read_file(path, &size);
    }
    if (!data) {
        missing = TRUE;
        if (quiet)
            return FALSE;
        ask(MSG_REQ_OK, txt(MSG_REQ_NOCOMMANDS), path);
        return FALSE;
    }
    for (s = data; *s && count < MOST; ) {
        if (*s == '@') {
            if (s > data)
                s[-1] = '\0';                    /* end of the text before */
            names[count] = s + 1;
            s = strchr(s, '\n');
            if (!s)
                break;
            *s++ = '\0';
            bodies[count++] = s;
        } else {
            s = strchr(s, '\n');
            if (!s)
                break;
            s++;
        }
    }
    return TRUE;
}

static BOOL starts_with(const char *name, const char *start)
{
    return !Strnicmp((CONST_STRPTR)name, (CONST_STRPTR)start, strlen(start));
}

void commands_filter(void)
{
    const char *start = (const char *)value(filter, MUIA_String_Contents);
    LONG i;

    set(list, MUIA_List_Quiet, TRUE);
    DoMethod(list, MUIM_List_Clear);
    for (i = 0; i < count; i++)
        if (starts_with(names[i], start))
            DoMethod(list, MUIM_List_InsertSingle, (IPTR)names[i], MUIV_List_Insert_Bottom);
    set(list, MUIA_List_Quiet, FALSE);
}

static void open_list(void)
{
    if (!value(list, MUIA_List_Entries))
        commands_filter();
    set(window, MUIA_Window_Open, TRUE);
    set(window, MUIA_Window_ActiveObject, filter);
}

void commands_open(void)
{
    if (!load(FALSE))
        return;
    by_help = FALSE;
    open_list();
}

/* Behind the Help key both windows go, unless the list was open before. */
void commands_ok(void)
{
    set(text_window, MUIA_Window_Open, FALSE);
    if (by_help) {
        set(window, MUIA_Window_Open, FALSE);
        set(win, MUIA_Window_Activate, TRUE);
    }
}

/* The syntax stands out; > at the start of a line goes away. */
static void show(LONG i)
{
    static char shown[4096];
    const char *s = bodies[i];
    LONG n = 0;
    BOOL syntax;

    while (*s && n < (LONG)sizeof shown - 8) {
        syntax = *s == '>';
        if (syntax) {
            s++;
            n += snprintf(shown + n, sizeof shown - n, "\033b");
        }
        while (*s && *s != '\n' && n < (LONG)sizeof shown - 8)
            shown[n++] = *s++;
        if (syntax)
            n += snprintf(shown + n, sizeof shown - n, "\033n");
        if (*s == '\n') {
            shown[n++] = '\n';
            if (syntax && s[1] != '>')
                shown[n++] = '\n';
            s++;
        }
    }
    shown[n] = '\0';
    snprintf(title, sizeof title, "%s: %s", txt(MSG_COMMANDS_TITLE), names[i]);
    set(text_window, MUIA_Window_Title, title);
    set(text, MUIA_Floattext_Text, shown);
    set(text_window, MUIA_Window_Open, TRUE);
    set(text_window, MUIA_Window_ActiveObject, ok);      /* for RETURN */
}

void commands_show(void)
{
    char *name = NULL;
    LONG i;

    DoMethod(list, MUIM_List_GetEntry, MUIV_List_GetEntry_Active, (IPTR)&name);
    for (i = 0; name && i < count; i++)
        if (names[i] == name)
            show(i);
}

/* Any other word only opens the list. */
void commands_word(const char *word)
{
    LONG i;

    if (!load(FALSE))
        return;
    if (!value(window, MUIA_Window_Open))
        by_help = TRUE;
    for (i = 0; i < count && Stricmp((CONST_STRPTR)names[i], (CONST_STRPTR)word); i++)
        ;
    if (i == count) {
        open_list();
        return;
    }
    DoMethod(filter, MUIM_NoNotifySet, MUIA_String_Contents, (IPTR)"");
    commands_filter();                           /* all of them, in the same order */
    open_list();
    DoMethod(list, MUIM_NoNotifySet, MUIA_List_Active, i);
    DoMethod(list, MUIM_List_Jump, MUIV_List_Jump_Active);
    show(i);
}

const char *commands_syntax(const char *word)
{
    static char line[256];
    const char *s;
    LONG i, n = 0;

    *line = '\0';
    if (!*word || !load(TRUE))
        return line;
    for (i = 0; i < count && Stricmp((CONST_STRPTR)names[i], (CONST_STRPTR)word); i++)
        ;
    for (s = i < count ? bodies[i] : ""; *s == '>'; ) {
        if (n && n < (LONG)sizeof line - 8)
            n += snprintf(line + n, sizeof line - n, "  |  ");
        for (s++; *s && *s != '\n'; s++)
            if (n < (LONG)sizeof line - 1)
                line[n++] = *s;
        line[n] = '\0';
        if (*s)
            s++;
    }
    return line;
}

void commands_exit(void)
{
    FreeVec(data);
    data = NULL;
}
