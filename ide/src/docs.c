/*
 * MUIBasic5 - the texts: one tab with an editor for each of them.
 */
#include <stdio.h>
#include <string.h>
#include "ide.h"
#include "mb5_lex.h"
#include "mb5_qbasic.h"
#include "mb5_tok.h"

static struct List docs;
static struct MUI_CustomClass *titles_class;
static LONG untitled;

#define EACH(d) \
    for (d = (struct doc *)docs.lh_Head; d->node.ln_Succ; d = (struct doc *)d->node.ln_Succ)

/* ------------------------------------------------------------- files --- */

int text_add(void *ctx, const char *s, long length)
{
    struct text *t = ctx;
    char *more;

    if (t->used + length >= t->room) {
        more = AllocVec((t->used + length) * 2 + 1024, MEMF_ANY);
        if (!more)
            return 0;
        if (t->s)
            CopyMem(t->s, more, t->used);
        FreeVec(t->s);
        t->s = more;
        t->room = (t->used + length) * 2 + 1024;
    }
    CopyMem((APTR)s, t->s + t->used, length);
    t->used += length;
    t->s[t->used] = '\0';
    return 1;
}

char *read_file(const char *path, LONG *size)
{
    BPTR f = Open((CONST_STRPTR)path, MODE_OLDFILE);
    char *data = NULL;

    if (!f)
        return NULL;
    Seek(f, 0, OFFSET_END);
    *size = Seek(f, 0, OFFSET_BEGINNING);
    if (*size >= 0 && (data = AllocVec(*size + 1, MEMF_ANY | MEMF_CLEAR)) &&
        Read(f, data, *size) != *size) {
        FreeVec(data);
        data = NULL;
    }
    Close(f);
    return data;
}

BOOL write_file(const char *path, const char *text)
{
    BPTR f = Open((CONST_STRPTR)path, MODE_NEWFILE);
    LONG size = strlen(text);
    BOOL good;

    if (!f)
        return FALSE;
    good = Write(f, (APTR)text, size) == size;
    return Close(f) && good;
}

static void full_path(char *full, const char *path)
{
    BPTR lock = Lock((CONST_STRPTR)path, ACCESS_READ);

    snprintf(full, PATH_SIZE, "%s", path);
    if (lock) {
        if (!NameFromLock(lock, (STRPTR)full, PATH_SIZE))
            snprintf(full, PATH_SIZE, "%s", path);
        UnLock(lock);
    }
}

/* --------------------------------------------------------------- tabs --- */

static struct doc *of_tab(Object *tab)
{
    struct doc *d;

    EACH(d)
        if (d->tab == tab)
            return d;
    return NULL;
}

/* Number of the page, in the order of the tabs. */
static LONG place_of(const struct doc *d)
{
    struct List *all = (struct List *)value(gui_titles, MUIA_Group_ChildList);
    Object *state = (Object *)all->lh_Head, *o;
    LONG n;

    for (n = 0; (o = NextObject(&state)); n++)
        if (o == d->tab)
            return n;
    return -1;
}

struct doc *doc_current(void)
{
    LONG now;
    struct doc *d;

    if (!gui_pages || IsListEmpty(&docs))
        return NULL;
    now = (LONG)value(gui_pages, MUIA_Group_ActivePage);
    EACH(d)
        if (place_of(d) == now)
            return d;
    return (struct doc *)docs.lh_Head;
}

static void name_it(struct doc *d, const char *path)
{
    if (strcmp(d->path, path))
        *d->program = '\0';
    snprintf(d->path, sizeof d->path, "%s", path);
    if (*path)
        snprintf(d->name, sizeof d->name, "%s", (char *)FilePart((STRPTR)path));
    else
        snprintf(d->name, sizeof d->name, txt(MSG_UNTITLED), (long)++untitled);
}

/* Most words of QBasic are words of MUIBasic5. */
static void colours_of(struct doc *d)
{
    int dialect = build_dialect(d);

    SetAttrs(d->editor, MUIA_MB5Editor_Dialect, dialect == MB5_QBASIC ? MB5_MB5 : dialect,
             MUIA_MB5Editor_Capitals, prefs_capitals() ? dialect : 0, TAG_DONE);
}

static void label_it(struct doc *d)
{
    snprintf(d->label, sizeof d->label, "%s%s", d->name, doc_changed(d) ? " *" : "");
    set(d->tab, MUIA_Text_Contents, d->label);
    colours_of(d);
    gui_position();
}

/* A new text made from another file: its name, and where it belongs. */
void doc_call(struct doc *d, const char *name, const char *from)
{
    snprintf(d->name, sizeof d->name, "%s", name);
    full_path(d->home, from);
    *PathPart((STRPTR)d->home) = '\0';
    set(d->editor, MUIA_MB5Editor_Modified, TRUE);
    label_it(d);
}

void docs_settings(void)
{
    struct doc *d;

    EACH(d)
    {
        colours_of(d);
        prefs_editor(d->editor);
    }
    gui_position();
}

BOOL doc_changed(const struct doc *d)
{
    return value(d->editor, MUIA_MB5Editor_Modified) != 0;
}

/* Called by notifications: 0 the cursor has moved, 1 another page,
 * 2 and an editor: its text was changed or saved, 3 breakpoints,
 * 4 and a word: the mouse is over it. */
static ULONG changed(struct Hook *h __asm__("a0"), Object *o __asm__("a2"),
                     IPTR *what __asm__("a1"))
{
    struct doc *d;

    (void)h;
    (void)o;
    if (what[0] == 4) {                          /* the word below the mouse */
        gui_hint(commands_syntax((const char *)what[1]));
        return 0;
    }
    if (what[0] == 3) {
        debug_stops();
        return 0;
    }
    if (what[0] == 1) {
        if ((d = doc_current()))
            set(win, MUIA_Window_ActiveObject, d->editor);
    } else if (what[0] == 2) {
        EACH(d)
            if (d->editor == (Object *)what[1])
                label_it(d);
    }
    gui_position();
    return 0;
}
struct Hook docs_changed = {{NULL, NULL}, (HOOKFUNC)changed, NULL, NULL};

struct doc *doc_add(const char *path, const char *text, BOOL tokenised)
{
    struct doc *d = AllocVec(sizeof *d, MEMF_ANY | MEMF_CLEAR);
    Object *slider, *wide, *column, *outer;
    char *copy = NULL;
    int in_comment = 0;
    long words = 0;

    if (!d)
        return NULL;
    name_it(d, path);
    d->tokenised = tokenised;
    d->dialect = mb5_dialect_of(text, strlen(text));
    strcpy(d->label, d->name);
    slider = ScrollbarObject, End;
    wide = ScrollbarObject, MUIA_Group_Horiz, TRUE, End;
    d->editor = MB5EditorObject,
        InputListFrame,
        MUIA_CycleChain, TRUE,
        MUIA_TextEditor_ConvertTabs, FALSE,
        MUIA_TextEditor_Slider, (Tag)slider,
        MUIA_TextEditor_HorizontalSlider, (Tag)wide,
    End;
    column = !d->editor ? NULL : MB5LineNumbersObject,
        MUIA_Font, MUIV_Font_Fixed,
        MUIA_Background, MUII_TextBack,
        MUIA_MB5LineNumbers_Editor, (Tag)d->editor,
        MUIA_MB5LineNumbers_Slider, (Tag)slider,
    End;
    d->page = VGroup,
        MUIA_Group_Spacing, 0,
        Child, HGroup,
            MUIA_Group_Spacing, 0,
            Child, (Tag)column,
            Child, (Tag)d->editor,
            Child, (Tag)slider,
        End,
        Child, (Tag)wide,
    End;
    d->tab = TextObject,
        MUIA_Font, MUIV_Font_Normal,
        MUIA_Text_Contents, (Tag)d->label,
        MUIA_Text_SetMax, TRUE,
    End;
    if (!d->page || !d->tab) {
        if (d->page)
            MUI_DisposeObject(d->page);
        if (d->tab)
            MUI_DisposeObject(d->tab);
        FreeVec(d);
        return NULL;
    }
    colours_of(d);
    prefs_editor(d->editor);
    if (prefs_capitals() && (copy = AllocVec(strlen(text) + 1, MEMF_ANY))) {
        strcpy(copy, text);
        words = mb5_lex_capitals(copy, strlen(copy), (enum mb5_dialect)build_dialect(d),
                                 &in_comment);
    }
    DoMethod(d->editor, MUIM_MB5Editor_SetText, (IPTR)(copy ? copy : text));
    FreeVec(copy);

    outer = (Object *)value(gui_pages, MUIA_Parent);
    DoMethod(outer, MUIM_Group_InitChange);
    DoMethod(gui_pages, MUIM_Group_InitChange);
    DoMethod(gui_titles, MUIM_Group_InitChange);
    DoMethod(gui_titles, OM_ADDMEMBER, (IPTR)d->tab);
    DoMethod(gui_titles, MUIM_Group_ExitChange);
    DoMethod(gui_pages, OM_ADDMEMBER, (IPTR)d->page);
    AddTail(&docs, (struct Node *)d);
    set(gui_pages, MUIA_Group_ActivePage, MUIV_Group_ActivePage_Last);
    DoMethod(gui_pages, MUIM_Group_ExitChange);
    DoMethod(outer, MUIM_Group_ExitChange);

    DoMethod(d->editor, MUIM_Notify, MUIA_TextEditor_CursorX, MUIV_EveryTime,
             (IPTR)app, 3, MUIM_CallHook, (IPTR)&docs_changed, 0);
    DoMethod(d->editor, MUIM_Notify, MUIA_TextEditor_CursorY, MUIV_EveryTime,
             (IPTR)app, 3, MUIM_CallHook, (IPTR)&docs_changed, 0);
    DoMethod(d->editor, MUIM_Notify, MUIA_MB5Editor_Modified, MUIV_EveryTime,
             (IPTR)app, 4, MUIM_CallHook, (IPTR)&docs_changed, 2, (IPTR)d->editor);
    DoMethod(d->editor, MUIM_Notify, MUIA_MB5Editor_Marks, MUIV_EveryTime,
             (IPTR)app, 3, MUIM_CallHook, (IPTR)&docs_changed, 3);
    DoMethod(d->editor, MUIM_Notify, MUIA_MB5Editor_Word, MUIV_EveryTime,
             (IPTR)app, 4, MUIM_CallHook, (IPTR)&docs_changed, 4, MUIV_TriggerValue);
    if (words)                                   /* other than in the file */
        set(d->editor, MUIA_MB5Editor_Modified, TRUE);
    doc_show(d);
    return d;
}

void doc_show(struct doc *d)
{
    set(gui_pages, MUIA_Group_ActivePage, place_of(d));
    set(win, MUIA_Window_ActiveObject, d->editor);
    gui_position();
}

/* Takes the tab away without asking. There is always one text. */
static void drop(struct IClass *cl, Object *titles, struct doc *d, Msg msg)
{
    Remove((struct Node *)d);
    if (IsListEmpty(&docs))
        doc_add("", "", FALSE);
    set(win, MUIA_Window_ActiveObject, MUIV_Window_ActiveObject_None);
    DoSuperMethodA(cl, titles, msg);             /* frees tab and page */
    FreeVec(d);
    doc_show(doc_current());
}

static BOOL dropping;

static IPTR titles_dispatcher(struct IClass *cl __asm__("a0"), Object *obj __asm__("a2"),
                              Msg msg __asm__("a1"))
{
    struct doc *d;

    if (msg->MethodID == MUIM_Title_Close) {
        d = of_tab(((struct MUIP_Title_Close *)msg)->tito);
        if (d && dropping)
            drop(cl, obj, d, msg);
        else if (d)
            doc_close(d, FALSE);
        return 0;
    }
    return DoSuperMethodA(cl, obj, msg);
}

BOOL docs_init(void)
{
    NewList(&docs);
    titles_class = MUI_CreateCustomClass(NULL, (CONST_STRPTR)MUIC_Title, NULL, 0,
                                         (APTR)titles_dispatcher);
    if (!titles_class)
        return FALSE;
    gui_titles = NewObject(titles_class->mcc_Class, NULL,
                           MUIA_Title_Closable, TRUE, MUIA_CycleChain, TRUE, TAG_DONE);
    return gui_titles != NULL;
}

/* After the application object is gone. */
void docs_exit(void)
{
    struct Node *n;

    while (docs.lh_Head && (n = RemHead(&docs)))
        FreeVec(n);
    if (titles_class)
        MUI_DeleteCustomClass(titles_class);
}

/* ------------------------------------------------------ what users do --- */

struct doc *doc_find(const char *path)
{
    struct doc *d;
    char full[PATH_SIZE];

    full_path(full, path);
    EACH(d)
        if (*d->path && !Stricmp((CONST_STRPTR)d->path, (CONST_STRPTR)full))
            return d;
    return NULL;
}

struct doc *docs_named(const char *name)
{
    struct doc *d;

    EACH(d)
        if (!strcmp(d->name, name))
            return d;
    return NULL;
}

struct doc *doc_open(const char *path)
{
    struct doc *d = doc_find(path), *empty;
    struct text plain = {NULL, 0, 0};
    LONG size;
    long line = 0;
    char *data, full[PATH_SIZE];
    int result, tokenised;

    if (d) {
        doc_show(d);
        return d;
    }
    full_path(full, path);
    data = read_file(full, &size);
    if (!data) {
        gui_status(txt(MSG_ERR_READ), path);
        return NULL;
    }
    tokenised = mb5_tok_is((unsigned char *)data, size);
    if (tokenised) {
        result = mb5_tok_list((unsigned char *)data, size, text_add, &plain, &line);
        FreeVec(data);
        data = plain.s;
        if (result != MB5_TOK_OK) {
            FreeVec(data);
            if (result == MB5_TOK_STOPPED || result == MB5_TOK_MEMORY)
                gui_status("%s", txt(MSG_ERR_MEMORY));
            else
                gui_status(txt(MSG_ERR_DAMAGED), path, line);
            return NULL;
        }
    }
    empty = doc_current();
    if (empty && (*empty->path || value(empty->editor, MUIA_MB5Editor_Edits) ||
                  value(empty->editor, MUIA_MB5Editor_Lines) > 1))
        empty = NULL;
    d = doc_add(full, data ? data : "", tokenised);
    FreeVec(data);
    if (!d) {
        gui_status("%s", txt(MSG_ERR_MEMORY));
        return NULL;
    }
    if (empty) {                                 /* nobody has used it */
        doc_close(empty, TRUE);
        doc_show(d);
    }
    gui_status(txt(tokenised ? MSG_STATUS_DETOKENISED : MSG_STATUS_LOADED), d->name);
    return d;
}

static void comment(char *to, LONG size, const char *format, const char *text)
{
    LONG n = strlen(to);

    if (!*text)
        return;
    snprintf(to + n, size - n, "' ");
    n = strlen(to);
    snprintf(to + n, size - n, format, text);
    n = strlen(to);
    snprintf(to + n, size - n, "\n");
}

/* A new text for programs that run on this system. */
struct doc *doc_template(int system, int dialect)
{
    static const char *const names[] = {"", "AMIGABASIC", "ACE", "", "MB5"};
    char text[1024] = "", date[24];
    LONG size = sizeof text;
    struct ClockData when;
    ULONG seconds, micros;

    /* This line goes with the text wherever it is saved. */
    if (dialect)
        snprintf(text, size, "REM $DIALECT %s\n",
                 dialect == MB5_QBASIC ? "QBASIC" : names[dialect]);
    CurrentTime(&seconds, &micros);
    Amiga2Date(seconds, &when);
    snprintf(date, sizeof date, "%04d-%02d-%02d", when.year % 10000, when.month % 100, when.mday % 100);
    comment(text, size, txt(MSG_TEMPLATE_AUTHOR), prefs_author());
    comment(text, size, "%s", prefs_company());
    comment(text, size, "%s", prefs_email());
    comment(text, size, txt(MSG_TEMPLATE_DATE), date);
    comment(text, size, txt(MSG_TEMPLATE_TARGET), system == 2 ? "2.0" : "3.0");
    snprintf(text + strlen(text), size - strlen(text), "\n");
    if (system == 2)
        gui_target(0, 0);
    else
        gui_target(prefs_cpu(), prefs_fpu());
    return doc_add("", text, FALSE);
}

char *doc_text(struct doc *d)
{
    char *text = (char *)DoMethod(d->editor, MUIM_MB5Editor_GetText);
    int dialect = text ? mb5_dialect_of(text, strlen(text)) : d->dialect;

    if (dialect != d->dialect) {                 /* typed since the last time */
        d->dialect = dialect;
        colours_of(d);
        gui_position();
    }
    return text;
}

BOOL doc_save_to(struct doc *d, const char *path)
{
    char *text = doc_text(d), full[PATH_SIZE];
    BOOL good = text && write_file(path, text);

    if (!good) {
        gui_status(txt(text ? MSG_ERR_WRITE : MSG_ERR_MEMORY), path);
        FreeVec(text);
        return FALSE;
    }
    FreeVec(text);
    full_path(full, path);
    name_it(d, full);
    d->tokenised = FALSE;
    set(d->editor, MUIA_MB5Editor_Modified, FALSE);
    label_it(d);
    gui_status(txt(MSG_STATUS_SAVED), d->name);
    return TRUE;
}

static BOOL save_or_tell(struct doc *d, const char *path)
{
    if (doc_save_to(d, path))
        return TRUE;
    ask(MSG_REQ_OK, "%s", gui_status_text());
    return FALSE;
}

BOOL doc_save_as(struct doc *d)
{
    char path[PATH_SIZE];
    BPTR lock;

    if (*d->path) {
        strcpy(path, d->path);
    } else {
        doc_directory(d, path);
        AddPart((STRPTR)path, (CONST_STRPTR)d->name, sizeof path - 5);
        strcat(path, ".bas");
    }
    if (!gui_file(path, MSG_ASL_SAVE, TRUE, "#?.(bas|b)", NULL))
        return FALSE;
    if ((lock = Lock((CONST_STRPTR)path, ACCESS_READ))) {
        UnLock(lock);
        if (ask(MSG_REQ_OVERWRITE_GADS, txt(MSG_REQ_OVERWRITE),
                (char *)FilePart((STRPTR)path)) != 1)
            return FALSE;
    }
    return save_or_tell(d, path);
}

/* A tokenised file is not replaced by plain text without asking. */
BOOL doc_save(struct doc *d)
{
    char path[PATH_SIZE];

    if (!*d->path || d->tokenised)
        return doc_save_as(d);
    strcpy(path, d->path);
    return save_or_tell(d, path);
}

BOOL doc_close(struct doc *d, BOOL force)
{
    LONG answer;

    if (!force && doc_changed(d)) {
        doc_show(d);
        answer = ask(MSG_REQ_UNSAVED_GADS, txt(MSG_REQ_UNSAVED), d->name);
        if (!answer || (answer == 1 && !doc_save(d)))
            return FALSE;
    }
    dropping = TRUE;
    DoMethod(gui_titles, MUIM_Title_Close, (IPTR)d->tab);
    dropping = FALSE;
    return TRUE;
}

BOOL docs_may_quit(void)
{
    char names[1024] = "";
    LONG answer;
    struct doc *d;

    EACH(d)
        if (doc_changed(d) && strlen(names) < sizeof names - 120) {
            strcat(names, d->name);
            strcat(names, "\n");
        }
    if (!*names)
        return ask(MSG_REQ_QUIT_GADS, "%s", txt(MSG_REQ_QUIT)) == 1;
    answer = ask(MSG_REQ_QUIT_UNSAVED_GADS, txt(MSG_REQ_QUIT_UNSAVED), names);
    if (answer != 1)
        return answer == 2;
    EACH(d)
        if (doc_changed(d)) {
            doc_show(d);
            if (!doc_save(d))
                return FALSE;
        }
    return TRUE;
}

void docs_no_line(void)
{
    struct doc *d;

    EACH(d)
        if (value(d->editor, MUIA_MB5Editor_Current))
            set(d->editor, MUIA_MB5Editor_Current, 0);
}

LONG docs_stops(void (*stop)(struct doc *d, LONG line))
{
    struct doc *d;
    LONG line, count = 0;

    EACH(d)
        for (line = 0; (line = DoMethod(d->editor, MUIM_MB5Editor_NextStop, line)); count++)
            if (stop)
                stop(d, line);
    return count;
}

/* With mark the whole line is marked. */
void doc_goto(struct doc *d, LONG line, LONG column, BOOL mark)
{
    doc_show(d);
    set(d->editor, MUIA_TextEditor_CursorY, line > 0 ? line - 1 : 0);
    set(d->editor, MUIA_TextEditor_CursorX, column > 0 && !mark ? column - 1 : 0);
    if (mark && line > 0)
        DoMethod(d->editor, MUIM_TextEditor_MarkText, 0, line - 1, 1000, line - 1);
    gui_position();
}

/* Where the text is; for a new one where projects are. */
void doc_directory(const struct doc *d, char *path)
{
    if (*d->path) {
        strcpy(path, d->path);
        *PathPart((STRPTR)path) = '\0';
    } else {
        snprintf(path, PATH_SIZE, "%s", *d->home ? d->home : prefs_path());
    }
}
