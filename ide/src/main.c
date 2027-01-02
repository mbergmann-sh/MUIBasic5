/*
 * MUIBasic5 - main program of the IDE.
 *
 *   MUIBasic5 [FILE ...]
 */
#include <stdarg.h>
#include <stdio.h>
#include <string.h>
#include <workbench/startup.h>
#include <proto/icon.h>
#include "ide.h"

struct Library *MUIMasterBase;
Object *app, *win;

/* Needs -Wl,-u,___stkinit, see the Makefile. MUI 5 wants at least 32000. */
unsigned long __stack = 65536;

static const char version[] = "$VER: " MB5_NAME " " MB5_VERSION " (" MB5_DATE ")";

IPTR value(Object *o, ULONG attribute)
{
    IPTR v = 0;

    get(o, attribute, &v);
    return v;
}

LONG ask(LONG gadgets, const char *format, ...)
{
    static char text[2048];
    va_list args;

    va_start(args, format);
    vsnprintf(text, sizeof text, format, args);
    va_end(args);
    return MUI_Request(app, win, 0, NULL, txt(gadgets), (CONST_STRPTR)"%s", (Tag)text);
}

void own_path(char *path, const char *name)
{
    BPTR lock = GetProgramDir();

    if (!lock || !NameFromLock(lock, (STRPTR)path, PATH_SIZE))
        strcpy(path, "PROGDIR:");
    AddPart((STRPTR)path, (CONST_STRPTR)name, PATH_SIZE);
}

void tool_path(char *path)
{
#ifdef MB5_040
    BPTR lock;

    own_path(path, "mb5'040");
    lock = Lock((CONST_STRPTR)path, ACCESS_READ);
    if (lock) {
        UnLock(lock);
        return;
    }
#endif
    own_path(path, "mb5");
}

static void manual(void)
{
    char path[PATH_SIZE], command[PATH_SIZE + 32];
    BPTR lock;

    own_path(path, txt(MSG_MANUAL_FILE));
    if (!(lock = Lock((CONST_STRPTR)path, ACCESS_READ))) {
        own_path(path, "Help/MUIBasic5.english.guide");
        lock = Lock((CONST_STRPTR)path, ACCESS_READ);
    }
    if (!lock) {
        ask(MSG_REQ_OK, "%s", txt(MSG_REQ_NOMANUAL));
        return;
    }
    UnLock(lock);
    snprintf(command, sizeof command, "SYS:Utilities/MultiView \"%s\"", path);
    run_program(command, "MultiView", "");
}

static void edit(const char *command)
{
    struct doc *d = doc_current();

    if (d)
        DoMethod(d->editor, MUIM_TextEditor_ARexxCmd, (IPTR)command);
}

/* Another file has the name of the program: takes one from the user. */
static BOOL other_name(struct doc *d, char *to)
{
    BPTR lock;

    while (!build_may_replace(to)) {
        if (ask(MSG_REQ_INTHEWAY_GADS, txt(MSG_REQ_INTHEWAY),
                (char *)FilePart((STRPTR)to)) != 1)
            return FALSE;
        if (strlen(to) < PATH_SIZE - 5)
            strcat(to, ".exe");
        do {
            if (!gui_file(to, MSG_ASL_PROGRAM, TRUE, "#?", NULL))
                return FALSE;
            lock = build_may_replace(to) ? Lock((CONST_STRPTR)to, ACCESS_READ) : 0;
            if (lock)
                UnLock(lock);
        } while (lock && ask(MSG_REQ_OVERWRITE_GADS, txt(MSG_REQ_OVERWRITE),
                             (char *)FilePart((STRPTR)to)) != 1);
    }
    strcpy(d->program, to);                      /* the next time without asking */
    return TRUE;
}

/* Writes the program beside its text. */
static void compile(struct doc *d)
{
    char to[PATH_SIZE];

    if (!*d->path) {
        if (ask(MSG_REQ_OK, "%s", txt(MSG_REQ_SAVEFIRST)) < 0 || !doc_save(d))
            return;
    }
    build_target_name(d, to);
    if (!build_working() && !build_may_replace(to) && !other_name(d, to))
        return;
    if (!build_compile(d, to))
        ask(MSG_REQ_OK, "%s", gui_status_text());
}

static BOOL open_any(const char *path)
{
    return builder_is_file(path) ? builder_open(path) : doc_open(path) != NULL;
}

static void open_file(const char *path)
{
    if (!open_any(path))
        ask(MSG_REQ_OK, "%s", gui_status_text());
}

static void convert_file(const char *path)
{
    if (!convert_qbasic(path))
        ask(MSG_REQ_OK, "%s", gui_status_text());
}

void handle(ULONG id)
{
    struct doc *d = doc_current();
    char path[PATH_SIZE];
    int cpu, fpu;

    if (!d)
        return;
    switch (id) {
    case ID_NEW:        new_open(0); break;
    case ID_NEW3:       new_open(3); break;
    case ID_NEW2:       new_open(2); break;
    case ID_NEW_OK:     new_make(); break;
    case ID_NEW_CANCEL: new_close(); break;
    case ID_OPEN:
        doc_directory(d, path);
        gui_file(path, MSG_ASL_OPEN, FALSE, "~(#?.info)", open_file);
        break;
    case ID_SAVE:       doc_save(d); break;
    case ID_SAVEAS:     doc_save_as(d); break;
    case ID_UNDO:       edit("UNDO"); break;
    case ID_REDO:       edit("REDO"); break;
    case ID_CUT:        edit("CUT"); break;
    case ID_COPY:       edit("COPY"); break;
    case ID_PASTE:      edit("PASTE"); break;
    case ID_FIND:       find_open(FALSE); break;
    case ID_REPLACE:    find_open(TRUE); break;
    case ID_FINDNEXT: case ID_FIND_NEXT: find_next(); break;
    case ID_FIND_REPLACE: find_replace(); break;
    case ID_FIND_ALL:   find_replace_all(); break;
    case ID_GOTO:       goto_open(); break;
    case ID_GOTO_OK:    goto_close(TRUE); break;
    case ID_GOTO_CANCEL: goto_close(FALSE); break;
    case ID_RUN:
        if (!build_compile(d, NULL))
            ask(MSG_REQ_OK, "%s", gui_status_text());
        break;
    case ID_COMPILE:    compile(d); break;
    case ID_CPU: case ID_CPU + 1: case ID_CPU + 2: case ID_CPU + 3: case ID_CPU_LAST:
        gui_get_target(&cpu, &fpu);
        gui_target(id - ID_CPU, fpu && id != ID_CPU);
        compile(d);
        break;
    case ID_FPU:        gui_position(); break;
    case ID_DIRECT:     build_direct(d); break;
    case ID_FDCONVERT:
        doc_directory(d, path);
        gui_file(path, MSG_ASL_FD, FALSE, "#?.fd", build_convert);
        break;
    case ID_QBASIC:
        doc_directory(d, path);
        gui_file(path, MSG_ASL_QBASIC, FALSE, "#?.bas", convert_file);
        break;
    case ID_PREFS:      prefs_open(); break;
    case ID_PREFS_WIN_SAVE: case ID_PREFS_SAVE: prefs_save(); break;
    case ID_PREFS_WIN_USE: prefs_use(); break;
    case ID_PREFS_WIN_CANCEL: prefs_cancel(); break;
    case ID_PREFS_WIN_COLOURS: prefs_colours(); break;
    case ID_PREFS_SAVEAS: prefs_save_as(); break;
    case ID_PREFS_LOAD: prefs_load(); break;
    case ID_PREFS_MUI:  DoMethod(app, MUIM_Application_OpenConfigWindow, 0, 0); break;
    case ID_MANUAL:     manual(); break;
    case ID_COMMANDS:   commands_open(); break;
    case ID_COMMANDS_FILTER: commands_filter(); break;
    case ID_COMMANDS_SHOW: commands_show(); break;
    case ID_COMMANDS_OK: commands_ok(); break;
    case ID_COMMANDS_WORD:
        commands_word((const char *)value(doc_current()->editor, MUIA_MB5Editor_WordHere));
        break;
    case ID_ABOUT:      ask(MSG_REQ_OK, txt(MSG_REQ_ABOUT), MB5_VERSION, MB5_DATE); break;
    case ID_ABOUTMUI:   DoMethod(app, MUIM_Application_AboutMUI, (IPTR)win); break;
    case ID_MUIGUI:     builder_handle(id); break;
    case ID_JUMP:       build_jump(-1); break;
    case ID_STOP:
        DoMethod(d->editor, MUIM_MB5Editor_ToggleStop,
                 value(d->editor, MUIA_TextEditor_CursorY) + 1);
        break;
    case ID_DEBUG:
        debug_open();
        if (!debug_run(d))
            ask(MSG_REQ_OK, "%s", gui_status_text());
        break;
    case ID_DEBUG_GO:
        if (!debug_run(d))
            ask(MSG_REQ_OK, "%s", gui_status_text());
        break;
    case ID_DEBUG_STEP: case ID_DEBUG_OVER: case ID_DEBUG_OUT: case ID_DEBUG_PAUSE:
    case ID_DEBUG_END:  debug_command(id); break;
    case ID_DEBUG_JUMP: debug_jump(); break;
    default:            builder_handle(id); break;
    }
}

/* From the Shell names of files, from the Workbench icons. */
static void open_arguments(int argc, char **argv)
{
    struct WBStartup *wb = (struct WBStartup *)argv;
    char path[PATH_SIZE];
    int i;

    if (argc) {
        for (i = 1; i < argc; i++)
            open_any(argv[i]);
        return;
    }
    for (i = 1; i < wb->sm_NumArgs; i++)
        if (NameFromLock(wb->sm_ArgList[i].wa_Lock, (STRPTR)path, sizeof path) &&
            AddPart((STRPTR)path, wb->sm_ArgList[i].wa_Name, sizeof path))
            open_any(path);
}

static void loop(void)
{
    ULONG sigs = 0;
    LONG id;

    for (;;) {
        id = DoMethod(app, MUIM_Application_NewInput, (IPTR)&sigs);
        if (id == MUIV_Application_ReturnID_Quit || id == ID_QUIT) {
            if (value(app, MUIA_Application_ForceQuit))
                return;
            if (builder_may_quit() && docs_may_quit()) {
                if (debug_may_quit())
                    return;
                ask(MSG_REQ_OK, "%s", gui_status_text());
            }
        } else if (id > 0) {
            handle(id);
        }
        if (sigs) {
            sigs = Wait(sigs | SIGBREAKF_CTRL_C | build_signal() | debug_signal());
            if (sigs & build_signal())
                build_done();
            if (sigs & debug_signal())
                debug_event(sigs);
            if (sigs & SIGBREAKF_CTRL_C)
                return;
        }
    }
}

int main(int argc, char **argv)
{
    static CONST_STRPTR classes[] = {(CONST_STRPTR)"TextEditor.mcc", NULL};
    struct DiskObject *icon;
    char path[PATH_SIZE];
    int code = RETURN_FAIL;

    MUIMasterBase = OpenLibrary((CONST_STRPTR)MUIMASTER_NAME, MUIMASTER_VMIN);
    if (!MUIMasterBase)
        return RETURN_FAIL;
    locale_open();
    own_path(path, MB5_NAME);
    icon = GetDiskObject((STRPTR)path);
    if (mb5editor_init() && docs_init() && build_init() && debug_init()) {
        app = ApplicationObject,
            MUIA_Application_Title,       (Tag)MB5_NAME,
            MUIA_Application_Version,     (Tag)version,
            MUIA_Application_Author,      (Tag)"Michael Bergmann",
            MUIA_Application_Copyright,   (Tag)"2027 Michael Bergmann, Apache 2.0",
            MUIA_Application_Description, (Tag)"BASIC",
            MUIA_Application_Base,        (Tag)"MUIBASIC5",
            MUIA_Application_UsedClasses, (Tag)classes,
            MUIA_Application_Commands,    (Tag)rexx_commands,
            icon ? MUIA_Application_DiskObject : TAG_IGNORE, (Tag)icon,
        End;
        if (app && gui_open()) {
            prefs_start();
            doc_add("", "", FALSE);
            open_arguments(argc, argv);
            set(win, MUIA_Window_Open, TRUE);
            doc_show(doc_current());
            if (value(win, MUIA_Window_Open)) {
                code = RETURN_OK;
                loop();
            }
            set(win, MUIA_Window_Open, FALSE);
            builder_close();
        }
        if (app)
            MUI_DisposeObject(app);
    }
    debug_exit();
    build_exit();
    commands_exit();
    builder_exit();
    rexx_exit();
    docs_exit();
    mb5editor_exit();
    if (icon)
        FreeDiskObject(icon);
    locale_close();
    CloseLibrary(MUIMasterBase);
    return code;
}
