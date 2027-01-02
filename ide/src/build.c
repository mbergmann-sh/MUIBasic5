/*
 * MUIBasic5 - compiling and starting programs.
 *
 * The compiler is the program mb5 beside the IDE. A process of its own waits
 * for it, so that the window goes on working, and then signals the main task.
 * mb5 gets a copy of the text, so nobody has to save before a test run.
 */
#include <stdio.h>
#include <string.h>
#include <dos/dostags.h>
#include "ide.h"
#include "mb5_lex.h"
#include "mb5_parse.h"
#include "messages.h"

#define COMMAND_SIZE 2048

enum job_kind { RUN, COMPILE, CONVERT };

/* While it works, this belongs to the process. */
static struct job {
    enum job_kind kind;
    char  command[COMMAND_SIZE];
    char  errors[64], output[64];   /* files with messages */
    char  source[PATH_SIZE], to[PATH_SIZE], name[108], directory[PATH_SIZE];
    volatile LONG code;
} job;

struct fd_file {
    struct Node node;
    char path[PATH_SIZE];
};

static BOOL working;
static LONG result = -1, converted;
static BYTE bit = -1;
static struct Task *main_task;
static char scratch[40];            /* directory for files of this IDE */
static struct List waiting;      /* FD files */

/* ------------------------------------------------------------ process --- */

static void worker(void)
{
    BPTR lock = Lock((CONST_STRPTR)job.directory, ACCESS_READ), before = 0;
    BPTR in = Open((CONST_STRPTR)"NIL:", MODE_OLDFILE);
    BPTR out = Open((CONST_STRPTR)job.output, MODE_NEWFILE);

    if (lock)
        before = CurrentDir(lock);
    job.code = in && out ? SystemTags((CONST_STRPTR)job.command, SYS_Input, in, SYS_Output, out,
                                      NP_StackSize, 65536, TAG_DONE) : -1;
    if (lock) {
        CurrentDir(before);
        UnLock(lock);
    }
    if (in)
        Close(in);
    if (out)
        Close(out);
    Forbid();                                    /* until this process is gone */
    Signal(main_task, 1UL << bit);
}

static BOOL start(void)
{
    working = CreateNewProcTags(NP_Entry, (Tag)worker, NP_Name, (Tag)"MUIBasic5 compiler",
                                NP_StackSize, 8192, TAG_DONE) != NULL;
    if (!working)
        gui_status(txt(MSG_ERR_START), "mb5");
    return working;
}

BOOL build_init(void)
{
    BPTR lock;

    NewList(&waiting);
    main_task = FindTask(NULL);
    bit = AllocSignal(-1);
    snprintf(scratch, sizeof scratch, "T:MUIBasic5-%08lx", (unsigned long)main_task);
    if ((lock = CreateDir((CONST_STRPTR)scratch)))
        UnLock(lock);
    snprintf(job.errors, sizeof job.errors, "%s/build", scratch);
    if ((lock = CreateDir((CONST_STRPTR)job.errors)))
        UnLock(lock);
    snprintf(job.errors, sizeof job.errors, "%s/.errors", scratch);
    snprintf(job.output, sizeof job.output, "%s/.output", scratch);
    return bit >= 0;
}

ULONG build_signal(void) { return 1UL << bit; }
BOOL  build_working(void) { return working; }
LONG  build_result(void) { return result; }

static void forget_waiting(void)
{
    struct Node *n;

    while ((n = RemHead(&waiting)))
        FreeVec(n);
}

/* The directory of scratch files: only what is in there, then itself. */
void build_scratch(char *path, const char *name)
{
    snprintf(path, PATH_SIZE, "%s/%s", scratch, name);
}

/* Deletes a directory and the files in it. */
static void clean(const char *directory)
{
    struct AnchorPath *a = AllocVec(sizeof *a + PATH_SIZE, MEMF_ANY | MEMF_CLEAR);
    char pattern[48], name[PATH_SIZE];
    LONG error, tries;

    if (!a)
        return;
    snprintf(pattern, sizeof pattern, "%s/#?", directory);
    for (tries = 0; tries < 200; tries++) {
        a->ap_Strlen = PATH_SIZE;
        error = MatchFirst((CONST_STRPTR)pattern, a);
        snprintf(name, sizeof name, "%s/%s", directory, a->ap_Info.fib_FileName);
        MatchEnd(a);
        if (error || !DeleteFile((CONST_STRPTR)name))
            break;
    }
    FreeVec(a);
    DeleteFile((CONST_STRPTR)directory);
}

void build_exit(void)
{
    char path[PATH_SIZE];

    if (working)
        Wait(1UL << bit);
    working = FALSE;
    if (bit >= 0) {
        forget_waiting();
        build_scratch(path, "build");
        clean(path);
        clean(scratch);
        FreeSignal(bit);
    }
    bit = -1;
}

/* ------------------------------------------------------------ compile --- */

int build_dialect(const struct doc *d)
{
    LONG n = strlen(d->path);
    int wanted = d->dialect ? d->dialect : prefs_dialect();

    if (wanted)
        return wanted;
    return n > 2 && !Stricmp((CONST_STRPTR)d->path + n - 2, (CONST_STRPTR)".b")
         ? MB5_ACE : MB5_AMIGABASIC;
}

/* For the command line; mb5 makes MB5 of a text for QBasic by itself. */
const char *build_dialect_word(const struct doc *d)
{
    int dialect = build_dialect(d);

    return dialect == MB5_ACE ? "ace" : dialect == MB5_AMIGABASIC ? "amigabasic" : "mb5";
}

/* Name of the program: that of the text without its ending. */
BOOL build_target_name(const struct doc *d, char *path)
{
    LONG n = strlen(d->path);

    if (!n)
        return FALSE;
    if (*d->program) {
        strcpy(path, d->program);
        return TRUE;
    }
    strcpy(path, d->path);
    if (n > 4 && !Stricmp((CONST_STRPTR)path + n - 4, (CONST_STRPTR)".bas"))
        path[n - 4] = '\0';
    else if (n > 2 && !Stricmp((CONST_STRPTR)path + n - 2, (CONST_STRPTR)".b"))
        path[n - 2] = '\0';
    else if (n < PATH_SIZE - 5)
        strcat(path, ".exe");
    return TRUE;
}

/* Nothing but a program may be replaced. */
BOOL build_may_replace(const char *path)
{
    BPTR f = Open((CONST_STRPTR)path, MODE_OLDFILE);
    ULONG start = 0;

    if (!f)
        return TRUE;
    Read(f, &start, 4);
    Close(f);
    return start == 0x3F3;
}

BOOL build_compile(struct doc *d, const char *to)
{
    static const char *const cpus[] = {"68000", "68020", "68030", "68040", "68060"};
    const char *dialect;
    char tool[PATH_SIZE], *text;
    int cpu, fpu, n;
    BOOL good;

    if (working) {
        gui_status("%s", txt(MSG_STATUS_BUSY));
        return FALSE;
    }
    gui_get_target(&cpu, &fpu);
    if (!cpu && fpu) {
        gui_status("%s", txt(MSG_REQ_NO68000FPU));
        return FALSE;
    }
    if (to && !build_may_replace(to)) {
        gui_status(txt(MSG_REQ_NOPROGRAM), to);
        return FALSE;
    }
    tool_path(tool);
    doc_directory(d, job.directory);
    job.kind = to ? COMPILE : RUN;
    snprintf(job.name, sizeof job.name, "%s", d->name);
    /* The name shows in the title of the program and in its messages. */
    snprintf(job.source, sizeof job.source, "%s/build/%s", scratch, d->name);
    if (to)
        snprintf(job.to, sizeof job.to, "%s", to);
    else
        snprintf(job.to, sizeof job.to, "%s/%s.exe", scratch, d->name);
    text = doc_text(d);
    good = text && write_file(job.source, text);
    if (!good) {
        FreeVec(text);
        gui_status(txt(MSG_ERR_WRITE), job.source);
        return FALSE;
    }
    dialect = build_dialect_word(d);
    n = snprintf(job.command, sizeof job.command,
                 "\"%s\" --errors \"%s\" --dialect %s --cpu %s %s-O%d%s%s%s --compile \"%s\" \"%s\"",
                 tool, job.errors, dialect, cpus[cpu], fpu ? "--fpu " : "", prefs_level(),
                 *job.directory ? " -I \"" : "", job.directory, *job.directory ? "\"" : "",
                 job.source, job.to);
    if (n < 0 || n >= (int)sizeof job.command) {
        FreeVec(text);
        return FALSE;
    }
    gui_status(txt(MSG_STATUS_COMPILING), d->name);
    DoMethod(gui_messages, MUIM_List_Clear);
    if (build_dialect(d) == MB5_QBASIC)
        convert_notes(d->name, text);
    FreeVec(text);
    result = -1;
    return start();
}

/* ------------------------------------------------------------ FD files --- */

static BOOL convert_next(void)
{
    struct fd_file *f = (struct fd_file *)RemHead(&waiting);
    char tool[PATH_SIZE];

    if (!f)
        return FALSE;
    tool_path(tool);
    job.kind = CONVERT;
    /* The .bmap belongs beside the program that uses it. */
    doc_directory(doc_current(), job.directory);
    if (!*job.directory) {
        strcpy(job.directory, f->path);
        *PathPart((STRPTR)job.directory) = '\0';
    }
    snprintf(job.source, sizeof job.source, "%s", f->path);
    snprintf(job.name, sizeof job.name, "%s", (char *)FilePart((CONST_STRPTR)f->path));
    snprintf(job.command, sizeof job.command, "\"%s\" --errors \"%s\" --bmap \"%s\"",
             tool, job.errors, f->path);
    FreeVec(f);
    gui_status(txt(MSG_STATUS_CONVERTING), job.name);
    return start();
}

/* More files than one wait for each other. */
void build_convert(const char *fd)
{
    struct fd_file *f = AllocVec(sizeof *f, MEMF_ANY);

    if (!f)
        return;
    snprintf(f->path, sizeof f->path, "%s", fd);
    AddTail(&waiting, (struct Node *)f);
    if (!working) {
        converted = 0;
        result = -1;
        DoMethod(gui_messages, MUIM_List_Clear);
        convert_next();
    }
}

/* ------------------------------------------------------------ messages --- */

static const char *translated(const struct message *m, long *length)
{
    int i;

    for (i = 1; i < MB5_E_COUNT; i++)
        if ((*length = message_is(m, mb5_error_text((enum mb5_error_code)i))))
            return txt(i < MB5_E_NO_NAME ? MSG_E_NONE + i
                                         : MSG_E_NO_NAME + i - MB5_E_NO_NAME);
    return "";
}

/* The same for what follows, if it is not out of the program. */
static const char *translated_detail(const char *s, long length)
{
    static const struct { const char *text; int message; } details[] = {
        {" the end of the line", MSG_LINE_END}, {" text expected", MSG_TEXT_EXPECTED},
        {" number expected", MSG_NUMBER_EXPECTED}, {" INTEGER expected", MSG_INTEGER_EXPECTED},
        {" LONG expected", MSG_LONG_EXPECTED}, {" SINGLE expected", MSG_SINGLE_EXPECTED},
        {" DOUBLE expected", MSG_DOUBLE_EXPECTED}, {" 0 or 1", MSG_ZERO_OR_ONE}
    };
    unsigned i;

    for (i = 0; i < sizeof details / sizeof *details; i++)
        if ((long)strlen(details[i].text) == length && !memcmp(details[i].text, s, (size_t)length))
            return txt(details[i].message);
    return NULL;
}

void build_add(const char *name, LONG at, const char *text)
{
    char line[16];
    const char *columns[4] = {name, line, text, NULL};

    snprintf(line, sizeof line, "%ld", at);
    DoMethod(gui_messages, MUIM_List_InsertSingle, (IPTR)columns, MUIV_List_Insert_Bottom);
}

void build_show(const char *file, const char *source, const char *shown)
{
    LONG size;
    char *data = read_file(file, &size);
    const char *at = data;
    struct message m;
    static char name[PATH_SIZE], line[16], text[512];
    const char *columns[4] = {name, line, text, NULL}, *start, *word;
    long skip;

    while (data && message_next(&at, &m)) {
        if (m.file && m.file_length == (long)strlen(source) &&
            !memcmp(m.file, source, (size_t)m.file_length))
            snprintf(name, sizeof name, "%s", shown);
        else if (m.file)
            snprintf(name, sizeof name, "%.*s", (int)m.file_length, m.file);
        else
            *name = '\0';
        if (m.column)
            snprintf(line, sizeof line, "%ld:%ld", m.line, m.column);
        else if (m.line)
            snprintf(line, sizeof line, "%ld", m.line);
        else
            *line = '\0';
        start = translated(&m, &skip);
        word = skip ? translated_detail(m.text + skip, m.length - skip) : NULL;
        if (word)
            snprintf(text, sizeof text, "%s %s", start, word);
        else
            snprintf(text, sizeof text, "%s%.*s", start, (int)(m.length - skip),
                     m.text + skip);
        DoMethod(gui_messages, MUIM_List_InsertSingle, (IPTR)columns, MUIV_List_Insert_Bottom);
    }
    FreeVec(data);
    DeleteFile((CONST_STRPTR)file);
}

LONG build_messages(void) { return (LONG)value(gui_messages, MUIA_List_Entries); }

BOOL build_message(LONG n, char *buffer, LONG size)
{
    char **entry = NULL;

    DoMethod(gui_messages, MUIM_List_GetEntry, n, (IPTR)&entry);
    if (!entry)
        return FALSE;
    snprintf(buffer, size, "%s|%s|%s", entry[0], entry[1], entry[2]);
    return TRUE;
}

void build_jump(LONG n)
{
    char **entry = NULL, *colon;
    struct doc *d;
    LONG line = 0, column = 0;
    char path[PATH_SIZE];

    DoMethod(gui_messages, MUIM_List_GetEntry, n < 0 ? MUIV_List_GetEntry_Active : n,
             (IPTR)&entry);
    if (!entry || StrToLong((CONST_STRPTR)entry[1], &line) <= 0 || line <= 0)
        return;
    if ((colon = strchr(entry[1], ':')))
        StrToLong((CONST_STRPTR)colon + 1, &column);
    d = docs_named(entry[0]);
    if (!d) {                                    /* an included file */
        snprintf(path, sizeof path, "%s", strchr(entry[0], ':') ? "" : job.directory);
        if (AddPart((STRPTR)path, (CONST_STRPTR)entry[0], sizeof path))
            d = doc_open(path);
    }
    if (d)
        doc_goto(d, line, column, TRUE);
}

/* --------------------------------------------------------------- start --- */

/* Starts a program with a window for its text that opens when it is needed. */
void run_program(const char *command, const char *title, const char *directory)
{
    char console[256], clean_title[80];
    BPTR lock = Lock((CONST_STRPTR)directory, ACCESS_READ), before = 0, window;
    LONG i;

    snprintf(clean_title, sizeof clean_title, "%s", title);
    for (i = 0; clean_title[i]; i++)
        if (clean_title[i] == '/')
            clean_title[i] = ' ';
    snprintf(console, sizeof console, "CON:20/40/600/200/%s/AUTO/CLOSE/WAIT", clean_title);
    window = Open((CONST_STRPTR)console, MODE_NEWFILE);
    if (lock)
        before = CurrentDir(lock);
    if (window && SystemTags((CONST_STRPTR)command, SYS_Input, window, SYS_Output, 0,
                             SYS_Asynch, TRUE, NP_StackSize, 65536, TAG_DONE) != -1) {
        gui_status(txt(MSG_STATUS_STARTED), title);
    } else {
        if (window)
            Close(window);
        gui_status(txt(MSG_ERR_START), title);
    }
    if (lock) {
        CurrentDir(before);
        UnLock(lock);
    }
}

void build_direct(struct doc *d)
{
    char tool[PATH_SIZE], command[COMMAND_SIZE], source[PATH_SIZE], directory[PATH_SIZE];
    char *text = doc_text(d);
    BOOL good;

    tool_path(tool);
    snprintf(source, sizeof source, "%s/%s", scratch, d->name);
    good = text && write_file(source, text);
    FreeVec(text);
    if (!good) {
        gui_status(txt(MSG_ERR_WRITE), source);
        return;
    }
    snprintf(command, sizeof command, "\"%s\" --dialect %s --direct \"%s\"", tool,
             build_dialect_word(d), source);
    doc_directory(d, directory);
    run_program(command, d->name, directory);
}

/* The compiler has ended. */
void build_done(void)
{
    char command[PATH_SIZE + 4];

    if (!working)
        return;
    working = FALSE;
    result = job.code;
    build_show(job.errors, job.source, job.name);
    if (job.kind == CONVERT) {
        build_show(job.output, job.source, job.name);
        converted += !result;
        if (!convert_next())
            gui_status(txt(MSG_STATUS_CONVERTED), converted);
        return;
    }
    DeleteFile((CONST_STRPTR)job.source);
    if (result) {
        gui_status("%s", txt(MSG_STATUS_FAILED));
    } else if (job.kind == COMPILE) {
        gui_status(txt(build_messages() ? MSG_STATUS_COMPILED_MESSAGES : MSG_STATUS_COMPILED),
                   job.to);
    } else {
        snprintf(command, sizeof command, "\"%s\"", job.to);
        run_program(command, job.name, job.directory);
    }
}
