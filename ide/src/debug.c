/*
 * MUIBasic5 - debugger: breakpoints, steps, variables and calls.
 *
 * The program runs in the interpreter, as a process of its own:
 * mb5 --debugger PORT --run COPY. Before a statement where it has to stop it
 * sends a message (mb5_debug.h) and waits for the answer. So the IDE goes on
 * working all the time, and what the program does wrong does not hold it up.
 *
 * Breakpoints belong to the editor (MB5Editor); with every answer mb5 gets all
 * of them, so they may change while the program stands still or runs.
 */
#include <stdio.h>
#include <string.h>
#include <dos/dostags.h>
#include "ide.h"
#include "mb5_debug.h"
#include "mb5_lex.h"

#define COMMAND_SIZE 2048
#define ANSWER_SIZE  8192

static Object *window, *state_text, *variables, *calls, *follow;
static Object *go_button, *pause_button, *end_button, *steps[3];

static struct {
    struct MsgPort *port;
    char  port_name[40];
    BYTE  bit;                      /* the process has ended */
    struct Task *main_task;
    /* belongs to the process while it works */
    char  command[COMMAND_SIZE], directory[PATH_SIZE], errors[PATH_SIZE];
    BPTR  console;
    LONG  code;
    /* */
    BOOL  working;                  /* there is a process */
    BOOL  over;                     /* but the program has ended */
    BOOL  ending;                   /* the user does not want it any more */
    BOOL  refresh;                  /* paused only to get new breakpoints */
    ULONG stops;                    /* what it knows of them */
    BOOL  failed;                   /* it stands at an error, it can only end */
    struct Task *task;              /* mb5, after its first message */
    struct mb5_debug_message *held; /* it waits for the answer to this */
    char  source[PATH_SIZE], name[108];
    char  where[200];               /* for ARexx: "breakpoint 12 name" */
    char  answer[ANSWER_SIZE];
} d;

/* ------------------------------------------------------------ process --- */

static void worker(void)
{
    BPTR lock = Lock((CONST_STRPTR)d.directory, ACCESS_READ), before = 0;

    if (lock)
        before = CurrentDir(lock);
    d.code = SystemTags((CONST_STRPTR)d.command, SYS_Input, d.console, SYS_Output, 0,
                        NP_StackSize, 65536, TAG_DONE);
    if (lock) {
        CurrentDir(before);
        UnLock(lock);
    }
    Close(d.console);
    Forbid();                                    /* until this process is gone */
    d.task = NULL;
    Signal(d.main_task, 1UL << d.bit);
}

BOOL debug_init(void)
{
    d.main_task = FindTask(NULL);
    d.bit = AllocSignal(-1);
    d.port = CreateMsgPort();
    if (!d.port || d.bit < 0)
        return FALSE;
    snprintf(d.port_name, sizeof d.port_name, "MUIBasic5-%08lx", (unsigned long)d.main_task);
    d.port->mp_Node.ln_Name = d.port_name;
    AddPort(d.port);
    return TRUE;
}

ULONG debug_signal(void)
{
    return (d.port ? 1UL << d.port->mp_SigBit : 0) | (d.bit >= 0 ? 1UL << d.bit : 0);
}

/* ------------------------------------------------------------- window --- */

static void show_buttons(void)
{
    BOOL stands = d.held && !d.failed;
    int i;

    set(go_button, MUIA_Disabled, d.working && !stands);
    for (i = 0; i < 3; i++)
        set(steps[i], MUIA_Disabled, !stands);
    set(pause_button, MUIA_Disabled, !d.task || d.held || d.over);
    set(end_button, MUIA_Disabled, !d.working);
}

static void tell(const char *text)
{
    static char shown[256];

    snprintf(shown, sizeof shown, "%s", text);
    set(state_text, MUIA_Text_Contents, shown);
    gui_status("%s", shown);
}

static Object *push(LONG label, ULONG id)
{
    Object *o = SimpleButton(txt(label));

    if (o) {
        SetAttrs(o, MUIA_CycleChain, TRUE, MUIA_Disabled, id != ID_DEBUG_GO, TAG_DONE);
        DoMethod(o, MUIM_Notify, MUIA_Pressed, FALSE,
                 MUIV_Notify_Application, 2, MUIM_Application_ReturnID, id);
    }
    return o;
}

static Object *list(const char *format, const char **head)
{
    return ListObject,
        InputListFrame,
        MUIA_List_Format, (Tag)format,
        MUIA_List_TitleArray, (Tag)head,
        MUIA_List_Title, TRUE,
        MUIA_List_ConstructHook, MUIV_List_ConstructHook_StringArray,
        MUIA_List_DestructHook, MUIV_List_DestructHook_StringArray,
        MUIA_List_DisplayHook, MUIV_List_DisplayHook_StringArray,
    End;
}

Object *debug_window(void)
{
    static const char *variable_head[4], *call_head[4];

    variable_head[0] = txt(MSG_DEBUG_SUB);
    variable_head[1] = txt(MSG_DEBUG_VARIABLE);
    variable_head[2] = txt(MSG_DEBUG_VALUE);
    call_head[0] = txt(MSG_DEBUG_CALL);
    call_head[1] = txt(MSG_LIST_LINE);
    call_head[2] = txt(MSG_LIST_FILE);
    window = WindowObject,
        MUIA_Window_Title, (Tag)txt(MSG_DEBUG_TITLE),
        MUIA_Window_ID, MAKE_ID('D', 'B', 'U', 'G'),
        /* in a corner, so that the text can be seen */
        MUIA_Window_LeftEdge, MUIV_Window_LeftEdge_Right(0),
        MUIA_Window_TopEdge, MUIV_Window_TopEdge_Bottom(0),
        MUIA_Window_Width, MUIV_Window_Width_Visible(45),
        MUIA_Window_Height, MUIV_Window_Height_Visible(45),
        WindowContents, VGroup,
            Child, state_text = TextObject,
                TextFrame,
                MUIA_Background, MUII_TextBack,
                MUIA_Text_SetMin, FALSE,
                MUIA_Text_Contents, (Tag)txt(MSG_DEBUG_IDLE),
            End,
            Child, HGroup,
                MUIA_Group_SameWidth, TRUE,
                Child, go_button = push(MSG_DEBUG_GO, ID_DEBUG_GO),
                Child, steps[0] = push(MSG_DEBUG_STEP, ID_DEBUG_STEP),
                Child, steps[1] = push(MSG_DEBUG_OVER, ID_DEBUG_OVER),
                Child, steps[2] = push(MSG_DEBUG_OUT, ID_DEBUG_OUT),
                Child, pause_button = push(MSG_DEBUG_PAUSE, ID_DEBUG_PAUSE),
                Child, end_button = push(MSG_DEBUG_END, ID_DEBUG_END),
            End,
            Child, ListviewObject,
                MUIA_Weight, 300,
                MUIA_CycleChain, TRUE,
                MUIA_Listview_List, (Tag)(variables = list("BAR,BAR,", variable_head)),
            End,
            Child, BalanceObject, End,
            Child, ListviewObject,
                MUIA_CycleChain, TRUE,
                MUIA_ShortHelp, (Tag)txt(MSG_LIST_HELP),
                MUIA_Listview_List, (Tag)(calls = list("BAR,P=\033r BAR,", call_head)),
            End,
            Child, HGroup,
                Child, follow = CheckMark(FALSE),
                Child, LLabel1(txt(MSG_DEBUG_FOLLOW)),
                Child, HSpace(0),
            End,
        End,
    End;
    if (!window)
        return NULL;
    set(follow, MUIA_CycleChain, TRUE);
    DoMethod(window, MUIM_Notify, MUIA_Window_CloseRequest, TRUE,
             MUIV_Notify_Self, 3, MUIM_Set, MUIA_Window_Open, FALSE);
    DoMethod(calls, MUIM_Notify, MUIA_List_DoubleClick, TRUE,
             MUIV_Notify_Application, 2, MUIM_Application_ReturnID, ID_DEBUG_JUMP);
    return window;
}

/* ----------------------------------------------------------- question --- */

/* The text a file of the program belongs to; opens included files. */
static struct doc *doc_of(const char *file)
{
    char path[PATH_SIZE];
    struct doc *doc;

    if (!strcmp(file, d.source))
        return docs_named(d.name);
    if ((doc = docs_named((char *)FilePart((CONST_STRPTR)file))))
        return doc;
    snprintf(path, sizeof path, "%s", strchr(file, ':') ? "" : d.directory);
    return AddPart((STRPTR)path, (CONST_STRPTR)file, sizeof path) ? doc_open(path) : NULL;
}

static const char *short_name(const char *file)
{
    return strcmp(file, d.source) ? (const char *)FilePart((CONST_STRPTR)file) : d.name;
}

/* "12 name" */
static LONG split_place(char *s, char **file)
{
    LONG line = 0;

    StrToLong((CONST_STRPTR)s, &line);
    *file = strchr(s, ' ');
    *file = *file ? *file + 1 : s + strlen(s);
    return line;
}

static char *word(char **s)
{
    char *start = *s, *end = strchr(start, ' ');

    if (end)
        *end++ = '\0';
    *s = end ? end : start + strlen(start);
    return start;
}

static void add_variable(char *s)
{
    const char *columns[4] = {NULL, NULL, NULL, NULL};

    columns[0] = word(&s);
    if (!strcmp(columns[0], "-"))
        columns[0] = "";
    columns[1] = word(&s);
    columns[2] = s;
    DoMethod(variables, MUIM_List_InsertSingle, (IPTR)columns, MUIV_List_Insert_Bottom);
}

static void add_call(char *s)
{
    const char *columns[4] = {NULL, NULL, NULL, NULL};
    char what[120], line[16], *file, *kind = word(&s);

    if (!strcmp(kind, "gosub"))
        snprintf(what, sizeof what, "GOSUB");
    else if (!strcmp(kind, "event"))
        snprintf(what, sizeof what, "ON %s", word(&s));
    else if (!strcmp(kind, "fn"))
        snprintf(what, sizeof what, "FN %s", word(&s));
    else
        snprintf(what, sizeof what, "%s", word(&s));
    snprintf(line, sizeof line, "%ld", (long)split_place(s, &file));
    columns[0] = what;
    columns[1] = line;
    columns[2] = short_name(file);
    DoMethod(calls, MUIM_List_InsertSingle, (IPTR)columns, MUIV_List_Insert_Bottom);
}

static void show_place(const char *file, LONG line)
{
    struct doc *doc = doc_of(file);

    docs_no_line();
    if (!doc)
        return;
    doc_goto(doc, line, 1, TRUE);
    set(doc->editor, MUIA_MB5Editor_Current, line);
}

static const struct { const char *word; LONG text; } reasons[] = {
    {"start", MSG_DEBUG_AT}, {"step", MSG_DEBUG_AT}, {"breakpoint", MSG_DEBUG_BREAKPOINT},
    {"pause", MSG_DEBUG_PAUSED}, {"stop", MSG_DEBUG_STOP}, {"error", MSG_DEBUG_ERROR}
};

/* Puts a question on the screen. */
static void show_question(const char *question)
{
    char *copy = AllocVec(strlen(question) + 1, MEMF_ANY), *s, *end, *file = NULL;
    char error[120] = "", text[256];
    LONG line = 0, text_id = MSG_DEBUG_AT, first = (LONG)value(variables, MUIA_List_First);
    ULONG i;

    if (!copy)
        return;
    strcpy(copy, question);
    if ((end = strchr(copy, '\n')))
        *end = '\0';
    for (i = 0; i < sizeof reasons / sizeof *reasons; i++)
        if (!strcmp(copy, reasons[i].word))
            text_id = reasons[i].text;
    d.failed = text_id == MSG_DEBUG_ERROR;
    set(variables, MUIA_List_Quiet, TRUE);
    set(calls, MUIA_List_Quiet, TRUE);
    DoMethod(variables, MUIM_List_Clear);
    DoMethod(calls, MUIM_List_Clear);
    for (s = end ? end + 1 : ""; *s; s = end) {
        if ((end = strchr(s, '\n')))
            *end++ = '\0';
        else
            end = s + strlen(s);
        if (!strncmp(s, "line ", 5))
            line = split_place(s + 5, &file);
        else if (!strncmp(s, "error ", 6))
            snprintf(error, sizeof error, "%s", s + 6);
        else if (!strncmp(s, "call ", 5))
            add_call(s + 5);
        else if (!strncmp(s, "var ", 4))
            add_variable(s + 4);
    }
    set(variables, MUIA_List_Quiet, FALSE);
    set(calls, MUIA_List_Quiet, FALSE);
    if (first > 0)
        DoMethod(variables, MUIM_List_Jump, first);
    if (file) {
        snprintf(d.where, sizeof d.where, "%s %ld %s", copy, (long)line, short_name(file));
        show_place(file, line);
        snprintf(text, sizeof text, txt(text_id), (long)line, short_name(file), error);
        tell(text);
    }
    FreeVec(copy);
}

/* ------------------------------------------------------------- answer --- */

static ULONG sum;

static void sum_up(struct doc *doc, LONG line)
{
    sum = sum * 31 + (ULONG)line + (ULONG)doc;
}

static void add_stop(struct doc *doc, LONG line)
{
    LONG n = strlen(d.answer);

    sum_up(doc, line);
    if (n < ANSWER_SIZE - 160)                   /* room for the command */
        snprintf(d.answer + n, ANSWER_SIZE - n, "break %ld %s;", (long)line, doc->name);
}

static void answer(const char *command)
{
    struct mb5_debug_message *m = d.held;

    strcpy(d.answer, "clear;");
    sum = 0;
    docs_stops(add_stop);
    d.stops = sum;
    d.refresh = FALSE;
    strcat(d.answer, value(follow, MUIA_Selected) ? "trace 1;" : "trace 0;");
    strcat(d.answer, command);
    d.held = NULL;
    m->answer = d.answer;
    ReplyMsg(&m->message);
}

/* Has the text of the program a breakpoint? Those of other texts may belong
 * to an included file or not at all, so they do not count here. */
static BOOL own_stops(void)
{
    struct doc *doc = docs_named(d.name);

    return doc && DoMethod(doc->editor, MUIM_MB5Editor_NextStop, 0);
}

static void take_question(struct mb5_debug_message *m)
{
    const char *q = m->question;
    char *copy, *file;
    LONG line;

    d.held = m;
    d.task = (struct Task *)m->message.mn_ReplyPort->mp_SigTask;
    if (!strncmp(q, "end", 3)) {
        d.over = TRUE;
        strcpy(d.where, "end");
        answer("go");
        docs_no_line();
        tell(txt(MSG_DEBUG_ENDED));
    } else if (d.ending) {
        answer("end");
    } else if (!strncmp(q, "trace", 5)) {
        if ((copy = AllocVec(strlen(q) + 1, MEMF_ANY))) {
            strcpy(copy, q);
            copy[strcspn(copy + 6, "\n") + 6] = '\0';
            line = split_place(copy + 11, &file);    /* behind "trace\nline " */
            show_place(file, line);
            FreeVec(copy);
        }
        answer("go");
    } else if (!strncmp(q, "pause", 5) && d.refresh) {
        answer("go");
    } else if (!strncmp(q, "start", 5) && own_stops()) {
        answer("go");                            /* to the first breakpoint */
        strcpy(d.where, "running");
        tell(txt(MSG_DEBUG_RUNNING));
    } else {
        show_question(q);
    }
    show_buttons();
}

/* With the signals that Wait() has taken. */
void debug_event(ULONG signals)
{
    struct mb5_debug_message *m;

    while (!d.held && d.port && (m = (struct mb5_debug_message *)GetMsg(d.port)))
        take_question(m);
    if (d.working && (signals & 1UL << d.bit)) {
        d.working = FALSE;
        d.task = NULL;
        if (!d.over) {                           /* it did not even start */
            docs_no_line();
            tell(txt(MSG_DEBUG_ENDED));
        }
        d.over = TRUE;
        strcpy(d.where, "");
        if (d.ending && !d.failed)                            /* "Break" is no news */
            DeleteFile((CONST_STRPTR)d.errors);
        else
            build_show(d.errors, d.source, d.name);
        DeleteFile((CONST_STRPTR)d.source);
        show_buttons();
    }
}

/* -------------------------------------------------------------- user --- */

static BOOL start(struct doc *doc)
{
    char tool[PATH_SIZE], console[256], *text;
    int dialect, n;
    BOOL good;

    own_path(tool, "mb5");
    build_scratch(d.source, doc->name);
    build_scratch(d.errors, ".debug");
    snprintf(d.name, sizeof d.name, "%s", doc->name);
    doc_directory(doc, d.directory);
    text = doc_text(doc);
    dialect = build_dialect(doc);                /* doc_text() looks for it */
    good = text && write_file(d.source, text);
    FreeVec(text);
    if (!good) {
        gui_status(txt(MSG_ERR_WRITE), d.source);
        return FALSE;
    }
    n = snprintf(d.command, sizeof d.command,
                 "\"%s\" --errors \"%s\" --debugger %s --dialect %s%s%s%s --run \"%s\"",
                 tool, d.errors, d.port_name,
                 dialect == MB5_ACE ? "ace" : dialect == MB5_MB5 ? "mb5" : "amigabasic",
                 *d.directory ? " -I \"" : "", d.directory, *d.directory ? "\"" : "", d.source);
    if (n < 0 || n >= (int)sizeof d.command)
        return FALSE;
    snprintf(console, sizeof console, "CON:20/40/600/200/%s/AUTO/CLOSE/WAIT", doc->name);
    d.console = Open((CONST_STRPTR)console, MODE_NEWFILE);
    d.over = d.ending = d.failed = FALSE;
    d.task = NULL;
    strcpy(d.where, "running");
    SetSignal(0, 1UL << d.bit);
    d.working = d.console &&
        CreateNewProcTags(NP_Entry, (Tag)worker, NP_Name, (Tag)"MUIBasic5 debugger",
                          NP_StackSize, 8192, TAG_DONE) != NULL;
    if (!d.working) {
        if (d.console)
            Close(d.console);
        strcpy(d.where, "");
        gui_status(txt(MSG_ERR_START), "mb5");
        return FALSE;
    }
    DoMethod(gui_messages, MUIM_List_Clear);
    DoMethod(variables, MUIM_List_Clear);
    DoMethod(calls, MUIM_List_Clear);
    tell(txt(MSG_DEBUG_RUNNING));
    return TRUE;
}

void debug_open(void)
{
    set(window, MUIA_Window_Open, TRUE);
}

BOOL debug_run(struct doc *doc)
{
    BOOL good = TRUE;

    if (!d.working)
        good = start(doc);
    else if (d.held && !d.failed)
        return debug_command(ID_DEBUG_GO);
    else if (d.over) {                           /* its window is still there */
        gui_status("%s", txt(MSG_DEBUG_WINDOW));
        good = FALSE;
    }
    show_buttons();
    return good;
}

static void interrupt(ULONG signals)
{
    Forbid();
    if (d.task)
        Signal(d.task, signals);
    Permit();
}

/* A program that runs has to hear about it. */
void debug_stops(void)
{
    if (!d.task || d.held || d.over)
        return;
    sum = 0;
    docs_stops(sum_up);
    if (sum != d.stops) {
        d.stops = sum;
        d.refresh = TRUE;
        interrupt(SIGBREAKF_CTRL_D);
    }
}

BOOL debug_command(ULONG id)
{
    const char *command = id == ID_DEBUG_STEP ? "step" : id == ID_DEBUG_OVER ? "over"
                        : id == ID_DEBUG_OUT ? "out" : "go";

    switch (id) {
    case ID_DEBUG_PAUSE:
        if (!d.task || d.held || d.over)
            return FALSE;
        d.refresh = FALSE;
        interrupt(SIGBREAKF_CTRL_D);
        return TRUE;
    case ID_DEBUG_END:
        if (!d.working)
            return FALSE;
        d.ending = TRUE;
        if (d.held)
            answer("end");
        else
            interrupt(SIGBREAKF_CTRL_C | SIGBREAKF_CTRL_D);
        break;
    default:
        if (!d.held || d.failed)
            return FALSE;
        answer(command);
        docs_no_line();
        strcpy(d.where, "running");
        tell(txt(MSG_DEBUG_RUNNING));
    }
    show_buttons();
    return TRUE;
}

void debug_jump(void)
{
    char **entry = NULL;
    struct doc *doc;
    LONG line = 0;

    DoMethod(calls, MUIM_List_GetEntry, MUIV_List_GetEntry_Active, (IPTR)&entry);
    if (entry && StrToLong((CONST_STRPTR)entry[1], &line) > 0 && (doc = doc_of(entry[2])))
        doc_goto(doc, line, 1, TRUE);
}

const char *debug_where(void) { return d.where; }

/* Value of a variable, that of the SUB first; NULL if there is none. */
const char *debug_variable(const char *name)
{
    char **entry;
    LONG i;

    for (i = 0; ; i++) {
        entry = NULL;
        DoMethod(variables, MUIM_List_GetEntry, i, (IPTR)&entry);
        if (!entry)
            return NULL;
        if (!Stricmp((CONST_STRPTR)entry[1], (CONST_STRPTR)name))
            return entry[2];
    }
}

/* "GOSUB 12 name" for each call, the last one first. */
void debug_calls(char *to, LONG size)
{
    char **entry;
    LONG i, n;

    *to = '\0';
    for (i = 0; ; i++) {
        entry = NULL;
        DoMethod(calls, MUIM_List_GetEntry, i, (IPTR)&entry);
        if (!entry)
            return;
        n = strlen(to);
        snprintf(to + n, size - n, "%s%s %s %s", i ? "\n" : "", entry[0], entry[1], entry[2]);
    }
}

/* ---------------------------------------------------------------- end --- */

/* The code of the process is a part of this program, so it has to be gone
 * before the IDE ends. FALSE: the program still waits for something. */
BOOL debug_may_quit(void)
{
    LONG i;

    for (i = 0; d.working && i < 30; i++) {      /* 3 seconds */
        debug_command(ID_DEBUG_END);
        Delay(5);
        debug_event(SetSignal(0, debug_signal()));
    }
    if (d.working)
        tell(txt(MSG_DEBUG_WINDOW));
    return !d.working;
}

/* The windows of the IDE are gone already. */
void debug_exit(void)
{
    struct mb5_debug_message *m;

    while (d.working) {
        if (d.held)
            m = d.held;
        else
            m = (struct mb5_debug_message *)GetMsg(d.port);
        d.held = NULL;
        if (m) {
            m->answer = "end";
            ReplyMsg(&m->message);
        } else {
            interrupt(SIGBREAKF_CTRL_C | SIGBREAKF_CTRL_D);
            Delay(5);
        }
        if (SetSignal(0, 1UL << d.bit) & 1UL << d.bit)
            d.working = FALSE;
    }
    if (d.port) {
        if (d.port->mp_Node.ln_Name)
            RemPort(d.port);
        DeleteMsgPort(d.port);
    }
    if (d.main_task && d.bit >= 0)
        FreeSignal(d.bit);
    d.port = NULL;
    d.main_task = NULL;
}
