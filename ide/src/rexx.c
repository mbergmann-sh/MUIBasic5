/*
 * MUIBasic5 - commands of the ARexx port MUIBASIC5.1. None of them opens a
 * requester, so a script never waits for a user.
 *
 * QUIT, HIDE, SHOW, INFO and HELP are made by MUI.
 */
#include <stdio.h>
#include <string.h>
#include "ide.h"
#include "mb5_lex.h"

static char answer[1024];
static char *long_answer;

static ULONG reply(const char *text)
{
    set(app, MUIA_Application_RexxString, text);
    return RETURN_OK;
}

static ULONG reply_number(LONG n)
{
    snprintf(answer, sizeof answer, "%ld", (long)n);
    return reply(answer);
}

#define COMMAND(name) \
    static ULONG name##_function(struct Hook *h __asm__("a0"), Object *o __asm__("a2"), \
                                 IPTR *arg __asm__("a1")); \
    static struct Hook name = {{NULL, NULL}, (HOOKFUNC)name##_function, NULL, NULL}; \
    static ULONG name##_function(struct Hook *h __asm__("a0"), Object *o __asm__("a2"), \
                                 IPTR *arg __asm__("a1"))

#define RESULT(good) ((good) ? RETURN_OK : RETURN_WARN)

COMMAND(rx_open)     { return RESULT(doc_open((char *)arg[0])); }
COMMAND(rx_save)     { struct doc *d = doc_current(); char path[PATH_SIZE];
                       strcpy(path, d->path);
                       return RESULT(*path && !d->tokenised && doc_save_to(d, path)); }
COMMAND(rx_saveas)   { return RESULT(doc_save_to(doc_current(), (char *)arg[0])); }
COMMAND(rx_name)     { return reply(*doc_current()->path ? doc_current()->path
                                                         : doc_current()->name); }
COMMAND(rx_busy)     { return reply_number(build_working()); }
COMMAND(rx_result)   { return reply_number(build_result()); }
COMMAND(rx_messages) { return reply_number(build_messages()); }
COMMAND(rx_status)   { return reply(gui_status_text()); }
COMMAND(rx_hint)     { return reply(gui_hint_text()); }
COMMAND(rx_changed)  { return reply_number(doc_changed(doc_current())); }
COMMAND(rx_lines)    { return reply_number(value(doc_current()->editor, MUIA_MB5Editor_Lines)); }
COMMAND(rx_convert)  { build_convert((char *)arg[0]); return RETURN_OK; }

COMMAND(rx_qbasic)
{
    return convert_qbasic((char *)arg[0]) ? RETURN_OK : RETURN_WARN;
}

COMMAND(rx_new)
{
    static const struct { const char *name; int dialect; } names[] = {
        {"AMIGABASIC", MB5_AMIGABASIC}, {"MB5", MB5_MB5}, {"QBASIC", MB5_QBASIC}, {"ACE", MB5_ACE}
    };
    int i, dialect = 0;

    for (i = 0; arg[1] && i < 4; i++)
        if (!Stricmp((CONST_STRPTR)names[i].name, (CONST_STRPTR)arg[1]))
            dialect = names[i].dialect;
    if (arg[1] && !dialect)
        return RETURN_WARN;
    if (arg[0] || dialect)
        doc_template(arg[0] && *(LONG *)arg[0] == 2 ? 2 : 3, dialect);
    else
        doc_add("", "", FALSE);
    return RETURN_OK;
}

/* Without FORCE a changed text stays. */
COMMAND(rx_close)
{
    struct doc *d = doc_current();

    if (!arg[0] && doc_changed(d))
        return RETURN_WARN;
    return RESULT(doc_close(d, TRUE));
}

COMMAND(rx_goto)
{
    doc_goto(doc_current(), *(LONG *)arg[0], arg[1] ? *(LONG *)arg[1] : 1, FALSE);
    return RETURN_OK;
}

COMMAND(rx_cursor)
{
    Object *e = doc_current()->editor;

    snprintf(answer, sizeof answer, "%ld %ld", (long)value(e, MUIA_TextEditor_CursorY) + 1,
             (long)value(e, MUIA_TextEditor_CursorX) + 1);
    return reply(answer);
}

/* Inserts a line of text at the cursor; the end of the line follows. */
COMMAND(rx_type)
{
    Object *e = doc_current()->editor;

    DoMethod(e, MUIM_TextEditor_InsertText, arg[0], MUIV_TextEditor_InsertText_Cursor);
    if (arg[1])
        DoMethod(e, MUIM_TextEditor_InsertText, (IPTR)"\n", MUIV_TextEditor_InsertText_Cursor);
    return RETURN_OK;
}

COMMAND(rx_text)
{
    FreeVec(long_answer);
    long_answer = doc_text(doc_current());
    return long_answer ? reply(long_answer) : RETURN_ERROR;
}

COMMAND(rx_compile)
{
    char path[PATH_SIZE];

    if (!arg[0] && !build_target_name(doc_current(), path))
        return RETURN_WARN;
    return RESULT(build_compile(doc_current(), arg[0] ? (char *)arg[0] : path));
}

COMMAND(rx_run) { return RESULT(build_compile(doc_current(), NULL)); }

COMMAND(rx_message)
{
    if (!build_message(*(LONG *)arg[0] - 1, answer, sizeof answer))
        return RETURN_WARN;
    return reply(answer);
}

COMMAND(rx_jump)
{
    build_jump(*(LONG *)arg[0] - 1);
    return RETURN_OK;
}

COMMAND(rx_find)
{
    find_set((char *)arg[0], NULL, arg[1] != 0);
    return RESULT(find_next());
}

COMMAND(rx_replace)
{
    find_set((char *)arg[0], (char *)arg[1], arg[2] != 0);
    return reply_number(find_replace_all());
}

COMMAND(rx_target)
{
    static const LONG cpus[] = {68000, 68020, 68030, 68040, 68060};
    int cpu, fpu, i;

    if (arg[0]) {
        for (i = 0; i < 5; i++)
            if (cpus[i] == *(LONG *)arg[0])
                break;
        if (i == 5 || (!i && arg[1]))
            return RETURN_WARN;
        gui_target(i, arg[1] != 0);
    }
    gui_get_target(&cpu, &fpu);
    snprintf(answer, sizeof answer, "%ld%s", (long)cpus[cpu], fpu ? " FPU" : "");
    return reply(answer);
}

COMMAND(rx_edit)
{
    char *got = (char *)DoMethod(doc_current()->editor, MUIM_TextEditor_ARexxCmd, arg[0]);

    if (!got)
        return RETURN_WARN;
    if ((IPTR)got != TRUE) {
        FreeVec(long_answer);
        long_answer = got;
        return reply(got);
    }
    return RETURN_OK;
}

/* Does what the menu item does; opens windows, and asks if it has to. */
COMMAND(rx_menu)
{
    static const struct { const char *name; ULONG id; } items[] = {
        {"FIND", ID_FIND}, {"GOTOLINE", ID_GOTO}, {"PREFERENCES", ID_PREFS}, {"COMMANDS", ID_COMMANDS},
        {"SHOWCOMMAND", ID_COMMANDS_SHOW}, {"EXPLAIN", ID_COMMANDS_WORD}, {"EXPLAINED", ID_COMMANDS_OK}, {"DIRECT", ID_DIRECT}, {"ABOUT", ID_ABOUT},
        {"MANUAL", ID_MANUAL}, {"NEW", ID_NEW}, {"OPEN", ID_OPEN}, {"SAVEAS", ID_SAVEAS}, {"FDCONVERT", ID_FDCONVERT},
        {"QBASIC", ID_QBASIC}, {"MUIGUI", ID_MUIGUI}, {"COMPILE", ID_COMPILE},
        {"DEBUG", ID_DEBUG}, {"SAVEPREFS", ID_PREFS_SAVE}, {"MUIPREFS", ID_PREFS_MUI}, {"ABOUTMUI", ID_ABOUTMUI}
    };
    ULONG i;

    for (i = 0; i < sizeof items / sizeof *items; i++)
        if (!Stricmp((CONST_STRPTR)items[i].name, (CONST_STRPTR)arg[0])) {
            DoMethod(app, MUIM_Application_ReturnID, items[i].id);
            return RETURN_OK;
        }
    return RETURN_WARN;
}

void rexx_exit(void)
{
    FreeVec(long_answer);
    long_answer = NULL;
}

/* START, GO, STEP, OVER, OUT, PAUSE, END; then WHERE tells how it stands. */
COMMAND(rx_debug)
{
    static const struct { const char *name; ULONG id; } what[] = {
        {"GO", ID_DEBUG_GO}, {"STEP", ID_DEBUG_STEP}, {"OVER", ID_DEBUG_OVER},
        {"OUT", ID_DEBUG_OUT}, {"PAUSE", ID_DEBUG_PAUSE}, {"END", ID_DEBUG_END}
    };
    ULONG i;

    if (!Stricmp((CONST_STRPTR)"START", (CONST_STRPTR)arg[0]))
        return RESULT(!*debug_where() && debug_run(doc_current()));
    for (i = 0; i < sizeof what / sizeof *what; i++)
        if (!Stricmp((CONST_STRPTR)what[i].name, (CONST_STRPTR)arg[0]))
            return RESULT(debug_command(what[i].id));
    return RETURN_WARN;
}

COMMAND(rx_where) { return reply(debug_where()); }

COMMAND(rx_variable)
{
    const char *v = debug_variable((char *)arg[0]);

    return v ? reply(v) : RETURN_WARN;
}

COMMAND(rx_calls)
{
    debug_calls(answer, sizeof answer);
    return reply(answer);
}

/* With a line: sets a breakpoint there or takes it away. Answers all lines
 * of this text that have one. */
COMMAND(rx_break)
{
    Object *e = doc_current()->editor;
    LONG line = 0, n;

    if (arg[0])
        DoMethod(e, MUIM_MB5Editor_ToggleStop, *(LONG *)arg[0]);
    *answer = '\0';
    while ((line = DoMethod(e, MUIM_MB5Editor_NextStop, line)) &&
           (n = strlen(answer)) < (LONG)sizeof answer - 12)
        snprintf(answer + n, sizeof answer - n, "%s%ld", n ? " " : "", (long)line);
    return reply(answer);
}

COMMAND(rx_builder)
{
    if (!builder_command((char *)arg[0], (char *)arg[1], answer, sizeof answer))
        return RETURN_WARN;
    return *answer ? reply(answer) : RETURN_OK;
}

#define LINE(name, template, count, hook) \
    {(CONST_STRPTR)name, (CONST_STRPTR)template, count, &hook, {0, 0, 0, 0, 0}}

const struct MUI_Command rexx_commands[] = {
    LINE("OPEN",     "FILE/A",               1, rx_open),
    LINE("NEW",      "SYSTEM/N,DIALECT",     2, rx_new),
    LINE("SAVE",     NULL,                   0, rx_save),
    LINE("SAVEAS",   "FILE/A",               1, rx_saveas),
    LINE("CLOSE",    "FORCE/S",              1, rx_close),
    LINE("NAME",     NULL,                   0, rx_name),
    LINE("HINT",     NULL,                   0, rx_hint),
    LINE("CHANGED",  NULL,                   0, rx_changed),
    LINE("LINES",    NULL,                   0, rx_lines),
    LINE("GOTO",     "LINE/A/N,COLUMN/N",    2, rx_goto),
    LINE("CURSOR",   NULL,                   0, rx_cursor),
    LINE("TYPE",     "TEXT/A,LINE/S",        2, rx_type),
    LINE("TEXT",     NULL,                   0, rx_text),
    LINE("EDIT",     "COMMAND/A/F",          1, rx_edit),
    LINE("FIND",     "TEXT/A,CASE/S",        2, rx_find),
    LINE("REPLACE",  "TEXT/A,BY/A,CASE/S",   3, rx_replace),
    LINE("TARGET",   "CPU/N,FPU/S",          2, rx_target),
    LINE("COMPILE",  "TO",                   1, rx_compile),
    LINE("RUN",      NULL,                   0, rx_run),
    LINE("BUSY",     NULL,                   0, rx_busy),
    LINE("RESULT",   NULL,                   0, rx_result),
    /* MUI takes the first that begins like this, so the short one goes first */
    LINE("MESSAGE",  "NUMBER/A/N",           1, rx_message),
    LINE("MESSAGES", NULL,                   0, rx_messages),
    LINE("JUMP",     "NUMBER/A/N",           1, rx_jump),
    LINE("STATUS",   NULL,                   0, rx_status),
    LINE("CONVERT",  "FILE/A",               1, rx_convert),
    LINE("QBASIC",   "FILE/A",               1, rx_qbasic),
    LINE("MENU",     "ITEM/A",               1, rx_menu),
    LINE("DEBUG",    "ACTION/A",             1, rx_debug),
    LINE("WHERE",    NULL,                   0, rx_where),
    LINE("VARIABLE", "NAME/A",               1, rx_variable),
    LINE("CALLS",    NULL,                   0, rx_calls),
    LINE("BREAK",    "LINE/N",               1, rx_break),
    LINE("BUILDER",  "ACTION/A,VALUE/F",     2, rx_builder),
    {NULL, NULL, 0, NULL, {0, 0, 0, 0, 0}}
};
