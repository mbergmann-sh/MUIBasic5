/*
 * MUIBasic5 - what the parts of the IDE know of each other.
 *
 * Everything here belongs to the main task. The compiler runs as a program of
 * its own (build.c).
 */
#ifndef IDE_H
#define IDE_H

#include <proto/exec.h>
#include <proto/dos.h>
#include <proto/intuition.h>
#include <proto/utility.h>
#include <proto/muimaster.h>
#include <clib/alib_protos.h>
#include <libraries/mui.h>
#include <libraries/iffparse.h>
#include "mb5editor.h"
#define MUIBasic5_NUMBERS
#include "mb5_strings.h"

#define MB5_NAME    "MUIBasic5"
#define MB5_VERSION "0.2"
#define MB5_DATE    "01.01.2027"
#define PATH_SIZE   512
#define MB5_DEFAULT_CPU 1           /* 68020 */

enum {                              /* menu items, buttons and other events */
    ID_NEW3 = 100, ID_NEW2, ID_OPEN, ID_SAVE, ID_SAVEAS, ID_QUIT,
    ID_UNDO, ID_REDO, ID_CUT, ID_COPY, ID_PASTE, ID_FIND, ID_FINDNEXT, ID_REPLACE,
    ID_RUN, ID_CPU, ID_CPU_LAST = ID_CPU + 4, ID_FPU, ID_DEBUG, ID_DIRECT,
    ID_FDCONVERT, ID_QBASIC, ID_MUIGUI, ID_REACTION, ID_GADTOOLS,
    ID_PREFS, ID_PREFS_SAVE, ID_PREFS_SAVEAS, ID_PREFS_LOAD, ID_PREFS_MUI,
    ID_MANUAL, ID_COMMANDS, ID_ABOUT, ID_ABOUTMUI,
    ID_COMPILE, ID_NEW, ID_NEW_OK, ID_NEW_CANCEL, ID_JUMP, ID_STOP,
    ID_DEBUG_GO, ID_DEBUG_STEP, ID_DEBUG_OVER, ID_DEBUG_OUT, ID_DEBUG_PAUSE,
    ID_DEBUG_END, ID_DEBUG_JUMP,
    ID_FIND_NEXT, ID_FIND_REPLACE, ID_FIND_ALL, ID_GOTO, ID_GOTO_OK, ID_GOTO_CANCEL,
    ID_PREFS_WIN_SAVE, ID_PREFS_WIN_USE, ID_PREFS_WIN_CANCEL, ID_PREFS_WIN_COLOURS,
    ID_COMMANDS_FILTER, ID_COMMANDS_SHOW, ID_COMMANDS_WORD,
    ID_COMMANDS_OK,
    ID_GUI_SELECT, ID_GUI_REFRESH, ID_GUI_NEW, ID_GUI_OPEN, ID_GUI_SAVE, ID_GUI_SAVEAS,
    ID_GUI_UNDO, ID_GUI_UP, ID_GUI_DOWN, ID_GUI_TWICE, ID_GUI_DELETE, ID_GUI_PROGRAM,
    ID_GUI_PREVIEW, ID_GUI_UNSHOW, ID_GUI_WRAP, ID_GUI_UNWRAP, ID_GUI_DROP,
    ID_GUI_ADD, ID_GUI_ADD_LAST = ID_GUI_ADD + 31       /* and a kind of object */
};

extern Object *app, *win;

/* ---- locale.c */
void        locale_open(void);
void        locale_close(void);
const char *txt(LONG id);           /* MSG_... in the language of the user */

/* ---- main.c */
IPTR value(Object *o, ULONG attribute);
LONG ask(LONG gadgets, const char *format, ...);    /* 1, 2, ... and 0 */
void handle(ULONG id);              /* does what a menu item does */
/* Full path of a file beside the IDE. */
void own_path(char *path, const char *name);
void tool_path(char *path);                     /* of mb5, which compiles and runs */

/* ---- gui.c */
BOOL gui_open(void);
void gui_status(const char *format, ...);
const char *gui_status_text(void);
void gui_hint(const char *text);    /* in place of the status, until it is "" */
const char *gui_hint_text(void);
void gui_position(void);            /* cursor, processor, language, title */
void gui_target(int cpu, int fpu);  /* marks the menu items */
void gui_get_target(int *cpu, int *fpu);
/* Asks for a file; path is what to start with and the answer. With more the
 * user can take several files, and more() gets each. FALSE: no file. */
BOOL gui_file(char *path, LONG title, BOOL save, const char *pattern,
              void (*more)(const char *path));
extern Object *gui_pages, *gui_titles, *gui_messages;

/* ---- docs.c */
struct doc {
    struct Node node;
    Object *page, *tab, *editor;
    char    path[PATH_SIZE];        /* "" if it was never saved */
    char    name[108];              /* to show */
    char    label[116];             /* on the tab */
    char    home[PATH_SIZE];        /* where a new one belongs, or "" */
    BOOL    tokenised;              /* the file is; saving makes it plain */
    char    program[PATH_SIZE];     /* another name for the compiled one, or "" */
    int     dialect;                /* that REM $DIALECT asks for, or 0 */
};
extern struct Hook docs_changed;
BOOL        docs_init(void);
void        docs_exit(void);
struct doc *doc_current(void);
struct doc *doc_add(const char *path, const char *text, BOOL tokenised);
struct doc *doc_template(int system, int dialect);              /* 2 or 3 */
struct doc *doc_open(const char *path);            /* tells about errors */
BOOL        doc_save(struct doc *d);
BOOL        doc_save_as(struct doc *d);
BOOL        doc_save_to(struct doc *d, const char *path);
BOOL        doc_close(struct doc *d, BOOL force);
BOOL        doc_changed(const struct doc *d);
void        doc_show(struct doc *d);
void        doc_goto(struct doc *d, LONG line, LONG column, BOOL mark);
struct doc *doc_find(const char *path);
struct doc *docs_named(const char *name);           /* as on the tab, or NULL */
void        docs_settings(void);                    /* after a change of them */
void        doc_directory(const struct doc *d, char *path);
BOOL        docs_may_quit(void);
void        docs_no_line(void);          /* no line is marked as the current one */
/* Calls stop() for every breakpoint, if it is not NULL; returns their number. */
LONG        docs_stops(void (*stop)(struct doc *d, LONG line));
char       *doc_text(struct doc *d);               /* FreeVec() it */
void        doc_call(struct doc *d, const char *name, const char *from);
struct text { char *s; long used, room; };          /* starts as {NULL, 0, 0} */
int         text_add(void *text, const char *s, long length);  /* FreeVec() its s */
char       *read_file(const char *path, LONG *size);   /* FreeVec() it */
BOOL        write_file(const char *path, const char *text);

/* ---- build.c */
BOOL  build_init(void);
void  build_exit(void);
ULONG build_signal(void);
void  build_done(void);             /* after the signal */
BOOL  build_may_replace(const char *path);     /* no file there, or a program */
BOOL  build_compile(struct doc *d, const char *to);    /* to NULL: run it */
void  build_convert(const char *fd);
void  build_direct(struct doc *d);
BOOL  build_working(void);
LONG  build_result(void);
int   build_dialect(const struct doc *d);
const char *build_dialect_word(const struct doc *d);
BOOL  build_target_name(const struct doc *d, char *path);
LONG  build_messages(void);
BOOL  build_message(LONG n, char *buffer, LONG size);
void  build_jump(LONG n);           /* message n, -1 the active one */
void  run_program(const char *command, const char *title, const char *directory);

void  build_add(const char *name, LONG line, const char *text);     /* a message */

/* Lists the messages in a file and deletes it; source is the copy of name. */
void  build_show(const char *file, const char *source, const char *name);
void  build_scratch(char *path, const char *name);      /* a file in T: */

/* ---- convert.c */
BOOL    convert_qbasic(const char *path);       /* FALSE: the status tells why */
void    convert_notes(const char *name, const char *text);

/* ---- debug.c */
Object *debug_window(void);
BOOL    debug_init(void);
void    debug_exit(void);
ULONG   debug_signal(void);
void    debug_event(ULONG signals); /* after Wait() */
void    debug_open(void);
BOOL    debug_run(struct doc *d);   /* starts it, or lets it go on */
BOOL    debug_command(ULONG id);    /* ID_DEBUG_...; FALSE: not now */
void    debug_jump(void);
void    debug_stops(void);          /* breakpoints have changed */
BOOL    debug_may_quit(void);       /* ends the program */
const char *debug_where(void);      /* "", "running", "end", "step 12 name" ... */
const char *debug_variable(const char *name);
void    debug_calls(char *to, LONG size);

/* ---- find.c */
Object *find_window(void);
Object *goto_window(void);
void    goto_open(void);
void    goto_close(BOOL jump);
Object *new_window(void);
void    new_open(int system);         /* 2, 3, or 0 for the one of the last time */
void    new_make(void);
void    new_close(void);
void    find_open(BOOL replace);
BOOL    find_next(void);
void    find_replace(void);
LONG    find_replace_all(void);
void    find_set(const char *text, const char *with, BOOL with_case);

/* ---- prefs.c */
Object *prefs_window(void);
void    prefs_start(void);
void    prefs_open(void);
void    prefs_save(void);
void    prefs_use(void);
void    prefs_cancel(void);
void    prefs_colours(void);        /* back to ours, in the window */
void    prefs_editor(Object *editor);   /* gives it colours and so on */
void    prefs_save_as(void);
void    prefs_load(void);
void    prefs_write(const char *file);
void    prefs_read(const char *file);
int     prefs_cpu(void), prefs_fpu(void), prefs_level(void), prefs_dialect(void);
const char *prefs_author(void), *prefs_company(void), *prefs_email(void);
const char *prefs_path(void);
BOOL    prefs_capitals(void);       /* write the keywords of a text in capitals? */

/* ---- commands.c */
Object *commands_window(void);
Object *commands_text_window(void);
void    commands_open(void);
void    commands_filter(void);
void    commands_show(void);
void    commands_ok(void);
void    commands_word(const char *word);         /* the list with this one, and its text */
/* How to write a command, in one line; "" if it is not known */
const char *commands_syntax(const char *word);
void    commands_exit(void);

/* ---- builder.c */
Object *builder_window(void);
BOOL    builder_open(const char *file);         /* NULL: only the window */
BOOL    builder_is_file(const char *name);      /* .mbgui? */
BOOL    builder_handle(ULONG id);               /* ID_MUIGUI, ID_GUI_... */
BOOL    builder_command(const char *action, const char *v, char *answer, LONG size);
BOOL    builder_may_quit(void);
void    builder_close(void);                    /* before the application goes */
void    builder_exit(void);                     /* and after it */

/* ---- preview.c */
struct mb5_gui;
BOOL    preview_open(const struct mb5_gui *w);  /* this window, in place of another one */
void    preview_close(void);
BOOL    preview_is_open(void);

/* ---- rexx.c */
extern const struct MUI_Command rexx_commands[];
void rexx_exit(void);

#endif
