/*
 * MUIBasic5 - model of a user interface: the tree, and reading and writing .mbgui.
 */
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include "mb5_gui.h"
#include "mb5_lex.h"

#define T MB5_GUI_P_TEXT
#define N MB5_GUI_P_NUMBER
#define F MB5_GUI_P_FLAG
#define C MB5_GUI_P_CHOICE
#define L MB5_GUI_P_ENTRIES
#define E MB5_GUI_P_EVENT
#define END {NULL, T, NULL, NULL}

static const struct mb5_gui_about application[] = {
    {"Title", T, "", NULL}, {"Version", T, "1.0", NULL}, {"Author", T, "", NULL},
    {"Copyright", T, "", NULL}, {"Description", T, "", NULL}, {"Base", T, "", NULL}, END
}, window[] = {
    {"Title", T, "", NULL}, {"Direction", C, "vertical", "vertical|horizontal"},
    {"Open", F, "0", NULL}, {"OnClose", E, "", NULL}, {"ID", T, "", NULL}, END
}, group[] = {
    {"Direction", C, "vertical", "vertical|horizontal"}, {"Columns", N, "1", NULL},
    {"Frame", F, "0", NULL}, {"Title", T, "", NULL}, {"SameSize", F, "0", NULL},
    {"Spacing", N, "", NULL}, END
}, pages[] = {
    {"Titles", L, "", NULL}, END
}, label[] = {
    {"Text", T, "", NULL}, END
}, text[] = {
    {"Text", T, "", NULL}, {"Align", C, "left", "left|center|right"},
    {"Frame", F, "1", NULL}, END
}, button[] = {
    {"Text", T, "", NULL}, {"OnClick", E, "", NULL}, END
}, string[] = {
    {"Text", T, "", NULL}, {"MaxLen", N, "80", NULL}, {"Accept", T, "", NULL},
    {"Secret", F, "0", NULL}, {"OnEnter", E, "", NULL}, END
}, check[] = {
    {"Checked", F, "0", NULL}, {"OnChange", E, "", NULL}, END
}, choice[] = {
    {"Entries", L, "", NULL}, {"Active", N, "0", NULL}, {"OnChange", E, "", NULL}, END
}, slider[] = {
    {"Min", N, "0", NULL}, {"Max", N, "100", NULL}, {"Value", N, "0", NULL},
    {"OnChange", E, "", NULL}, END
}, gauge[] = {
    {"Max", N, "100", NULL}, {"Value", N, "0", NULL}, END
}, list[] = {
    {"Entries", L, "", NULL}, {"OnSelect", E, "", NULL}, {"OnDoubleClick", E, "", NULL}, END
}, line[] = {
    {"Direction", C, "horizontal", "horizontal|vertical"}, END
}, menu[] = {
    {"Title", T, "", NULL}, END
}, item[] = {
    {"Title", T, "", NULL}, {"Key", T, "", NULL}, {"Checkable", F, "0", NULL},
    {"Checked", F, "0", NULL}, {"Disabled", F, "0", NULL}, {"OnChoose", E, "", NULL}, END
}, none[] = {
    END
}, common[] = {                         /* of everything that stands in a window */
    {"Help", T, "", NULL}, {"Disabled", F, "0", NULL}, {"Weight", N, "", NULL},
    {"Width", N, "", NULL}, {"Height", N, "", NULL}, END
};

static const struct { const char *name; const struct mb5_gui_about *props; } kinds[] = {
    {"APPLICATION", application}, {"WINDOW", window}, {"GROUP", group}, {"REGISTER", pages},
    {"LABEL", label}, {"TEXT", text}, {"BUTTON", button}, {"STRING", string},
    {"CHECK", check}, {"CYCLE", choice}, {"RADIO", choice}, {"SLIDER", slider},
    {"GAUGE", gauge}, {"LIST", list}, {"SPACE", none}, {"LINE", line},
    {"MENUS", none}, {"MENU", menu}, {"ITEM", item}, {"SEPARATOR", none}
};

const char *mb5_gui_kind_name(enum mb5_gui_kind kind) { return kinds[kind].name; }

static int gadget(enum mb5_gui_kind k) { return k >= MB5_GUI_GROUP && k <= MB5_GUI_LINE; }

const struct mb5_gui_about *mb5_gui_about(enum mb5_gui_kind kind, int index)
{
    const struct mb5_gui_about *a = kinds[kind].props;

    for (; a->name; a++)
        if (!index--)
            return a;
    if (!gadget(kind) || kind == MB5_GUI_LABEL)
        return NULL;
    for (a = common; a->name; a++)
        if (!index--)
            return a;
    return NULL;
}

int mb5_gui_fits(enum mb5_gui_kind parent, enum mb5_gui_kind child)
{
    switch (parent) {
    case MB5_GUI_APPLICATION: return child == MB5_GUI_WINDOW;
    case MB5_GUI_WINDOW:      return gadget(child) || child == MB5_GUI_MENUS;
    case MB5_GUI_GROUP:       return gadget(child);
    case MB5_GUI_REGISTER:    return child == MB5_GUI_GROUP;
    case MB5_GUI_MENUS:       return child == MB5_GUI_MENU;
    case MB5_GUI_MENU:        return child == MB5_GUI_ITEM || child == MB5_GUI_SEPARATOR;
    default:                  return 0;
    }
}

/* ------------------------------------------------------------ the tree --- */

static int upper(int c) { return c >= 'a' && c <= 'z' ? c - 32 : c; }

static int same(const char *a, const char *b)
{
    for (; *a && upper((unsigned char)*a) == upper((unsigned char)*b); a++, b++)
        ;
    return !*a && !*b;
}

struct mb5_gui *mb5_gui_new(enum mb5_gui_kind kind, const char *name)
{
    struct mb5_gui *g = calloc(1, sizeof *g);
    size_t n = strlen(name);

    if (g) {
        g->kind = kind;
        memcpy(g->name, name, n < sizeof g->name ? n : sizeof g->name - 1);
    }
    return g;
}

void mb5_gui_remove(struct mb5_gui *g)
{
    struct mb5_gui **p;

    if (!g->parent)
        return;
    for (p = &g->parent->child; *p != g; p = &(*p)->next)
        ;
    *p = g->next;
    g->parent = g->next = NULL;
}

void mb5_gui_free(struct mb5_gui *g)
{
    struct mb5_gui_prop *p;

    if (!g)
        return;
    mb5_gui_remove(g);
    while (g->child)
        mb5_gui_free(g->child);
    while ((p = g->props) != NULL) {
        g->props = p->next;
        free(p->value);
        free(p);
    }
    free(g);
}

void mb5_gui_insert(struct mb5_gui *parent, struct mb5_gui *after, struct mb5_gui *g)
{
    struct mb5_gui **p = after ? &after->next : &parent->child;

    g->parent = parent;
    g->next = *p;
    *p = g;
}

static struct mb5_gui *last_child(const struct mb5_gui *g)
{
    struct mb5_gui *c = g->child;

    while (c && c->next)
        c = c->next;
    return c;
}

struct mb5_gui *mb5_gui_next(const struct mb5_gui *g, const struct mb5_gui *root)
{
    if (g->child)
        return g->child;
    for (; g && g != root; g = g->parent)
        if (g->next)
            return g->next;
    return NULL;
}

static const struct mb5_gui_about *about(enum mb5_gui_kind kind, const char *name)
{
    const struct mb5_gui_about *a;
    int i;

    for (i = 0; (a = mb5_gui_about(kind, i)) != NULL; i++)
        if (same(a->name, name))
            return a;
    return NULL;
}

const char *mb5_gui_get(const struct mb5_gui *g, const char *name)
{
    const struct mb5_gui_about *a;
    struct mb5_gui_prop *p;

    for (p = g->props; p; p = p->next)
        if (same(p->name, name))
            return p->value;
    a = about(g->kind, name);
    return a ? a->normal : "";
}

long mb5_gui_number(const struct mb5_gui *g, const char *name)
{
    return atol(mb5_gui_get(g, name));
}

int mb5_gui_set(struct mb5_gui *g, const char *name, const char *value)
{
    const struct mb5_gui_about *a = about(g->kind, name);
    struct mb5_gui_prop **p, *q;
    char *copy;

    for (p = &g->props; *p && !same((*p)->name, name); p = &(*p)->next)
        ;
    if (a && !strcmp(a->normal, value)) {        /* does not need a line */
        if ((q = *p) != NULL) {
            *p = q->next;
            free(q->value);
            free(q);
        }
        return 1;
    }
    copy = malloc(strlen(value) + 1);
    if (!copy)
        return 0;
    strcpy(copy, value);
    if (!*p) {
        if (a)
            name = a->name;                      /* capitals as in the table */
        q = malloc(sizeof *q + strlen(name));
        if (!q) {
            free(copy);
            return 0;
        }
        strcpy(q->name, name);
        q->next = NULL;
        q->value = NULL;
        *p = q;
    }
    free((*p)->value);
    (*p)->value = copy;
    return 1;
}

struct mb5_gui *mb5_gui_copy(const struct mb5_gui *g)
{
    struct mb5_gui *n = mb5_gui_new(g->kind, g->name), *child, *c;
    struct mb5_gui_prop *p;
    int good = n != NULL;

    for (p = g->props; good && p; p = p->next)
        good = mb5_gui_set(n, p->name, p->value);
    for (child = g->child; good && child; child = child->next) {
        c = mb5_gui_copy(child);
        if (c)
            mb5_gui_insert(n, last_child(n), c);
        good = c != NULL;
    }
    if (!good) {
        mb5_gui_free(n);
        return NULL;
    }
    return n;
}

/* ------------------------------------------------------------- editing --- */

void mb5_gui_free_name(const struct mb5_gui *root, const char *name, char to[32])
{
    const struct mb5_gui *g;
    size_t n = strlen(name);
    long number = 1;

    if (n > 20)
        n = 20;
    memcpy(to, name, n);
    do {
        sprintf(to + n, "%ld", number++);
        for (g = root; g && !same(g->name, to); g = mb5_gui_next(g, root))
            ;
    } while (g);
}

static struct mb5_gui *put_in(struct mb5_gui *parent, enum mb5_gui_kind kind, const char *name)
{
    struct mb5_gui *g = mb5_gui_new(kind, name);

    if (g)                                       /* the menus are the first of a window */
        mb5_gui_insert(parent, kind == MB5_GUI_MENUS ? NULL : last_child(parent), g);
    return g;
}

/* The window around it; of the application the last one. */
static struct mb5_gui *window_of(struct mb5_gui *root, struct mb5_gui *g)
{
    while (g && g->kind != MB5_GUI_WINDOW)
        g = g->parent;
    return g ? g : last_child(root);
}

struct mb5_gui *mb5_gui_add(struct mb5_gui *root, struct mb5_gui *chosen,
                            enum mb5_gui_kind kind, const char *name)
{
    struct mb5_gui *parent = chosen ? chosen : root, *after = NULL, *g;

    while (parent && !mb5_gui_fits(parent->kind, kind)) {
        after = parent;
        parent = parent->parent;
    }
    if (!parent) {
        after = NULL;
        parent = window_of(root, chosen);
        if (!parent)
            return NULL;
        if (kind >= MB5_GUI_MENU) {
            for (g = parent->child; g && g->kind != MB5_GUI_MENUS; g = g->next)
                ;
            parent = g ? g : put_in(parent, MB5_GUI_MENUS, "");
            if (parent && kind != MB5_GUI_MENU)
                parent = parent->child ? last_child(parent) : put_in(parent, MB5_GUI_MENU, "");
        }
        if (!parent || !mb5_gui_fits(parent->kind, kind))
            return NULL;
    }
    if (kind == MB5_GUI_MENUS) {                 /* one for each window */
        if (parent->child && parent->child->kind == MB5_GUI_MENUS)
            return NULL;
        return put_in(parent, kind, name);
    }
    if (!after)
        return put_in(parent, kind, name);
    g = mb5_gui_new(kind, name);
    if (g)
        mb5_gui_insert(parent, after, g);
    return g;
}

static struct mb5_gui *before(const struct mb5_gui *g)
{
    struct mb5_gui *b = g->parent->child;

    if (b == g)
        return NULL;
    while (b->next != g)
        b = b->next;
    return b;
}

/* As the first or the last in a group or a window. */
static int move_into(struct mb5_gui *parent, struct mb5_gui *g, int first)
{
    struct mb5_gui *after = first ? NULL : last_child(parent);

    if (first && parent->child && parent->child->kind == MB5_GUI_MENUS)
        after = parent->child;                   /* they stay the first */
    mb5_gui_remove(g);
    mb5_gui_insert(parent, after, g);
    return 1;
}

int mb5_gui_move(struct mb5_gui *g, int down)
{
    struct mb5_gui *parent = g->parent, *after, *other;

    if (!parent || g->kind == MB5_GUI_MENUS)
        return 0;
    other = down ? g->next : before(g);
    if (other && mb5_gui_fits(other->kind, g->kind))
        return move_into(other, g, down);
    if (other && other->kind != MB5_GUI_MENUS) {
        after = down ? other : before(other);
    } else {
        /* out of it, or to the next menu or window */
        for (; parent->parent && !mb5_gui_fits(parent->parent->kind, g->kind);
             parent = parent->parent) {
            other = down ? parent->next : before(parent);
            if (other && mb5_gui_fits(other->kind, g->kind))
                return move_into(other, g, down);
        }
        after = down ? parent : before(parent->parent ? parent : g);
        parent = parent->parent;
        if (!parent)
            return 0;
    }
    mb5_gui_remove(g);
    mb5_gui_insert(parent, after, g);
    return 1;
}

struct mb5_gui *mb5_gui_wrap(struct mb5_gui *item)
{
    struct mb5_gui *group;

    if (!item->parent || !mb5_gui_fits(MB5_GUI_GROUP, item->kind) ||
        !(group = mb5_gui_new(MB5_GUI_GROUP, "")))
        return NULL;
    mb5_gui_insert(item->parent, item, group);
    mb5_gui_remove(item);
    mb5_gui_insert(group, NULL, item);
    return group;
}

struct mb5_gui *mb5_gui_unwrap(struct mb5_gui *group)
{
    struct mb5_gui *parent = group->parent, *first = group->child, *after = group, *g;

    if (!parent || group->kind != MB5_GUI_GROUP || parent->kind == MB5_GUI_REGISTER)
        return NULL;
    while ((g = group->child) != NULL) {
        mb5_gui_remove(g);
        mb5_gui_insert(parent, after, g);
        after = g;
    }
    mb5_gui_free(group);
    return first ? first : parent;
}

int mb5_gui_drop(struct mb5_gui *item, struct mb5_gui *above)
{
    struct mb5_gui *parent, *after = NULL;

    if (!item->parent || item->kind == MB5_GUI_MENUS)
        return 0;
    for (parent = above; parent; parent = parent->parent)
        if (parent == item)
            return 0;
    for (parent = above; parent && !mb5_gui_fits(parent->kind, item->kind);
         parent = parent->parent)
        after = parent;
    if (!parent)
        return 0;
    if (!after)
        return move_into(parent, item, 1);
    mb5_gui_remove(item);
    mb5_gui_insert(parent, after, item);
    return 1;
}

struct mb5_gui *mb5_gui_twice(struct mb5_gui *root, struct mb5_gui *item)
{
    struct mb5_gui *copy, *g;
    char base[32], fresh[32];
    size_t n;

    if (!item->parent || item->kind == MB5_GUI_MENUS)
        return NULL;
    copy = mb5_gui_copy(item);
    if (!copy)
        return NULL;
    mb5_gui_insert(item->parent, item, copy);
    for (g = copy; g; g = mb5_gui_next(g, copy))
        if (*g->name) {
            strcpy(base, g->name);
            *g->name = 0;
            for (n = strlen(base); n > 1 && base[n - 1] >= '0' && base[n - 1] <= '9'; )
                base[--n] = 0;
            mb5_gui_free_name(root, base, fresh);
            strcpy(g->name, fresh);
        }
    return copy;
}

int mb5_gui_rename(struct mb5_gui *root, struct mb5_gui *item, const char *name)
{
    const struct mb5_gui_about *a;
    struct mb5_gui *g;
    const char *v;
    char old[32], event[48];
    int i;

    strcpy(old, item->name);
    memset(item->name, 0, sizeof item->name);
    for (i = 0; name[i] && i < (int)sizeof item->name - 1; i++)
        item->name[i] = name[i];
    if (item->kind != MB5_GUI_WINDOW || !*old)
        return 1;
    for (g = root; g; g = mb5_gui_next(g, root))
        for (i = 0; (a = mb5_gui_about(g->kind, i)) != NULL; i++) {
            v = mb5_gui_get(g, a->name);
            if (a->type == MB5_GUI_P_EVENT && !strncmp(v, "*OPEN ", 6) && same(v + 6, old)) {
                sprintf(event, "*OPEN %s", item->name);
                if (!mb5_gui_set(g, a->name, event))
                    return 0;
            }
        }
    return 1;
}

/* ------------------------------------------------------------ the file --- */

static int letter(int c)
{
    return (c >= 'A' && c <= 'Z') || (c >= 'a' && c <= 'z') || (c >= '0' && c <= '9') ||
           c == '_' || c == '.';
}

static const char *word(const char *s, const char *end, char *to, int size)
{
    int n = 0;

    while (s < end && (*s == ' ' || *s == '\t'))
        s++;
    while (s < end && letter((unsigned char)*s) && n < size - 1)
        to[n++] = *s++;
    to[n] = 0;
    while (s < end && (*s == ' ' || *s == '\t'))
        s++;
    return s;
}

/* The value up to the end of the line; returns NULL if it is not one. */
static char *value(const char *s, const char *end)
{
    char *v = malloc((size_t)(end - s) + 1);
    long n = 0;

    if (!v)
        return NULL;
    if (s < end && *s == '"') {
        for (s++; s < end; s++) {
            if (*s == '"') {
                if (s + 1 >= end || s[1] != '"')
                    break;
                s++;
            }
            v[n++] = *s;
        }
        if (s++ >= end) {
            free(v);
            return NULL;
        }
        while (s < end && (*s == ' ' || *s == '\t'))
            s++;
    } else {
        while (s < end)
            v[n++] = *s++;
        while (n && (v[n - 1] == ' ' || v[n - 1] == '\t'))
            n--;
    }
    v[n] = 0;
    if (s < end) {
        free(v);
        return NULL;
    }
    return v;
}

struct mb5_gui *mb5_gui_read(const char *t, long length, long *number, char message[80])
{
    const char *stop = t + length, *s, *end, *next;
    struct mb5_gui *root = NULL, *here = NULL, *g;
    char first[40], name[40], *v;
    const char *wrong = NULL;
    int k, good;

    *number = 0;
    for (; t < stop && !wrong; t = next) {
        end = memchr(t, '\n', (size_t)(stop - t));
        if (!end)
            end = stop;
        next = end + 1;
        if (end > t && end[-1] == '\r')          /* from a PC */
            end--;
        ++*number;
        s = word(t, end, first, sizeof first);
        if (*number == 1) {
            word(s, end, name, sizeof name);
            if (strcmp(first, "MBGUI"))
                wrong = "not a file of the GUI builder";
            else if (strcmp(name, "1"))
                wrong = "file of a newer version";
            continue;
        }
        if (!*first) {
            if (s < end)
                wrong = "name expected";
        } else if (root && !here) {
            wrong = "something behind the last END";
        } else if (s < end && *s == '=') {
            for (s++; s < end && (*s == ' ' || *s == '\t'); s++)
                ;
            v = value(s, end);
            if (!here)
                wrong = "property without object";
            else if (!v)
                wrong = "a quote is missing";
            else if (!mb5_gui_set(here, first, v))
                wrong = "not enough memory";
            free(v);
        } else if (!strcmp(first, "END") && s == end) {
            if (here)
                here = here->parent;
            else
                wrong = "END without object";
        } else {
            for (k = 0; k < MB5_GUI_KINDS && strcmp(kinds[k].name, first); k++)
                ;
            s = word(s, end, name, sizeof name);
            if (k == MB5_GUI_KINDS)
                wrong = "unknown kind of object";
            else if (s < end)
                wrong = "end of the line expected";
            else if (strlen(name) >= sizeof here->name)
                wrong = "name is too long";
            else if (here ? !mb5_gui_fits(here->kind, (enum mb5_gui_kind)k)
                          : k != MB5_GUI_APPLICATION)
                wrong = "this object cannot stand here";
            else if (!(g = mb5_gui_new((enum mb5_gui_kind)k, name)))
                wrong = "not enough memory";
            else {
                if (here)
                    mb5_gui_insert(here, last_child(here), g);
                else
                    root = g;
                here = g;
            }
        }
    }
    good = root && !here && !wrong;
    if (!good) {
        sprintf(message, "%s", wrong ? wrong : "END is missing");
        mb5_gui_free(root);
        return NULL;
    }
    return root;
}

struct out { char *s; long length, size; int bad; };

static void put(struct out *o, const char *s)
{
    long n = (long)strlen(s);
    char *more;

    if (o->bad)
        return;
    if (o->length + n + 1 > o->size) {
        more = realloc(o->s, (size_t)(o->size * 2 + n + 1000));
        if (!more) {
            o->bad = 1;
            return;
        }
        o->s = more;
        o->size = o->size * 2 + n + 1000;
    }
    strcpy(o->s + o->length, s);
    o->length += n;
}

static void write_item(struct out *o, const struct mb5_gui *g, int depth)
{
    const struct mb5_gui_about *a;
    const struct mb5_gui_prop *p;
    const struct mb5_gui *c;
    char space[41];
    const char *s;
    char one[2] = "";
    int n = depth * 2 > 36 ? 36 : depth * 2, plain;

    memset(space, ' ', sizeof space);
    space[n] = 0;
    put(o, space);
    put(o, kinds[g->kind].name);
    if (*g->name) {
        put(o, " ");
        put(o, g->name);
    }
    put(o, "\n");
    for (p = g->props; p; p = p->next) {
        put(o, space);
        put(o, "  ");
        put(o, p->name);
        put(o, " = ");
        a = about(g->kind, p->name);
        for (s = p->value; letter((unsigned char)*s) || *s == '-'; s++)
            ;
        plain = *p->value && !*s && (!a || a->type != MB5_GUI_P_TEXT);
        if (!plain)
            put(o, "\"");
        for (s = p->value; *s; s++) {
            one[0] = (unsigned char)*s < 32 ? ' ' : *s;
            put(o, one);
            if (*s == '"')
                put(o, one);
        }
        put(o, plain ? "\n" : "\"\n");
    }
    for (c = g->child; c; c = c->next)
        write_item(o, c, depth + 1);
    put(o, space);
    put(o, "END\n");
}

char *mb5_gui_write(const struct mb5_gui *root)
{
    struct out o = {NULL, 0, 0, 0};

    put(&o, "MBGUI 1\n");
    write_item(&o, root, 0);
    if (o.bad) {
        free(o.s);
        return NULL;
    }
    return o.s;
}

/* ------------------------------------------------------------ the check --- */

static enum mb5_gui_wrong bad_name(const char *s)
{
    struct mb5_lexer lx;
    struct mb5_token t;
    const char *p;

    if (!((*s >= 'A' && *s <= 'Z') || (*s >= 'a' && *s <= 'z')) || strlen(s) > 31)
        return MB5_GUI_BAD_NAME;
    for (p = s; *p; p++)
        if (!letter((unsigned char)*p) || *p == '.')
            return MB5_GUI_BAD_NAME;
    mb5_lex_init(&lx, s, (long)strlen(s));
    lx.dialect = MB5_MB5;
    if (mb5_lex_next(&lx, &t) != MB5_T_NAME)
        return MB5_GUI_KEYWORD;
    /* names of the part that is made, and of mui.bas */
    return (upper(s[0]) == 'G' && upper(s[1]) == 'U' && upper(s[2]) == 'I') ||
           (upper(s[0]) == 'M' && upper(s[1]) == 'U' && upper(s[2]) == 'I') ||
           same(s, "DoMethodA") || same(s, "CallHookPkt") || same(s, "SetAttrsA") ||
           same(s, "CopyMem") ? MB5_GUI_RESERVED : MB5_GUI_GOOD;
}

static const struct mb5_gui *window_called(const struct mb5_gui *root, const char *name)
{
    const struct mb5_gui *w;

    for (w = root->child; w; w = w->next)
        if (*name && same(w->name, name))
            return w;
    return NULL;
}

const char *mb5_gui_reason(enum mb5_gui_wrong why)
{
    static const char *const reason[] = {
        "good", "this is no name", "the name is a word of BASIC", "two things have this name",
        "there is no window", "this event is not known", "this is no number",
        "names with GUI or MUI in front are taken"
    };

    return reason[why];
}

const struct mb5_gui *mb5_gui_check(const struct mb5_gui *root, enum mb5_gui_wrong *why)
{
    const struct mb5_gui_about *a;
    const struct mb5_gui *g, *h;
    const char *v;
    char *end;
    int i;

    *why = MB5_GUI_GOOD;
    if (!root->child) {
        *why = MB5_GUI_NO_WINDOW;
        return root;
    }
    for (g = root; g; g = mb5_gui_next(g, root)) {
        if (*g->name) {
            *why = bad_name(g->name);
            for (h = root; h != g && *why == MB5_GUI_GOOD; h = mb5_gui_next(h, root))
                if (same(g->name, h->name))
                    *why = MB5_GUI_TWICE;
        }
        for (i = 0; *why == MB5_GUI_GOOD && (a = mb5_gui_about(g->kind, i)) != NULL; i++) {
            v = mb5_gui_get(g, a->name);
            if (a->type == MB5_GUI_P_NUMBER && *v) {
                strtol(v, &end, 10);
                if (*end)
                    *why = MB5_GUI_BAD_NUMBER;
            }
            if (a->type != MB5_GUI_P_EVENT || !*v)
                continue;
            if (*v == '*') {
                if (strcmp(v, "*QUIT") && strcmp(v, "*CLOSE") &&
                    (strncmp(v, "*OPEN ", 6) || !window_called(root, v + 6)))
                    *why = MB5_GUI_BAD_EVENT;
                continue;
            }
            *why = bad_name(v);
            for (h = root; h && *why == MB5_GUI_GOOD; h = mb5_gui_next(h, root))
                if (same(v, h->name))
                    *why = MB5_GUI_TWICE;        /* a variable and a SUB */
        }
        if (*why != MB5_GUI_GOOD)
            return g;
    }
    return NULL;
}
