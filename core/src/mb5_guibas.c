/*
 * MUIBasic5 - makes the part of a BASIC program that builds a user interface with
 * MUI, from the model of the GUI builder. It uses the SUBs of mb5_guimui.c.
 */
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include "mb5_gui.h"

#define MARK_BEGIN "REM ==== GUI begin"
#define MARK_END   "REM ==== GUI end"

struct made {
    char                 *s;
    long                  length, size;
    int                   bad;
    const struct mb5_gui *root;
    char                  name[64];      /* of the file, without .mbgui */
};

static void put(struct made *m, const char *s, long n)
{
    char *more;

    if (m->bad)
        return;
    if (m->length + n + 1 > m->size) {
        more = realloc(m->s, (size_t)(m->size * 2 + n + 4000));
        if (!more) {
            m->bad = 1;
            return;
        }
        m->s = more;
        m->size = m->size * 2 + n + 4000;
    }
    memcpy(m->s + m->length, s, (size_t)n);
    m->length += n;
    m->s[m->length] = 0;
}

static void say(struct made *m, const char *s) { put(m, s, (long)strlen(s)); }

static void number(struct made *m, long v)
{
    char t[24];

    sprintf(t, "%ld", v);
    say(m, t);
}

/* A text in the program; a quote needs CHR$(34). */
static void text(struct made *m, const char *s)
{
    long n;
    int first = 1;

    if (!*s)
        say(m, "\"\"");
    while (*s) {
        if (!first)
            say(m, " + ");
        first = 0;
        if (*s == '"' || (unsigned char)*s < 32) {
            say(m, "CHR$(");
            number(m, (unsigned char)*s++);
            say(m, ")");
            continue;
        }
        for (n = 0; s[n] && s[n] != '"' && (unsigned char)s[n] >= 32; n++)
            ;
        say(m, "\"");
        put(m, s, n);
        say(m, "\"");
        s += n;
    }
}

static void tag(struct made *m, const char *name, long v)
{
    say(m, "  MUITag ");
    say(m, name);
    say(m, ", ");
    number(m, v);
    say(m, "\n");
}

static void tag_text(struct made *m, const char *name, const char *function, const char *s)
{
    say(m, "  MUITag ");
    say(m, name);
    say(m, ", ");
    say(m, function);
    say(m, "(");
    text(m, s);
    say(m, ")\n");
}

/* One without a name gets o and its place in the tree. */
static void variable(struct made *m, const struct mb5_gui *g)
{
    const struct mb5_gui *h;
    long n = 1;

    if (g == m->root) {                          /* its own name is not used */
        say(m, "GuiApp");
        return;
    }
    if (*g->name) {
        say(m, g->name);
        return;
    }
    for (h = m->root; h != g; h = mb5_gui_next(h, m->root))
        n++;
    say(m, "GuiO");
    number(m, n);
}

static void finish(struct made *m, const struct mb5_gui *g, const char *kind)
{
    say(m, "  ");
    variable(m, g);
    say(m, " = MUIEnd(\"");
    say(m, kind);
    say(m, "\")\n");
}

static int flag(const struct mb5_gui *g, const char *name) { return mb5_gui_number(g, name) != 0; }

static int is(const struct mb5_gui *g, const char *name, const char *v)
{
    return !strcmp(mb5_gui_get(g, name), v);
}

static void common(struct made *m, const struct mb5_gui *g)
{
    if (*mb5_gui_get(g, "Help"))
        tag_text(m, "MUIA_ShortHelp", "MUIKeep", mb5_gui_get(g, "Help"));
    if (flag(g, "Disabled"))
        tag(m, "MUIA_Disabled", 1);
    if (*mb5_gui_get(g, "Weight"))
        tag(m, "MUIA_Weight", mb5_gui_number(g, "Weight"));
    if (*mb5_gui_get(g, "Width"))
        tag(m, "MUIA_FixWidth", mb5_gui_number(g, "Width"));
    if (*mb5_gui_get(g, "Height"))
        tag(m, "MUIA_FixHeight", mb5_gui_number(g, "Height"));
}

/* "_Add": the letter behind _ is a key, and the line below it is from MUI. */
static void button(struct made *m, const struct mb5_gui *g)
{
    char shown[256];
    const char *s = mb5_gui_get(g, "Text");
    int n = 0, key = 0;

    for (; *s && n < (int)sizeof shown - 1; s++)
        if (*s == '_' && s[1] && !key)
            key = (unsigned char)s[1];
        else
            shown[n++] = *s;
    shown[n] = 0;
    tag(m, "MUIA_Frame", 1);
    tag(m, "MUIA_Font", -7);
    tag(m, "MUIA_Background", 2);
    tag(m, "MUIA_InputMode", 1);
    tag(m, "MUIA_CycleChain", 1);
    tag_text(m, "MUIA_Text_Contents", "MUIKeep", shown);
    tag_text(m, "MUIA_Text_PreParse", "MUIKeep", "\033c");
    if (key) {
        tag(m, "MUIA_Text_HiChar", key);
        tag(m, "MUIA_ControlChar", key >= 'A' && key <= 'Z' ? key + 32 : key);
    }
}

static void object(struct made *m, const struct mb5_gui *g);

static void children(struct made *m, const struct mb5_gui *g, const char *how)
{
    const struct mb5_gui *c;

    for (c = g->child; c; c = c->next) {
        if (c->kind == MB5_GUI_MENUS)
            continue;
        object(m, c);
        if (c->kind == MB5_GUI_SEPARATOR)
            continue;
        if (c->kind == MB5_GUI_LIST) {           /* in its view with the scroller */
            say(m, "  MUIBegin\n  MUITag MUIA_Listview_List, ");
            variable(m, c);
            say(m, "\n");
            tag(m, "MUIA_CycleChain", 1);
            common(m, c);
            say(m, "  MUIChild MUIEnd(\"Listview.mui\")\n");
            continue;
        }
        say(m, how);
        variable(m, c);
        say(m, "\n");
    }
}

/* Every item of entries becomes a line of the list. */
static void entries(struct made *m, const struct mb5_gui *g)
{
    const char *s = mb5_gui_get(g, "Entries"), *e;
    char line[256];
    long n;

    for (; *s; s = *e ? e + 1 : e) {
        for (e = s; *e && *e != '|'; e++)
            ;
        n = e - s < (long)sizeof line - 1 ? (long)(e - s) : (long)sizeof line - 1;
        memcpy(line, s, (size_t)n);
        line[n] = 0;
        say(m, "  MUIListInsert ");
        variable(m, g);
        say(m, ", ");
        text(m, line);
        say(m, "\n");
    }
}

static void window_id(struct made *m, const struct mb5_gui *g)
{
    const char *s = *mb5_gui_get(g, "ID") ? mb5_gui_get(g, "ID") : g->name;
    char t[16];
    int i;
    unsigned long id = 0;

    if (!*s)
        return;
    for (i = 0; i < 4; i++) {
        id = id << 8 | (*s ? (unsigned char)(*s >= 'a' && *s <= 'z' ? *s - 32 : *s) : 32);
        s += *s != 0;
    }
    sprintf(t, "&H%08lX\n", id);
    say(m, "  MUITag MUIA_Window_ID, ");
    say(m, t);
}

static void object(struct made *m, const struct mb5_gui *g)
{
    static const char *const before[] = {"\033l", "\033c", "\033r"};
    const struct mb5_gui *c;
    const char *s;

    if (g->kind == MB5_GUI_LABEL) {
        say(m, "  ");
        variable(m, g);
        say(m, " = MUILabel(");
        text(m, mb5_gui_get(g, "Text"));
        say(m, ")\n");
        return;
    }
    if (g->kind == MB5_GUI_SEPARATOR) {
        say(m, "  MUITag MUIA_Family_Child, MUIBarItem\n");
        return;
    }
    if (g->kind == MB5_GUI_LIST) {
        say(m, "  MUIBegin\n");
        tag(m, "MUIA_Frame", 6);
        tag(m, "MUIA_List_ConstructHook", -1);
        tag(m, "MUIA_List_DestructHook", -1);
        finish(m, g, "List.mui");
        entries(m, g);
        return;
    }
    say(m, "  MUIBegin\n");
    switch (g->kind) {
    case MB5_GUI_APPLICATION:
        s = mb5_gui_get(g, "Title");
        if (!*s)
            s = m->name;
        tag_text(m, "MUIA_Application_Title", "MUIKeep", s);
        say(m, "  MUITag MUIA_Application_Version, MUIKeep(\"$VER: \" + ");
        text(m, s);
        say(m, " + \" \" + ");
        text(m, mb5_gui_get(g, "Version"));
        say(m, ")\n");
        if (*mb5_gui_get(g, "Author"))
            tag_text(m, "MUIA_Application_Author", "MUIKeep", mb5_gui_get(g, "Author"));
        if (*mb5_gui_get(g, "Copyright"))
            tag_text(m, "MUIA_Application_Copyright", "MUIKeep", mb5_gui_get(g, "Copyright"));
        if (*mb5_gui_get(g, "Description"))
            tag_text(m, "MUIA_Application_Description", "MUIKeep", mb5_gui_get(g, "Description"));
        s = mb5_gui_get(g, "Base");
        if (*s)
            tag_text(m, "MUIA_Application_Base", "MUIKeep", s);
        children(m, g, "  MUITag MUIA_Application_Window, ");
        finish(m, g, "Application.mui");
        return;
    case MB5_GUI_WINDOW:
        tag_text(m, "MUIA_Window_Title", "MUIKeep", mb5_gui_get(g, "Title"));
        window_id(m, g);
        for (c = g->child; c; c = c->next)
            if (c->kind == MB5_GUI_MENUS) {
                object(m, c);
                say(m, "  MUITag MUIA_Window_Menustrip, ");
                variable(m, c);
                say(m, "\n");
                break;
            }
        say(m, "  MUIBegin\n");
        if (is(g, "Direction", "horizontal"))
            tag(m, "MUIA_Group_Horiz", 1);
        children(m, g, "  MUIChild ");
        say(m, "  MUITag MUIA_Window_RootObject, MUIEnd(\"Group.mui\")\n");
        finish(m, g, "Window.mui");
        return;
    case MB5_GUI_GROUP:
        if (mb5_gui_number(g, "Columns") > 1)
            tag(m, "MUIA_Group_Columns", mb5_gui_number(g, "Columns"));
        else if (is(g, "Direction", "horizontal"))
            tag(m, "MUIA_Group_Horiz", 1);
        if (flag(g, "Frame") || *mb5_gui_get(g, "Title"))
            tag(m, "MUIA_Frame", 9);
        if (*mb5_gui_get(g, "Title"))
            tag_text(m, "MUIA_FrameTitle", "MUIKeep", mb5_gui_get(g, "Title"));
        if (flag(g, "SameSize"))
            tag(m, "MUIA_Group_SameSize", 1);
        if (*mb5_gui_get(g, "Spacing"))
            tag(m, "MUIA_Group_Spacing", mb5_gui_number(g, "Spacing"));
        common(m, g);
        children(m, g, "  MUIChild ");
        finish(m, g, "Group.mui");
        return;
    case MB5_GUI_REGISTER:
        tag_text(m, "MUIA_Register_Titles", "MUIEntries", mb5_gui_get(g, "Titles"));
        tag(m, "MUIA_Register_Frame", 1);
        tag(m, "MUIA_CycleChain", 1);
        common(m, g);
        children(m, g, "  MUIChild ");
        finish(m, g, "Register.mui");
        return;
    case MB5_GUI_MENUS:
        children(m, g, "  MUITag MUIA_Family_Child, ");
        finish(m, g, "Menustrip.mui");
        return;
    case MB5_GUI_MENU:
        tag_text(m, "MUIA_Menu_Title", "MUIKeep", mb5_gui_get(g, "Title"));
        children(m, g, "  MUITag MUIA_Family_Child, ");
        finish(m, g, "Menu.mui");
        return;
    case MB5_GUI_ITEM:
        tag_text(m, "MUIA_Menuitem_Title", "MUIKeep", mb5_gui_get(g, "Title"));
        if (*mb5_gui_get(g, "Key"))
            tag_text(m, "MUIA_Menuitem_Shortcut", "MUIKeep", mb5_gui_get(g, "Key"));
        if (flag(g, "Checkable")) {
            tag(m, "MUIA_Menuitem_Checkit", 1);
            tag(m, "MUIA_Menuitem_Toggle", 1);
            tag(m, "MUIA_Menuitem_Checked", flag(g, "Checked"));
        }
        if (flag(g, "Disabled"))
            tag(m, "MUIA_Menuitem_Enabled", 0);
        finish(m, g, "Menuitem.mui");
        return;
    case MB5_GUI_TEXT:
        if (flag(g, "Frame"))
            tag(m, "MUIA_Frame", 3);
        if (flag(g, "Frame"))
            tag(m, "MUIA_Background", 4);
        tag_text(m, "MUIA_Text_Contents", "MUIKeep", mb5_gui_get(g, "Text"));
        tag_text(m, "MUIA_Text_PreParse", "MUIKeep",
                 before[is(g, "Align", "center") ? 1 : is(g, "Align", "right") ? 2 : 0]);
        common(m, g);
        finish(m, g, "Text.mui");
        return;
    case MB5_GUI_BUTTON:
        button(m, g);
        common(m, g);
        finish(m, g, "Text.mui");
        return;
    case MB5_GUI_STRING:
        tag(m, "MUIA_Frame", 4);
        tag(m, "MUIA_CycleChain", 1);
        tag(m, "MUIA_String_MaxLen", mb5_gui_number(g, "MaxLen") + 1);
        if (*mb5_gui_get(g, "Text"))
            tag_text(m, "MUIA_String_Contents", "MUIKeep", mb5_gui_get(g, "Text"));
        if (*mb5_gui_get(g, "Accept"))
            tag_text(m, "MUIA_String_Accept", "MUIKeep", mb5_gui_get(g, "Accept"));
        if (flag(g, "Secret"))
            tag(m, "MUIA_String_Secret", 1);
        common(m, g);
        finish(m, g, "String.mui");
        return;
    case MB5_GUI_CHECK:
        tag(m, "MUIA_Frame", 2);
        tag(m, "MUIA_InputMode", 3);
        tag(m, "MUIA_Image_Spec", 15);
        tag(m, "MUIA_Image_FreeVert", 1);
        tag(m, "MUIA_Background", 2);
        tag(m, "MUIA_ShowSelState", 0);
        tag(m, "MUIA_CycleChain", 1);
        tag(m, "MUIA_Selected", flag(g, "Checked"));
        common(m, g);
        finish(m, g, "Image.mui");
        return;
    case MB5_GUI_CYCLE: case MB5_GUI_RADIO:
        s = mb5_gui_get(g, "Entries");           /* MUI needs at least one */
        if (g->kind == MB5_GUI_CYCLE) {
            tag_text(m, "MUIA_Cycle_Entries", "MUIEntries", *s ? s : "-");
            tag(m, "MUIA_Cycle_Active", mb5_gui_number(g, "Active"));
        } else {
            tag_text(m, "MUIA_Radio_Entries", "MUIEntries", *s ? s : "-");
            tag(m, "MUIA_Radio_Active", mb5_gui_number(g, "Active"));
        }
        tag(m, "MUIA_CycleChain", 1);
        common(m, g);
        finish(m, g, g->kind == MB5_GUI_CYCLE ? "Cycle.mui" : "Radio.mui");
        return;
    case MB5_GUI_SLIDER:
        tag(m, "MUIA_Numeric_Min", mb5_gui_number(g, "Min"));
        tag(m, "MUIA_Numeric_Max", mb5_gui_number(g, "Max"));
        tag(m, "MUIA_Numeric_Value", mb5_gui_number(g, "Value"));
        tag(m, "MUIA_CycleChain", 1);
        common(m, g);
        finish(m, g, "Slider.mui");
        return;
    case MB5_GUI_GAUGE:
        tag(m, "MUIA_Frame", 8);
        tag(m, "MUIA_Gauge_Horiz", 1);
        tag(m, "MUIA_Gauge_Max", mb5_gui_number(g, "Max"));
        tag(m, "MUIA_Gauge_Current", mb5_gui_number(g, "Value"));
        if (!*mb5_gui_get(g, "Height"))
            tag_text(m, "MUIA_FixHeightTxt", "MUIKeep", "A");
        common(m, g);
        finish(m, g, "Gauge.mui");
        return;
    case MB5_GUI_LINE:
        if (is(g, "Direction", "vertical")) {
            tag(m, "MUIA_Rectangle_VBar", 1);
            tag(m, "MUIA_FixWidth", 8);
        } else {
            tag(m, "MUIA_Rectangle_HBar", 1);
            tag(m, "MUIA_FixHeight", 8);
        }
        /* fall through */
    default:
        common(m, g);
        finish(m, g, "Rectangle.mui");
    }
}

/* ------------------------------------------------------------- events --- */

static const struct { const char *name, *attribute, *when; } event[] = {
    {"OnClose", "MUIA_Window_CloseRequest", "1"}, {"OnClick", "MUIA_Pressed", "0"},
    {"OnEnter", "MUIA_String_Acknowledge", "MUIV_EveryTime"},
    {"OnSelect", "MUIA_List_Active", "MUIV_EveryTime"},
    {"OnDoubleClick", "MUIA_List_DoubleClick", "1"},
    {"OnChoose", "MUIA_Menuitem_Trigger", "MUIV_EveryTime"},
    {"OnChange", NULL, "MUIV_EveryTime"}
};
#define EVENTS (int)(sizeof event / sizeof *event)

static const char *attribute(const struct mb5_gui *g, int i)
{
    if (event[i].attribute)
        return event[i].attribute;
    return g->kind == MB5_GUI_CHECK ? "MUIA_Selected" :
           g->kind == MB5_GUI_CYCLE ? "MUIA_Cycle_Active" :
           g->kind == MB5_GUI_RADIO ? "MUIA_Radio_Active" : "MUIA_Numeric_Value";
}

/* What shall happen, as a line of the program; "" for nothing. A window without
 * OnClose closes, and the first one ends the program. */
static const char *action(const struct mb5_gui *root, const struct mb5_gui *g, int i)
{
    const char *v = mb5_gui_get(g, event[i].name);

    if (!*v && g->kind == MB5_GUI_WINDOW && !i)
        return g == root->child ? "*QUIT" : "*CLOSE";
    return v;
}

static void notify(struct made *m, int cases)
{
    const struct mb5_gui *g, *w;
    const char *what;
    int i, n = 0;

    for (g = m->root; g; g = mb5_gui_next(g, m->root))
        for (i = 0; i < EVENTS; i++) {
            what = action(m->root, g, i);
            if (!*what)
                continue;
            n++;
            if (!cases) {
                say(m, "  MUINotify ");
                variable(m, g);
                say(m, ", ");
                say(m, attribute(g, i));
                say(m, ", ");
                say(m, event[i].when);
                say(m, ", GuiApp, ");
                number(m, n);
                say(m, "\n");
                continue;
            }
            say(m, "    CASE ");
            number(m, n);
            say(m, "\n      ");
            if (!strcmp(what, "*QUIT"))
                say(m, "GuiEnd = 1");
            else if (!strcmp(what, "*CLOSE")) {
                for (w = g; w->kind != MB5_GUI_WINDOW; w = w->parent)
                    ;
                say(m, "MUIWindowClose ");
                variable(m, w);
            } else if (*what == '*') {
                say(m, "MUIWindowOpen ");
                say(m, what + 6);
            } else {
                say(m, "CALL ");
                say(m, what);
            }
            say(m, "\n");
        }
}

static void part(struct made *m, const char *name)
{
    const struct mb5_gui *g, *w;
    const char *s;
    const char *const *line;
    int n = 0;

    say(m, MARK_BEGIN);
    say(m, " - made from ");
    for (s = name; *s; s++)                      /* without the drawer */
        if (*s == '/' || *s == ':')
            name = s + 1;
    say(m, name);
    say(m, ", changes in this part get lost\n");
    for (g = m->root->child; g; g = mb5_gui_next(g, m->root)) {
        if (g->kind == MB5_GUI_SEPARATOR)
            continue;
        say(m, n ? n % 6 ? ", " : "\nGLOBAL ADDRESS " : "GLOBAL ADDRESS ");
        variable(m, g);
        n++;
    }
    say(m, "\nGLOBAL ADDRESS GuiApp\nGLOBAL LONGINT GuiEnd\n\n"
           "REM Makes all windows and opens the first one; without MUI GuiApp is 0\n"
           "SUB GuiCreate\n  muiFailed = 0\n");
    object(m, m->root);
    say(m, "  IF GuiApp = 0 THEN EXIT SUB\n");
    notify(m, 0);
    for (w = m->root->child; w; w = w->next)
        if (w == m->root->child || flag(w, "Open")) {
            say(m, "  MUIWindowOpen ");
            variable(m, w);
            say(m, "\n");
        }
    say(m, "END SUB\n\n"
           "REM Waits and calls your SUBs, until GuiQuit or the end of the first window\n"
           "SUB GuiRun\n  GuiEnd = 0\n  WHILE GuiEnd = 0\n"
           "    SELECT CASE MUIWaitEvent(GuiApp)\n"
           "    CASE MUIV_Application_ReturnID_Quit\n      GuiEnd = 1\n");
    notify(m, 1);
    say(m, "    END SELECT\n  WEND\nEND SUB\n\n"
           "SUB GuiQuit\n  GuiEnd = 1\nEND SUB\n\n"
           "SUB GuiDispose\n  MUIDispose GuiApp\n  GuiApp = 0\nEND SUB\n\n");
    for (line = mb5_gui_module; *line; line++) {
        say(m, *line);
        say(m, "\n");
    }
    say(m, MARK_END "\n");
}

/* ------------------------------------------------------------ the program --- */

static int alike(const char *s, const char *word, int n)
{
    int i, a, b;

    for (i = 0; i < n; i++) {
        a = (unsigned char)s[i];
        b = (unsigned char)word[i];
        if (a >= 'a' && a <= 'z')
            a -= 32;
        if (b >= 'a' && b <= 'z')
            b -= 32;
        if (a != b || !a)
            return 0;
    }
    return 1;
}

static const char *line_with(const char *s, const char *mark)
{
    int n = (int)strlen(mark);

    while (s && *s) {
        if (alike(s, mark, n))
            return s;
        s = strchr(s, '\n');
        s = s ? s + 1 : NULL;
    }
    return NULL;
}

/* Is there a SUB of this name in the text up to stop? */
static int has_sub(const char *s, const char *stop, const char *name)
{
    int n = (int)strlen(name), sub;
    const char *w;

    while (s < stop) {
        for (sub = 0; s < stop && *s != '\n'; ) {
            while (*s == ' ' || *s == '\t')
                s++;
            for (w = s; (*s >= 'A' && *s <= 'Z') || (*s >= 'a' && *s <= 'z') ||
                        (*s >= '0' && *s <= '9') || *s == '_' || *s == '.'; s++)
                ;
            if (s == w)
                break;
            if (sub && s - w == n && alike(w, name, n))
                return 1;
            if (!sub && !(s - w == 3 && alike(w, "SUB", 3)))
                break;
            sub = 1;                             /* a type may stand before the name */
        }
        while (s < stop && *s++ != '\n')
            ;
    }
    return 0;
}

/* SUBs the events need and the program does not have yet */
static void stubs(struct made *m, const char *old, const char *stop)
{
    const struct mb5_gui *g;
    const char *what;
    long start = m->length;
    int i;

    for (g = m->root; g; g = mb5_gui_next(g, m->root))
        for (i = 0; i < EVENTS; i++) {
            what = mb5_gui_get(g, event[i].name);
            if (!*what || *what == '*' || has_sub(old, stop, what) ||
                (!m->bad && has_sub(m->s + start, m->s + m->length, what)))
                continue;
            say(m, "SUB ");
            say(m, what);
            say(m, "\n  REM ");
            say(m, event[i].name);
            say(m, " of ");
            say(m, *g->name ? g->name : mb5_gui_kind_name(g->kind));
            say(m, "\nEND SUB\n\n");
        }
}

/* "Work:x/demo.mbgui" is demo: the title of an application that has none */
static void short_name(char *to, size_t size, const char *from)
{
    const char *s;
    size_t n;

    for (s = from; *s; s++)
        if (*s == '/' || *s == ':')
            from = s + 1;
    s = strrchr(from, '.');
    n = s && s > from ? (size_t)(s - from) : strlen(from);
    if (n >= size)
        n = size - 1;
    memcpy(to, from, n);
    to[n] = '\0';
    if (!n)
        strcpy(to, "MUIBasic5");
}

char *mb5_gui_program(const struct mb5_gui *root, const char *old, const char *name)
{
    static const char fresh[] =
        "REM $DIALECT MB5\n"
        "GuiCreate\n"
        "IF GuiApp = 0 THEN PRINT \"MUI cannot make the windows.\" : END\n"
        "REM Fill lists and so on here\n"
        "GuiRun\n"
        "GuiDispose\n"
        "END\n\n";
    struct made m = {0};
    const char *begin, *end = NULL;

    m.root = root;
    short_name(m.name, sizeof m.name, name);
    if (!old || !*old)
        old = fresh;
    begin = line_with(old, MARK_BEGIN);
    if (begin)
        end = line_with(begin, MARK_END);
    if (!begin || !end) {
        begin = old + strlen(old);
        end = NULL;
    }
    put(&m, old, (long)(begin - old));
    if (begin > old && begin[-1] != '\n')
        say(&m, "\n");
    if (end) {
        end = strchr(end, '\n');
        end = end ? end + 1 : "";
    }
    stubs(&m, old, begin);
    part(&m, name);
    if (end)
        say(&m, end);
    if (m.bad) {
        free(m.s);
        return NULL;
    }
    return m.s;
}
