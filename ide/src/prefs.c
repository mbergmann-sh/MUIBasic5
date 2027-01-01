/*
 * MUIBasic5 - preferences. The gadgets of the window hold the values; MUI
 * writes them to a file and reads them again (MUIA_ObjectID).
 */
#include <stdio.h>
#include <string.h>
#include <libraries/asl.h>
#include "ide.h"
#include "mb5_lex.h"

static Object *window, *author, *company, *email, *cpu, *fpu, *level, *dialect, *path;

static Object *text_field(ULONG id, LONG size)
{
    return StringObject,
        StringFrame,
        MUIA_CycleChain, TRUE,
        MUIA_ObjectID, id,
        MUIA_String_MaxLen, size,
    End;
}

static Object *choice(ULONG id, const char *const *entries)
{
    return CycleObject,
        ButtonFrame,
        MUIA_Background, MUII_ButtonBack,
        MUIA_InputMode, MUIV_InputMode_RelVerify,
        MUIA_CycleChain, TRUE,
        MUIA_Font, MUIV_Font_Button,
        MUIA_ObjectID, id,
        MUIA_Cycle_Entries, (Tag)entries,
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

Object *prefs_window(void)
{
    static const char *const cpus[] = {"MC68000", "MC68020", "MC68030", "MC68040", "MC68060",
                                       NULL};
    static const char *levels[4], *dialects[5];

    levels[0] = txt(MSG_PREFS_OPT0);
    levels[1] = txt(MSG_PREFS_OPT1);
    levels[2] = txt(MSG_PREFS_OPT2);
    dialects[0] = txt(MSG_PREFS_DIALECT_AUTO);
    dialects[1] = "AmigaBASIC";
    dialects[2] = "ACE";
    dialects[3] = "MUIBasic5";
    window = WindowObject,
        MUIA_Window_Title, (Tag)txt(MSG_PREFS_TITLE),
        MUIA_Window_ID, MAKE_ID('P', 'R', 'E', 'F'),
        WindowContents, VGroup,
            Child, ColGroup(2),
                GroupFrameT(txt(MSG_PREFS_AUTHOR)),
                Child, Label2(txt(MSG_PREFS_NAME)),
                Child, author = text_field(MAKE_ID('N', 'A', 'M', 'E'), 80),
                Child, Label2(txt(MSG_PREFS_COMPANY)),
                Child, company = text_field(MAKE_ID('C', 'O', 'M', 'P'), 80),
                Child, Label2(txt(MSG_PREFS_EMAIL)),
                Child, email = text_field(MAKE_ID('M', 'A', 'I', 'L'), 80),
            End,
            Child, ColGroup(2),
                GroupFrameT(txt(MSG_PREFS_COMPILER)),
                Child, Label1(txt(MSG_PREFS_CPU)),
                Child, cpu = choice(MAKE_ID('C', 'P', 'U', ' '), cpus),
                Child, Label1(txt(MSG_PREFS_FPU)),
                Child, HGroup, Child, fpu = CheckMark(FALSE), Child, HSpace(0), End,
                Child, Label1(txt(MSG_PREFS_OPTIMISE)),
                Child, level = choice(MAKE_ID('O', 'P', 'T', 'I'), levels),
                Child, Label1(txt(MSG_PREFS_DIALECT)),
                Child, dialect = choice(MAKE_ID('D', 'I', 'A', 'L'), dialects),
            End,
            Child, ColGroup(2),
                GroupFrameT(txt(MSG_PREFS_FILES)),
                Child, Label2(txt(MSG_PREFS_PATH)),
                Child, PopaslObject,
                    MUIA_Popasl_Type, ASL_FileRequest,
                    MUIA_Popstring_String, (Tag)(path =
                        text_field(MAKE_ID('P', 'A', 'T', 'H'), PATH_SIZE - 120)),
                    MUIA_Popstring_Button, (Tag)PopButton(MUII_PopDrawer),
                    ASLFR_DrawersOnly, TRUE,
                End,
            End,
            Child, VSpace(0),
            Child, HGroup,
                MUIA_Group_SameSize, TRUE,
                Child, push(MSG_PREFS_SAVE, ID_PREFS_WIN_SAVE),
                Child, push(MSG_PREFS_USE, ID_PREFS_WIN_USE),
                Child, push(MSG_PREFS_CANCEL, ID_PREFS_WIN_CANCEL),
            End,
        End,
    End;
    if (!window)
        return NULL;
    set(fpu, MUIA_ObjectID, MAKE_ID('F', 'P', 'U', ' '));
    set(fpu, MUIA_CycleChain, TRUE);
    set(cpu, MUIA_Cycle_Active, MB5_DEFAULT_CPU);
    set(level, MUIA_Cycle_Active, 1);
    DoMethod(window, MUIM_Notify, MUIA_Window_CloseRequest, TRUE,
             MUIV_Notify_Application, 2, MUIM_Application_ReturnID, ID_PREFS_WIN_CANCEL);
    return window;
}

int prefs_cpu(void) { return (int)value(cpu, MUIA_Cycle_Active); }
int prefs_fpu(void) { return prefs_cpu() && value(fpu, MUIA_Selected); }
int prefs_level(void) { return (int)value(level, MUIA_Cycle_Active); }

int prefs_dialect(void)
{
    static const int dialects[] = {0, MB5_AMIGABASIC, MB5_ACE, MB5_MB5};

    return dialects[value(dialect, MUIA_Cycle_Active) & 3];
}

const char *prefs_author(void) { return (const char *)value(author, MUIA_String_Contents); }
const char *prefs_company(void) { return (const char *)value(company, MUIA_String_Contents); }
const char *prefs_email(void) { return (const char *)value(email, MUIA_String_Contents); }
const char *prefs_path(void) { return (const char *)value(path, MUIA_String_Contents); }

static void apply(void)
{
    gui_target(prefs_cpu(), prefs_fpu());
    docs_dialect();
}

static void shut(void)
{
    set(window, MUIA_Window_Open, FALSE);
}

/* Before the first text is there. */
void prefs_start(void)
{
    DoMethod(app, MUIM_Application_Load, MUIV_Application_Load_ENV);
    gui_target(prefs_cpu(), prefs_fpu());
}

void prefs_open(void)
{
    set(window, MUIA_Window_Open, TRUE);
}

void prefs_use(void)
{
    shut();
    DoMethod(app, MUIM_Application_Save, MUIV_Application_Save_ENV);
    apply();
}

void prefs_save(void)
{
    prefs_use();
    DoMethod(app, MUIM_Application_Save, MUIV_Application_Save_ENVARC);
    gui_status("%s", txt(MSG_STATUS_PREFS_SAVED));
}

void prefs_cancel(void)
{
    shut();
    DoMethod(app, MUIM_Application_Load, MUIV_Application_Load_ENV);
}

void prefs_save_as(void)
{
    char file[PATH_SIZE];
    LONG n;

    snprintf(file, sizeof file, "%s", prefs_path());
    AddPart((STRPTR)file, (CONST_STRPTR)"MUIBasic5.prefs", sizeof file);
    if (!gui_file(file, MSG_ASL_PREFS_SAVE, TRUE, "#?.prefs", NULL))
        return;
    n = strlen(file);
    if ((n < 6 || Stricmp((CONST_STRPTR)file + n - 6, (CONST_STRPTR)".prefs")) &&
        n < PATH_SIZE - 7)
        strcat(file, ".prefs");
    prefs_write(file);
}

void prefs_write(const char *file)
{
    DoMethod(app, MUIM_Application_Save, (IPTR)file);
    gui_status(txt(MSG_STATUS_SAVED), (char *)FilePart((CONST_STRPTR)file));
}

void prefs_read(const char *file)
{
    DoMethod(app, MUIM_Application_Load, (IPTR)file);
    apply();
    gui_status(txt(MSG_STATUS_LOADED), (char *)FilePart((CONST_STRPTR)file));
}

void prefs_load(void)
{
    char file[PATH_SIZE];

    snprintf(file, sizeof file, "%s", prefs_path());
    AddPart((STRPTR)file, (CONST_STRPTR)"", sizeof file);
    if (gui_file(file, MSG_ASL_PREFS_LOAD, FALSE, "#?.prefs", NULL))
        prefs_read(file);
}
