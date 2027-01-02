/*
 * MUIBasic5 - the MUI GUI builder: a tree of objects, their properties and the
 * program made from them. The model is core/src/mb5_gui.c, the preview preview.c.
 */
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include "ide.h"
#include "mb5_gui.h"

#define UNDO 30
#define ROWS 16

static Object *window, *tree, *holder, *rows, *info;
static struct mb5_gui *root, *chosen;
static char path[PATH_SIZE], title[PATH_SIZE], info_text[256];
static BOOL changed, preview_on, preview_old;

static const char *text(const struct mb5_gui *g, const char *name) { return mb5_gui_get(g, name); }

static const char *kind_text(enum mb5_gui_kind kind) { return txt(MSG_GUIK_APPLICATION + kind); }

static void tell(const char *s)
{
    snprintf(info_text, sizeof info_text, "%s", s);
    set(info, MUIA_Text_Contents, info_text);
}

static const struct mb5_gui *window_of(const struct mb5_gui *g)
{
    while (g && g->kind != MB5_GUI_WINDOW)
        g = g->parent;
    return g;
}

/* Shows the window with the chosen object. */
static void preview(void)
{
    const struct mb5_gui *w = window_of(chosen);

    preview_old = FALSE;
    if (!preview_on)
        return;
    if (!w)
        w = root->child;
    if (!w)
        preview_close();
    else if (!preview_open(w))
        tell(txt(MSG_GUI_NO_PREVIEW));
}

/* --------------------------------------------------------------- undo --- */

static char *undo[UNDO];
static LONG undo_place[UNDO], undos;
static const void *last_what;                    /* typing is one step */
static struct mb5_gui *last_item;

static LONG place_of(const struct mb5_gui *item)
{
    const struct mb5_gui *g;
    LONG n = 0;

    for (g = root; g && g != item; g = mb5_gui_next(g, root))
        n++;
    return g ? n : 0;
}

static struct mb5_gui *at_place(LONG n)
{
    struct mb5_gui *g, *last = root;

    for (g = root; g && n-- >= 0; g = mb5_gui_next(g, root))
        last = g;
    return last;
}

static void forget(void)
{
    while (undos)
        free(undo[--undos]);
    last_what = last_item = NULL;
}

static void show_title(void)
{
    snprintf(title, sizeof title, txt(MSG_GUI_TITLE),
             *path ? (char *)FilePart((STRPTR)path) : txt(MSG_GUI_UNTITLED), changed ? " *" : "");
    set(window, MUIA_Window_Title, title);
}

/* Before a change. Changes of the same thing one after another are one step. */
static void remember(const void *what)
{
    LONG i;
    char *now;

    if (!what || what != last_what || chosen != last_item) {
        now = mb5_gui_write(root);
        if (now) {
            if (undos == UNDO) {
                free(undo[0]);
                for (i = 1; i < UNDO; i++) {
                    undo[i - 1] = undo[i];
                    undo_place[i - 1] = undo_place[i];
                }
                undos--;
            }
            undo_place[undos] = place_of(chosen);
            undo[undos++] = now;
        }
    }
    last_what = what;
    last_item = chosen;
}

static void has_changed(void)
{
    preview_old = TRUE;
    if (!changed) {
        changed = TRUE;
        show_title();
    }
}

/* What it is and its name. */
static const char *called(const struct mb5_gui *g)
{
    static char s[80];

    snprintf(s, sizeof s, *g->name ? "%s %s" : "%s", kind_text(g->kind), g->name);
    return s;
}

static void tell_about(const char *what, LONG message)
{
    snprintf(info_text, sizeof info_text, txt(message), what);
    set(info, MUIA_Text_Contents, info_text);
}

/* Nothing has come of it; the step kept last is not needed. */
static BOOL nothing(const char *what, LONG message)
{
    if (undos)
        free(undo[--undos]);
    tell_about(what, message);
    return FALSE;
}

/* --------------------------------------------------------- properties --- */

static const struct mb5_gui_about *row[ROWS];    /* NULL: the name */
static LONG row_count;
static char old_name[32];                        /* before typing */

/* The *OPEN of other objects go with a window, but only when its name is complete. */
static void settle(void)
{
    char name[32];

    if (!chosen || !strcmp(chosen->name, old_name))
        return;
    strcpy(name, chosen->name);
    strcpy(chosen->name, old_name);
    mb5_gui_rename(root, chosen, name);
    strcpy(old_name, name);
}

/* A notification of field what[0], what[1] is its new value. */
static ULONG typed(struct Hook *h __asm__("a0"), Object *o __asm__("a2"),
                   IPTR *what __asm__("a1"))
{
    const struct mb5_gui_about *a;
    const char *v = (const char *)what[1], *s;
    char choice[40];
    LONG n = what[1];

    (void)h;
    (void)o;
    if (!chosen || (LONG)what[0] >= row_count)
        return 0;
    a = row[what[0]];
    remember(a ? (const void *)a : (const void *)old_name);
    if (!a) {
        snprintf(chosen->name, sizeof chosen->name, "%s", v);
    } else {
        if (a->type == MB5_GUI_P_FLAG) {
            v = n ? "1" : "0";
        } else if (a->type == MB5_GUI_P_CHOICE) {
            for (s = a->choices; n && *s; s++)
                n -= *s == '|';
            for (n = 0; *s && *s != '|' && n < (LONG)sizeof choice - 1; )
                choice[n++] = *s++;
            choice[n] = '\0';
            v = choice;
        }
        mb5_gui_set(chosen, a->name, v);
    }
    has_changed();
    DoMethod(tree, MUIM_List_Redraw, MUIV_List_Redraw_Active, 0);
    if (a && (a->type == MB5_GUI_P_FLAG || a->type == MB5_GUI_P_CHOICE))
        DoMethod(app, MUIM_Application_ReturnID, ID_GUI_REFRESH);
    return 0;
}
static struct Hook typed_hook = {{NULL, NULL}, (HOOKFUNC)typed, NULL, NULL};

static const char *word_text(const char *word, const char *const *words, LONG first)
{
    LONG i;

    for (i = 0; words[i]; i++)
        if (!strcmp(words[i], word))
            return txt(first + i);
    return word;
}

static const char *property_text(const char *name)
{
    static const char *const names[] = {         /* as in the catalogue */
        "Title", "Version", "Author", "Copyright", "Description", "Base", "Direction", "Open",
        "OnClose", "ID", "Columns", "Frame", "SameSize", "Spacing", "Titles", "Text", "Align",
        "OnClick", "MaxLen", "Accept", "Secret", "OnEnter", "Checked", "OnChange", "Entries",
        "Active", "Min", "Max", "Value", "OnSelect", "OnDoubleClick", "Key", "Checkable",
        "Disabled", "OnChoose", "Help", "Weight", "Width", "Height", NULL
    };

    return word_text(name, names, MSG_GUIP_TITLE);
}

/* Tells typed() about every change of o, which shows property n. */
static Object *watched(Object *o, ULONG attribute, LONG n)
{
    if (o) {
        set(o, MUIA_CycleChain, TRUE);
        DoMethod(o, MUIM_Notify, attribute, MUIV_EveryTime,
                 (IPTR)app, 4, MUIM_CallHook, (IPTR)&typed_hook, n, MUIV_TriggerValue);
    }
    return o;
}

static Object *line_of(const char *contents, LONG most, const char *accept, LONG n)
{
    Object *o = StringObject,
        StringFrame,
        MUIA_String_MaxLen, most,
        MUIA_String_Contents, (Tag)contents,
        accept ? MUIA_String_Accept : TAG_IGNORE, (Tag)accept,
    End;

    if (watched(o, MUIA_String_Contents, n))
        DoMethod(o, MUIM_Notify, MUIA_String_Acknowledge, MUIV_EveryTime,
                 (IPTR)app, 2, MUIM_Application_ReturnID, ID_GUI_REFRESH);
    return o;
}

/* What an event can do without a SUB. */
static const char **events(void)
{
    static char names[20][48];
    static const char *all[23];
    const struct mb5_gui *w;
    LONG n = 0, i = 0;

    all[n++] = "*QUIT";
    all[n++] = "*CLOSE";
    for (w = root->child; w && i < 20; w = w->next)
        if (*w->name) {
            snprintf(names[i], sizeof names[0], "*OPEN %s", w->name);
            all[n++] = names[i++];
        }
    all[n] = NULL;
    return all;
}

/* The entries must stay as long as the gadget, so there are some for two of them. */
static Object *choices(const struct mb5_gui_about *a, LONG n)
{
    static const char *const words[] = {"vertical", "horizontal", "left", "center", "right", NULL};
    static const char *all[2][4];
    static LONG turn;
    const char **shown = all[turn ^= 1], *s = a->choices;
    char word[40];
    LONG i = 0, k, active = 0;

    while (*s && i < 3) {
        for (k = 0; *s && *s != '|' && k < (LONG)sizeof word - 1; )
            word[k++] = *s++;
        word[k] = '\0';
        s += *s == '|';
        if (!strcmp(word, text(chosen, a->name)))
            active = i;
        shown[i++] = word_text(word, words, MSG_GUIC_VERTICAL);
    }
    shown[i] = NULL;
    return watched(CycleObject,
        MUIA_Cycle_Entries, (Tag)shown,
        MUIA_Cycle_Active, active,
    End, MUIA_Cycle_Active, n);
}

static Object *field(const struct mb5_gui_about *a, LONG n)
{
    const char *v = text(chosen, a->name);
    Object *o;

    switch (a->type) {
    case MB5_GUI_P_FLAG:
        o = CheckMark(atol(v) != 0);
        return HGroup, Child, watched(o, MUIA_Selected, n), Child, HSpace(0), End;
    case MB5_GUI_P_CHOICE:
        return choices(a, n);
    case MB5_GUI_P_EVENT:
        o = line_of(v, 48, NULL, n);
        return PoplistObject,
            MUIA_ShortHelp, (Tag)txt(MSG_GUI_HINT_EVENT),
            MUIA_Popstring_String, (Tag)o,
            MUIA_Popstring_Button, (Tag)PopButton(MUII_PopUp),
            MUIA_Poplist_Array, (Tag)events(),
        End;
    case MB5_GUI_P_NUMBER:
        return line_of(v, 12, "-0123456789", n);
    default:
        o = line_of(v, 1000, NULL, n);
        if (o && a->type == MB5_GUI_P_ENTRIES)
            set(o, MUIA_ShortHelp, txt(MSG_GUI_HINT_ENTRIES));
        return o;
    }
}

static BOOL has_name(const struct mb5_gui *g)
{
    return g->kind != MB5_GUI_APPLICATION && g->kind != MB5_GUI_SEPARATOR &&
           g->kind != MB5_GUI_MENUS;
}

static void add_row(Object *group, const struct mb5_gui_about *a)
{
    Object *label = Label2(a ? property_text(a->name) : txt(MSG_GUI_NAME)), *o;

    row[row_count] = a;
    o = a ? field(a, row_count) : line_of(chosen->name, sizeof chosen->name,
        "ABCDEFGHIJKLMNOPQRSTUVWXYZabcdefghijklmnopqrstuvwxyz0123456789_", row_count);
    if (label && o) {
        DoMethod(group, OM_ADDMEMBER, (IPTR)label);
        DoMethod(group, OM_ADDMEMBER, (IPTR)o);
        row_count++;
    } else {
        if (label)
            MUI_DisposeObject(label);
        if (o)
            MUI_DisposeObject(o);
    }
}

/* One line for each property of the chosen object. */
static void show_rows(void)
{
    const struct mb5_gui_about *a;
    Object *columns;
    LONG i;

    set(window, MUIA_Window_ActiveObject, MUIV_Window_ActiveObject_None);
    DoMethod(holder, MUIM_Group_InitChange);
    if (rows) {
        DoMethod(holder, OM_REMMEMBER, (IPTR)rows);
        MUI_DisposeObject(rows);
    }
    row_count = 0;
    strcpy(old_name, chosen->name);
    columns = ColGroup(2), End;
    rows = VGroup, Child, columns, Child, VSpace(0), End;
    if (rows) {
        if (has_name(chosen))
            add_row(columns, NULL);
        for (i = 0; row_count < ROWS && (a = mb5_gui_about(chosen->kind, i)); i++)
            add_row(columns, a);
        DoMethod(holder, OM_ADDMEMBER, (IPTR)rows);
    }
    DoMethod(holder, MUIM_Group_ExitChange);
}

/* --------------------------------------------------------------- tree --- */

static LONG display(struct Hook *h __asm__("a0"), const char **column __asm__("a2"),
                    struct mb5_gui *g __asm__("a1"))
{
    static char kind[80];
    const struct mb5_gui *p;
    LONG n = 0;

    (void)h;
    if (!g)
        return 0;
    for (p = g->parent; p && n < 40; p = p->parent)
        n += 2;
    memset(kind, ' ', n);
    snprintf(kind + n, sizeof kind - n, "%s", kind_text(g->kind));
    column[0] = kind;
    column[1] = g->name;
    column[2] = *text(g, "Title") ? text(g, "Title") : text(g, "Text");
    return 0;
}
static struct Hook display_hook = {{NULL, NULL}, (HOOKFUNC)display, NULL, NULL};

/* The tree again after a change of its objects. */
static void show_tree(void)
{
    struct mb5_gui *g;

    set(tree, MUIA_List_Quiet, TRUE);
    DoMethod(tree, MUIM_List_Clear);
    for (g = root; g; g = mb5_gui_next(g, root))
        DoMethod(tree, MUIM_List_InsertSingle, (IPTR)g, MUIV_List_Insert_Bottom);
    DoMethod(tree, MUIM_NoNotifySet, MUIA_List_Active, place_of(chosen));
    set(tree, MUIA_List_Quiet, FALSE);
    DoMethod(tree, MUIM_List_Jump, MUIV_List_Jump_Active);
}

static void show_all(void)
{
    show_tree();
    show_rows();
    show_title();
    preview();
}

static void choose(struct mb5_gui *g)
{
    const struct mb5_gui *before = window_of(chosen), *now = window_of(g);

    settle();
    if (g == chosen)
        return;
    chosen = g;
    show_rows();
    if ((LONG)value(tree, MUIA_List_Active) != place_of(g))
        DoMethod(tree, MUIM_NoNotifySet, MUIA_List_Active, place_of(g));
    if (preview_old || (now && now != before))
        preview();
}

/* -------------------------------------------------------------- files --- */

static void take(struct mb5_gui *model, const char *from)
{
    preview_close();
    DoMethod(tree, MUIM_List_Clear);             /* it has pointers into the old one */
    forget();
    mb5_gui_free(root);
    root = model;
    chosen = model->child ? model->child : model;
    snprintf(path, sizeof path, "%s", from);
    changed = FALSE;
    show_all();
    tell(txt(MSG_GUI_READY));
}

static BOOL fresh(void)
{
    struct mb5_gui *model = mb5_gui_new(MB5_GUI_APPLICATION, ""), *w;

    w = model ? mb5_gui_add(model, model, MB5_GUI_WINDOW, "main") : NULL;
    if (!w || !mb5_gui_set(w, "Title", kind_text(MB5_GUI_WINDOW))) {
        mb5_gui_free(model);
        gui_status("%s", txt(MSG_ERR_MEMORY));
        return FALSE;
    }
    take(model, "");
    return TRUE;
}

static BOOL write_to(const char *to)
{
    char *s;
    BOOL good;

    settle();
    s = mb5_gui_write(root);
    good = s && write_file(to, s);
    if (!good) {
        gui_status(txt(s ? MSG_ERR_WRITE : MSG_ERR_MEMORY), to);
        ask(MSG_REQ_OK, "%s", gui_status_text());
    } else {
        if (to != path)
            snprintf(path, sizeof path, "%s", to);
        changed = FALSE;
        show_title();
        snprintf(info_text, sizeof info_text, txt(MSG_GUI_SAVED), (char *)FilePart((STRPTR)path));
        set(info, MUIA_Text_Contents, info_text);
    }
    free(s);
    return good;
}

static BOOL ends_with(const char *s, const char *end)
{
    LONG n = (LONG)strlen(s) - (LONG)strlen(end);

    return n >= 0 && !Stricmp((CONST_STRPTR)s + n, (CONST_STRPTR)end);
}

static BOOL save(BOOL as)
{
    char to[PATH_SIZE];
    BPTR lock;

    if (*path && !as)
        return write_to(path);
    if (*path) {
        strcpy(to, path);
    } else {
        doc_directory(doc_current(), to);
        AddPart((STRPTR)to, (CONST_STRPTR)"gui.mbgui", sizeof to);
    }
    if (!gui_file(to, MSG_GUI_ASL_SAVE, TRUE, "#?.mbgui", NULL))
        return FALSE;
    if (!ends_with(to, ".mbgui") && strlen(to) < sizeof to - 7)
        strcat(to, ".mbgui");
    if ((lock = Lock((CONST_STRPTR)to, ACCESS_READ))) {
        UnLock(lock);
        if (ask(MSG_REQ_OVERWRITE_GADS, txt(MSG_REQ_OVERWRITE),
                (char *)FilePart((STRPTR)to)) != 1)
            return FALSE;
    }
    return write_to(to);
}

BOOL builder_may_quit(void)
{
    LONG answer;

    if (!changed)
        return TRUE;
    answer = ask(MSG_REQ_UNSAVED_GADS, txt(MSG_REQ_UNSAVED),
                 *path ? (char *)FilePart((STRPTR)path) : txt(MSG_GUI_UNTITLED));
    return answer == 2 || (answer == 1 && save(FALSE));
}

BOOL builder_is_file(const char *name) { return ends_with(name, ".mbgui"); }

static BOOL load(const char *from)
{
    struct mb5_gui *model;
    char message[80], full[PATH_SIZE], *data;
    LONG size;
    long line = 0;
    BPTR lock;

    data = read_file(from, &size);
    if (!data) {
        gui_status(txt(MSG_ERR_READ), from);
        return FALSE;
    }
    model = mb5_gui_read(data, size, &line, message);
    FreeVec(data);
    if (!model) {
        gui_status(txt(MSG_GUI_BAD_FILE), (char *)FilePart((STRPTR)from), line, message);
        return FALSE;
    }
    snprintf(full, sizeof full, "%s", from);
    if ((lock = Lock((CONST_STRPTR)from, ACCESS_READ))) {
        if (!NameFromLock(lock, (STRPTR)full, sizeof full))
            snprintf(full, sizeof full, "%s", from);
        UnLock(lock);
    }
    take(model, full);
    return TRUE;
}

/* NULL: only the window. */
BOOL builder_open(const char *file)
{
    if (!root && !fresh())
        return FALSE;
    if (file) {
        if (!builder_may_quit())
            return TRUE;                         /* the user wants to keep the old one */
        if (!load(file))
            return FALSE;
    }
    set(window, MUIA_Window_Open, TRUE);
    return value(window, MUIA_Window_Open) != 0;
}

static void open_chosen(const char *file)
{
    if (!builder_open(file))
        ask(MSG_REQ_OK, "%s", gui_status_text());
}

/* ------------------------------------------------------------ program --- */

/* Makes or renews the program in its tab. Nothing is written but the .mbgui. */
static BOOL program(void)
{
    enum mb5_gui_wrong why;
    const struct mb5_gui *bad;
    char to[PATH_SIZE], *old = NULL, *made;
    struct doc *d;
    BPTR lock;
    LONG line;

    settle();
    bad = mb5_gui_check(root, &why);
    if (bad) {
        choose((struct mb5_gui *)bad);
        snprintf(info_text, sizeof info_text, txt(MSG_GUI_BAD), kind_text(bad->kind), bad->name,
                 txt(MSG_GUIW_NAME + why - 1));
        set(info, MUIA_Text_Contents, info_text);
        return FALSE;
    }
    if ((changed || !*path) && !save(FALSE))
        return FALSE;
    strcpy(to, path);
    if (ends_with(to, ".mbgui"))
        to[strlen(to) - 6] = '\0';
    strcat(to, ".bas");
    d = doc_find(to);
    if (!d && (lock = Lock((CONST_STRPTR)to, ACCESS_READ))) {
        UnLock(lock);
        d = doc_open(to);
        if (!d) {
            tell(gui_status_text());
            return FALSE;
        }
    }
    if (d)
        old = doc_text(d);
    made = !d || old ? mb5_gui_program(root, old, path) : NULL;
    if (!made) {
        FreeVec(old);
        tell(txt(MSG_ERR_MEMORY));
        return FALSE;
    }
    if (!d) {
        d = doc_add(to, made, FALSE);
        if (d)
            set(d->editor, MUIA_MB5Editor_Modified, TRUE);
    } else if (strcmp(made, old)) {
        line = value(d->editor, MUIA_TextEditor_CursorY);
        DoMethod(d->editor, MUIM_MB5Editor_SetText, (IPTR)made);
        set(d->editor, MUIA_TextEditor_CursorY, line);
        set(d->editor, MUIA_MB5Editor_Modified, TRUE);
    }
    FreeVec(old);
    free(made);
    if (!d) {
        tell(txt(MSG_ERR_MEMORY));
        return FALSE;
    }
    doc_show(d);
    gui_status(txt(MSG_GUI_MADE), d->name);
    tell(gui_status_text());
    return TRUE;
}

/* ------------------------------------------------------------- editing --- */

static BOOL now_chosen(struct mb5_gui *g)
{
    chosen = g;
    has_changed();
    show_all();
    return TRUE;
}

static BOOL add(enum mb5_gui_kind kind)
{
    static const char *const names[MB5_GUI_KINDS] = {
        "", "window", "", "", "", "text", "button", "string", "check", "cycle", "radio",
        "slider", "gauge", "list", "", "", "", "", "item", ""
    };
    struct mb5_gui *g, *page;
    char name[32] = "";
    LONG i;

    settle();
    remember(NULL);
    if (*names[kind])
        mb5_gui_free_name(root, names[kind], name);
    g = mb5_gui_add(root, chosen, kind, name);
    if (!g)
        return nothing(kind_text(kind), MSG_GUI_NO_WINDOW);
    if (kind == MB5_GUI_WINDOW || kind == MB5_GUI_MENU || kind == MB5_GUI_ITEM)
        mb5_gui_set(g, "Title", kind_text(kind));
    if (kind == MB5_GUI_LABEL || kind == MB5_GUI_TEXT || kind == MB5_GUI_BUTTON)
        mb5_gui_set(g, "Text", kind_text(kind));
    if (kind == MB5_GUI_CYCLE || kind == MB5_GUI_RADIO)
        mb5_gui_set(g, "Entries", txt(MSG_GUI_ENTRIES));
    if (g->parent->kind == MB5_GUI_MENU && !*text(g->parent, "Title"))
        mb5_gui_set(g->parent, "Title", kind_text(MB5_GUI_MENU));
    if (kind == MB5_GUI_REGISTER) {
        mb5_gui_set(g, "Titles", txt(MSG_GUI_ENTRIES));
        for (i = 0; i < 2; i++) {
            page = mb5_gui_new(MB5_GUI_GROUP, "");
            if (page)
                mb5_gui_insert(g, NULL, page);
        }
    }
    return now_chosen(g);
}

static BOOL remove_chosen(void)
{
    struct mb5_gui *g = chosen, *next;

    if (!g->parent) {
        tell_about(called(g), MSG_GUI_ONLY_ONE);
        return FALSE;
    }
    settle();
    remember(NULL);
    next = g->next ? g->next : g->parent;
    DoMethod(tree, MUIM_List_Clear);
    mb5_gui_free(g);
    return now_chosen(next);
}

static BOOL twice(void)
{
    struct mb5_gui *g;

    settle();
    remember(NULL);
    g = mb5_gui_twice(root, chosen);
    return g ? now_chosen(g) : nothing(called(chosen), MSG_GUI_ONLY_ONE);
}

static BOOL move(BOOL down)
{
    settle();
    remember(NULL);
    return mb5_gui_move(chosen, down) ? now_chosen(chosen)
         : nothing(called(chosen), !chosen->parent || chosen->kind == MB5_GUI_MENUS
                                   ? MSG_GUI_ONLY_ONE : down ? MSG_GUI_NO_DOWN : MSG_GUI_NO_UP);
}

/* A group around the chosen object, which is the chosen one then. */
static BOOL wrap(void)
{
    struct mb5_gui *g, *item = chosen;

    settle();
    remember(NULL);
    g = mb5_gui_wrap(item);
    if (!g)
        return nothing(called(item), MSG_GUI_NO_WRAP);
    now_chosen(g);
    tell_about(called(item), MSG_GUI_WRAPPED);
    return TRUE;
}

static BOOL unwrap(void)
{
    struct mb5_gui *g;

    settle();
    remember(NULL);
    DoMethod(tree, MUIM_List_Clear);
    g = mb5_gui_unwrap(chosen);
    if (!g) {
        show_tree();
        return nothing(called(chosen), chosen->kind == MB5_GUI_GROUP ? MSG_GUI_NO_PAGE
                                                                     : MSG_GUI_NO_UNWRAP);
    }
    now_chosen(g);
    tell(txt(MSG_GUI_UNWRAPPED));
    return TRUE;
}

/* The chosen object goes below line n of the tree, from 0. */
static BOOL drop(LONG n)
{
    struct mb5_gui *g, *above = NULL;

    for (g = root; g && n-- >= 0; g = mb5_gui_next(g, root))
        above = g;
    if (!above || above == chosen)
        return FALSE;
    settle();
    remember(NULL);
    return mb5_gui_drop(chosen, above) ? now_chosen(chosen)
                                       : nothing(called(chosen), MSG_GUI_NO_DROP);
}

static struct MUI_CustomClass *tree_class;
static LONG dropped;

/* Dragging a line: the place is for our own objects, the list is made again later. */
static ULONG tree_dispatcher(struct IClass *cl __asm__("a0"), Object *obj __asm__("a2"),
                             Msg msg __asm__("a1"))
{
    if (msg->MethodID == MUIM_DragQuery && ((struct MUIP_DragQuery *)msg)->obj != obj)
        return MUIV_DragQuery_Refuse;
    if (msg->MethodID == MUIM_DragDrop) {
        dropped = (LONG)value(obj, MUIA_List_DropMark) - 1;
        DoMethod(app, MUIM_Application_ReturnID, ID_GUI_DROP);
        return 0;
    }
    return DoSuperMethodA(cl, obj, msg);
}

static BOOL take_back(void)
{
    struct mb5_gui *model;
    char message[80];
    long line;

    if (!undos)
        return FALSE;
    undos--;
    model = mb5_gui_read(undo[undos], strlen(undo[undos]), &line, message);
    free(undo[undos]);
    last_what = last_item = NULL;
    if (!model)
        return FALSE;
    DoMethod(tree, MUIM_List_Clear);
    mb5_gui_free(root);
    root = model;
    return now_chosen(at_place(undo_place[undos]));
}

BOOL builder_handle(ULONG id)
{
    struct mb5_gui *g = NULL;
    char from[PATH_SIZE];

    if (id == ID_MUIGUI)
        return builder_open(NULL);
    if (!root)
        return FALSE;
    if (id >= ID_GUI_ADD && id < ID_GUI_ADD + MB5_GUI_KINDS)
        return add((enum mb5_gui_kind)(id - ID_GUI_ADD));
    switch (id) {
    case ID_GUI_SELECT:
        DoMethod(tree, MUIM_List_GetEntry, MUIV_List_GetEntry_Active, (IPTR)&g);
        if (g)
            choose(g);
        return TRUE;
    case ID_GUI_REFRESH:
        settle();
        if (preview_old)
            preview();
        return TRUE;
    case ID_GUI_NEW:     return builder_may_quit() && fresh();
    case ID_GUI_OPEN:
        strcpy(from, path);
        if (!*path)
            doc_directory(doc_current(), from);
        if (gui_file(from, MSG_GUI_ASL_OPEN, FALSE, "#?.mbgui", NULL))
            open_chosen(from);
        return TRUE;
    case ID_GUI_SAVE:    return save(FALSE);
    case ID_GUI_SAVEAS:  return save(TRUE);
    case ID_GUI_UNDO:    return take_back();
    case ID_GUI_UP:      return move(FALSE);
    case ID_GUI_DOWN:    return move(TRUE);
    case ID_GUI_TWICE:   return twice();
    case ID_GUI_WRAP:    return wrap();
    case ID_GUI_UNWRAP:  return unwrap();
    case ID_GUI_DROP:
        DoMethod(tree, MUIM_List_GetEntry, MUIV_List_GetEntry_Active, (IPTR)&g);
        if (g)
            choose(g);
        return g && drop(dropped);
    case ID_GUI_DELETE:  return remove_chosen();
    case ID_GUI_PROGRAM: return program();
    case ID_GUI_PREVIEW:
        settle();
        preview_on = !preview_is_open();
        if (preview_on)
            preview();
        else
            preview_close();
        return preview_on == preview_is_open();
    case ID_GUI_UNSHOW:
        preview_on = FALSE;
        preview_close();
        return TRUE;
    }
    return FALSE;
}

/* -------------------------------------------------------------- ARexx --- */

static BOOL is_word(const char *a, const char *b)
{
    return !Stricmp((CONST_STRPTR)a, (CONST_STRPTR)b);
}

static BOOL set_property(const char *v)
{
    char name[32];
    LONG i;

    for (i = 0; v[i] && v[i] != ' ' && i < (LONG)sizeof name - 1; i++)
        name[i] = v[i];
    name[i] = '\0';
    v += v[i] ? i + 1 : i;
    settle();
    remember(NULL);
    if (is_word(name, "Name"))
        mb5_gui_rename(root, chosen, v);
    else
        mb5_gui_set(chosen, name, v);
    return now_chosen(chosen);
}

/* For scripts and tests: no questions, the answer of TREE goes to answer. */
BOOL builder_command(const char *action, const char *v, char *answer, LONG size)
{
    static const struct { const char *name; ULONG id; } simple[] = {
        {"UP", ID_GUI_UP}, {"DOWN", ID_GUI_DOWN}, {"DOUBLE", ID_GUI_TWICE},
        {"DELETE", ID_GUI_DELETE}, {"UNDO", ID_GUI_UNDO}, {"PREVIEW", ID_GUI_PREVIEW},
        {"PROGRAM", ID_GUI_PROGRAM}, {"WRAP", ID_GUI_WRAP}, {"UNWRAP", ID_GUI_UNWRAP}
    };
    struct mb5_gui *g;
    LONG i, n = 0;

    *answer = '\0';
    if (!v)
        v = "";
    if (is_word(action, "OPEN"))
        return builder_open(NULL) && (!*v || load(v));
    if (!root)
        return FALSE;
    if (is_word(action, "NEW"))
        return fresh();
    if (is_word(action, "SAVE"))
        return *v ? write_to(v) : *path && write_to(path);
    if (is_word(action, "SET"))                  /* property and value */
        return set_property(v);
    for (i = 0; i < (LONG)(sizeof simple / sizeof *simple); i++)
        if (is_word(action, simple[i].name))
            return builder_handle(simple[i].id);
    if (is_word(action, "DROP"))                 /* below this line of the tree, from 1 */
        return drop(atol(v) - 1);
    if (is_word(action, "ADD")) {
        for (i = MB5_GUI_WINDOW; i < MB5_GUI_KINDS; i++)
            if (is_word(mb5_gui_kind_name((enum mb5_gui_kind)i), v))
                return add((enum mb5_gui_kind)i);
    } else if (is_word(action, "CHOOSE")) {      /* a name, or the number of the line */
        for (g = root, i = 1; g; g = mb5_gui_next(g, root), i++)
            if ((*g->name && !strcmp(g->name, v)) || i == atol(v)) {
                choose(g);
                return TRUE;
            }
    } else if (is_word(action, "TREE")) {
        for (g = root; g && n < size - 60; g = mb5_gui_next(g, root))
            n += snprintf(answer + n, size - n, "%s%s%s%s ", g == chosen ? ">" : "",
                          mb5_gui_kind_name(g->kind), *g->name ? "." : "", g->name);
        return TRUE;
    }
    return FALSE;
}

/* ------------------------------------------------------------- window --- */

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

static Object *palette(void)
{
    Object *all = ColGroup(2), MUIA_Group_SameWidth, TRUE, End, *o;
    LONG i;

    for (i = MB5_GUI_WINDOW; all && i < MB5_GUI_KINDS; i++)
        if (i != MB5_GUI_MENUS && (o = push(MSG_GUIK_APPLICATION + i, ID_GUI_ADD + i)))
            DoMethod(all, OM_ADDMEMBER, (IPTR)o);    /* MENUS come with the first menu */
    return all;
}

Object *builder_window(void)
{
    tree_class = MUI_CreateCustomClass(NULL, (CONST_STRPTR)MUIC_List, NULL, 0,
                                       (APTR)tree_dispatcher);
    if (!tree_class)
        return NULL;
    tree = NewObject(tree_class->mcc_Class, NULL,
        InputListFrame,
        MUIA_List_Format, (Tag)",,",
        MUIA_List_DisplayHook, (Tag)&display_hook,
        MUIA_List_DragType, MUIV_List_DragType_Immediate,
        MUIA_List_DragSortable, TRUE,
    TAG_DONE);
    if (!tree)
        return NULL;
    window = WindowObject,
        MUIA_Window_ID, MAKE_ID('M', 'G', 'U', 'I'),
        MUIA_Window_Width, MUIV_Window_Width_Visible(75),
        MUIA_Window_Height, MUIV_Window_Height_Visible(60),
        WindowContents, VGroup,
            Child, HGroup,
                Child, push(MSG_GUI_NEW, ID_GUI_NEW),
                Child, push(MSG_GUI_OPEN, ID_GUI_OPEN),
                Child, push(MSG_GUI_SAVE, ID_GUI_SAVE),
                Child, push(MSG_GUI_SAVEAS, ID_GUI_SAVEAS),
                Child, push(MSG_GUI_UNDO, ID_GUI_UNDO),
                Child, push(MSG_GUI_PREVIEW, ID_GUI_PREVIEW),
                Child, push(MSG_GUI_PROGRAM, ID_GUI_PROGRAM),
            End,
            Child, HGroup,
                Child, VGroup,
                    GroupFrameT(txt(MSG_GUI_INSERT)),
                    MUIA_Background, MUII_GroupBack,
                    MUIA_Weight, 0,
                    Child, palette(),
                    Child, VSpace(0),
                End,
                Child, VGroup,
                    GroupFrameT(txt(MSG_GUI_OBJECTS)),
                    MUIA_Weight, 130,
                    MUIA_Background, MUII_GroupBack,
                    Child, ListviewObject,
                        MUIA_CycleChain, TRUE,
                        MUIA_ShortHelp, (Tag)txt(MSG_GUI_HINT_TREE),
                        MUIA_Listview_DragType, MUIV_Listview_DragType_Immediate,
                        MUIA_Listview_List, (Tag)tree,
                    End,
                    Child, HGroup,
                        Child, push(MSG_GUI_UP, ID_GUI_UP),
                        Child, push(MSG_GUI_DOWN, ID_GUI_DOWN),
                        Child, push(MSG_GUI_TWICE, ID_GUI_TWICE),
                        Child, push(MSG_GUI_DELETE, ID_GUI_DELETE),
                    End,
                    Child, HGroup,
                        Child, push(MSG_GUI_WRAP, ID_GUI_WRAP),
                        Child, push(MSG_GUI_UNWRAP, ID_GUI_UNWRAP),
                    End,
                End,
                Child, BalanceObject, End,
                Child, VGroup,
                    GroupFrameT(txt(MSG_GUI_PROPERTIES)),
                    MUIA_Background, MUII_GroupBack,
                    Child, ScrollgroupObject,
                        MUIA_Scrollgroup_FreeHoriz, FALSE,
                        MUIA_Scrollgroup_Contents, (Tag)(holder = VirtgroupObject, End),
                    End,
                End,
            End,
            Child, info = TextObject,
                TextFrame,
                MUIA_Background, MUII_TextBack,
                MUIA_Text_SetMin, FALSE,
            End,
        End,
    End;
    if (!window)
        return NULL;
    DoMethod(window, MUIM_Notify, MUIA_Window_CloseRequest, TRUE,
             MUIV_Notify_Self, 3, MUIM_Set, MUIA_Window_Open, FALSE);
    DoMethod(window, MUIM_Notify, MUIA_Window_Open, FALSE,
             MUIV_Notify_Application, 2, MUIM_Application_ReturnID, ID_GUI_UNSHOW);
    DoMethod(tree, MUIM_Notify, MUIA_List_Active, MUIV_EveryTime,
             MUIV_Notify_Application, 2, MUIM_Application_ReturnID, ID_GUI_SELECT);
    return window;
}

/* Before the application goes. */
void builder_close(void)
{
    if (!root)
        return;
    preview_close();
    DoMethod(tree, MUIM_List_Clear);
}

/* After it. */
void builder_exit(void)
{
    forget();
    mb5_gui_free(root);
    root = chosen = NULL;
    if (tree_class)
        MUI_DeleteCustomClass(tree_class);
    tree_class = NULL;
}
