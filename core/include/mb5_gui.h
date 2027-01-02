/*
 * MUIBasic5 - model of a user interface for the GUI builder: a tree of windows,
 * groups, gadgets and menus. It knows nothing about MUI; only mb5_guibas.c does.
 * No AmigaOS calls.
 *
 * The file (.mbgui) is text in ISO-8859-1. Indenting is only for the reader:
 *
 *     MBGUI 1
 *     APPLICATION
 *       Title = "Names"
 *       WINDOW main
 *         Title = "Names"
 *         BUTTON add
 *           Text = "_Add"
 *           OnClick = AddName
 *         END
 *       END
 *     END
 *
 * A value is one word, or a text in quotes with "" for a quote, like in BASIC.
 * Properties nobody knows stay in the file, for newer versions and other targets
 * (ReAction.Name, GadTools.Name).
 */
#ifndef MB5_GUI_H
#define MB5_GUI_H

enum mb5_gui_kind {
    MB5_GUI_APPLICATION, MB5_GUI_WINDOW, MB5_GUI_GROUP, MB5_GUI_REGISTER,
    MB5_GUI_LABEL, MB5_GUI_TEXT, MB5_GUI_BUTTON, MB5_GUI_STRING, MB5_GUI_CHECK,
    MB5_GUI_CYCLE, MB5_GUI_RADIO, MB5_GUI_SLIDER, MB5_GUI_GAUGE, MB5_GUI_LIST,
    MB5_GUI_SPACE, MB5_GUI_LINE,
    MB5_GUI_MENUS, MB5_GUI_MENU, MB5_GUI_ITEM, MB5_GUI_SEPARATOR,
    MB5_GUI_KINDS
};

enum mb5_gui_type {
    MB5_GUI_P_TEXT,
    MB5_GUI_P_NUMBER,
    MB5_GUI_P_FLAG,      /* 0 or 1 */
    MB5_GUI_P_CHOICE,    /* one of the words in choices: "left|center|right" */
    MB5_GUI_P_ENTRIES,   /* several texts: "one|two" */
    MB5_GUI_P_EVENT      /* SUB, or *QUIT, *CLOSE, *OPEN window */
};

struct mb5_gui_about {              /* a property a kind can have */
    const char       *name;
    enum mb5_gui_type type;
    const char       *normal;       /* without it in the file */
    const char       *choices;
};

struct mb5_gui_prop {
    struct mb5_gui_prop *next;
    char                *value;
    char                 name[1];
};

struct mb5_gui {
    struct mb5_gui      *parent, *child, *next;
    struct mb5_gui_prop *props;
    enum mb5_gui_kind    kind;
    char                 name[32];  /* of the variable; may be empty */
};

const char *mb5_gui_kind_name(enum mb5_gui_kind kind);
/* The properties of a kind, one after another; NULL behind the last one. */
const struct mb5_gui_about *mb5_gui_about(enum mb5_gui_kind kind, int index);
/* May a kind stand directly in the other one? */
int mb5_gui_fits(enum mb5_gui_kind parent, enum mb5_gui_kind child);

/* All of these return NULL or 0 if there is no memory. */
struct mb5_gui *mb5_gui_new(enum mb5_gui_kind kind, const char *name);
void mb5_gui_free(struct mb5_gui *item);                /* takes it out, with all in it */
void mb5_gui_insert(struct mb5_gui *parent, struct mb5_gui *after, struct mb5_gui *item);
                                                        /* after NULL: as the first */
void mb5_gui_remove(struct mb5_gui *item);              /* out of the tree, not freed */
struct mb5_gui *mb5_gui_copy(const struct mb5_gui *item);
struct mb5_gui *mb5_gui_next(const struct mb5_gui *item, const struct mb5_gui *root);
                                                        /* in the order of the file */
const char *mb5_gui_get(const struct mb5_gui *item, const char *name);   /* never NULL */
long mb5_gui_number(const struct mb5_gui *item, const char *name);
int mb5_gui_set(struct mb5_gui *item, const char *name, const char *value);

/* Editing. A new object goes into the chosen one, or behind the nearest one around it
 * where it fits. A menu makes its MENUS and an item its menu. NULL: no place or memory. */
struct mb5_gui *mb5_gui_add(struct mb5_gui *root, struct mb5_gui *chosen,
                            enum mb5_gui_kind kind, const char *name);
/* One place up or down, into groups and out of them; 0: there is none. */
int mb5_gui_move(struct mb5_gui *item, int down);
/* Puts a new group around a gadget, in its place. NULL: it cannot be in a group. */
struct mb5_gui *mb5_gui_wrap(struct mb5_gui *item);
/* Takes a group away, what was in it stays: the first of it, or the parent if there is
 * nothing. NULL: it is no group, or a page of a register. */
struct mb5_gui *mb5_gui_unwrap(struct mb5_gui *group);
/* Moves an item below another line of the tree: into it if it fits, otherwise behind it
 * or the nearest one around it. 0: no place. */
int mb5_gui_drop(struct mb5_gui *item, struct mb5_gui *above);
struct mb5_gui *mb5_gui_twice(struct mb5_gui *root, struct mb5_gui *item);  /* behind it */
/* A name nobody has: name and a number. */
void mb5_gui_free_name(const struct mb5_gui *root, const char *name, char to[32]);
int mb5_gui_rename(struct mb5_gui *root, struct mb5_gui *item, const char *name);
                                                        /* *OPEN of a window goes with it */

/* On an error NULL, with its line and an English text in message. */
struct mb5_gui *mb5_gui_read(const char *text, long length, long *line,
                             char message[80]);
char *mb5_gui_write(const struct mb5_gui *root);        /* free() it */

/* The first thing that makes no program: returns its item and the reason. */
enum mb5_gui_wrong {
    MB5_GUI_GOOD, MB5_GUI_BAD_NAME, MB5_GUI_KEYWORD, MB5_GUI_TWICE, MB5_GUI_NO_WINDOW,
    MB5_GUI_BAD_EVENT, MB5_GUI_BAD_NUMBER, MB5_GUI_RESERVED
};
const struct mb5_gui *mb5_gui_check(const struct mb5_gui *root, enum mb5_gui_wrong *why);

/* The program: old is the text so far, or NULL for a new one. Only the part between
 * the two marks is made again, and SUBs for events that are missing are added in
 * front of it. name: the .mbgui file. free() it. */
char *mb5_gui_program(const struct mb5_gui *root, const char *old, const char *name);

extern const char *const mb5_gui_module[];              /* lines, then NULL */

const char *mb5_gui_reason(enum mb5_gui_wrong why);     /* English */

#endif
