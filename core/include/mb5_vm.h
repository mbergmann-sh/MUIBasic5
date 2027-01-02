/*
 * MUIBasic5 - interpreter for the intermediate code.
 *
 * No AmigaOS calls: files, screen and clock come from the host.
 */
#ifndef MB5_VM_H
#define MB5_VM_H

#include "mb5_code.h"

/* An argument of a graphics command. */
struct mb5_arg {
    char        type;       /* 0 left out, 'n' number, '$' text, 'm' memory */
    char        element;    /* memory: type of the array, % & ! # */
    long        n;          /* whole number; length of text; bytes of memory */
    double      d;
    const char *s;          /* text, ends with 0 */
    void       *p;          /* memory */
};

#define MB5_ARGS 12
#define MB5_OUTSIDE 32                  /* arguments for outside() */

enum {
    MB5_ON_BREAK = 1, MB5_ON_TIMER = 2, MB5_ON_MENU = 4, MB5_ON_MOUSE = 8,
    MB5_ON_COLLISION = 16, MB5_ON_WINDOW = 32, MB5_ON_GADGET = 64, MB5_ON_ERROR = 128
};
#define MB5_EVENTS 8

/* What machine() does: calls code with these bytes on the stack, or (MB5_J_BELOW) 8 bytes
 * below it, as a SUB of ACE expects them; puts the address of library number bytes into
 * result; or is told that code was written to memory. */
enum mb5_jump_kind { MB5_J_CALL, MB5_J_BELOW, MB5_J_BASE, MB5_J_WRITTEN };
struct mb5_jump {
    int32_t              kind;
    long                 address;
    const unsigned char *stack;
    long                 bytes;                  /* an even number */
    const void          *a4, *a5;
    long                 result[2];              /* d0, d1 */
};

/* Error numbers are those of AmigaBASIC; 0 means that all went well. */
struct mb5_vm;
struct mb5_host {
    void *ctx;
    /* screen; printer is 1 for LPRINT */
    int   (*write)(void *ctx, int printer, const char *text, long length);
    /* one line without its end; returns its length, or -1 at the end of the
     * input. At most size characters. */
    long  (*read_line)(void *ctx, char *buffer, long size);
    /* INKEY$, or INPUT$ with wait: a character, or -1 */
    int   (*key)(void *ctx, int wait);
    /* CLS, LOCATE and so on; an argument left out is -1. Returns an error
     * number, for CSRLIN the line of the cursor. */
    int   (*console)(void *ctx, int keyword, const long *arg, int count);
    /* PSET, WINDOW and so on. Points come as x and y, and every place has its
     * argument, even if it was left out. A function puts its value into
     * arg[0].n. Returns an error number, or -1 if there is no screen. */
    int   (*graphic)(void *ctx, int keyword, int form, struct mb5_arg *arg,
                     int count);
    /* CALL of a routine in a library, or else of the code at address if that is
     * not 0. flags: MB5_OUT_... Returns an error number; result has two values. */
    int   (*outside)(void *ctx, const char *name, int flags, long address,
                     const long *arg, int count, long *result);
    /* files; mode I, O, A or R. NULL and an error number on failure. */
    void *(*open)(void *ctx, const char *name, int mode, int *error);
    long  (*read)(void *ctx, void *file, char *buffer, long size);
    int   (*put)(void *ctx, void *file, const char *text, long length);
    int   (*seek)(void *ctx, void *file, long position);
    long  (*size)(void *ctx, void *file);
    int   (*close)(void *ctx, void *file);
    /* KILL, NAME, CHDIR, FILES; a and b may be NULL */
    int   (*command)(void *ctx, int keyword, const char *a, const char *b);
    /* SAVE; name may be NULL, format is A, B, P or 0 */
    int   (*save)(void *ctx, const char *name, int format);
    /* seconds since midnight; the other values may be NULL */
    double (*clock)(void *ctx, int *year, int *month, int *day);
    long  (*memory)(void *ctx, long which);      /* FRE */
    /* What has happened since the last call: bits MB5_ON_... */
    int   (*poll)(void *ctx);
    /* Keyword TIMER: report MB5_ON_TIMER every so many seconds, 0 never again.
     * Keyword WINDOW: 1 a click on the close gadget is for the program, 0 not.
     * Keyword 0: poll() has to be called soon, something is waiting. */
    void  (*event)(void *ctx, int keyword, double seconds);
    /* ARG$: word n of the command line, 0 is the program. NULL: there is none. */
    const char *(*argument)(void *ctx, int n);
    /* ALLOC; kind 0 to 7 as in the manual of ACE. NULL: no memory. */
    void *(*allocate)(void *ctx, long size, int kind);
    void  (*release)(void *ctx, void *memory);
    /* HANDLE: what the system knows this file by, or 0 */
    long  (*handle)(void *ctx, void *file);
    /* CALLBACK, or TASKPROC with task: 68k code that calls mb5_vm_enter() for the
     * code at pc. NULL: no memory. pc < 0: none of it is needed any longer. */
    void *(*hook)(void *ctx, struct mb5_vm *vm, long pc, int task);
    /* Code of the program itself. Returns an error number. */
    int   (*machine)(void *ctx, struct mb5_jump *j);
};

enum mb5_vm_status {
    MB5_VM_END,
    MB5_VM_STOP,
    MB5_VM_SYSTEM,
    MB5_VM_BREAK,
    MB5_VM_ERROR,           /* mb5_vm_error() */
    MB5_VM_UNSUPPORTED,     /* mb5_vm_keyword(), -1 if it is no keyword */
    MB5_VM_CHAIN,           /* CHAIN or RUN, see mb5_vm_chain() */
    MB5_VM_PROGRAM,         /* LIST and others, see mb5_vm_chain() */
    MB5_VM_LEFT             /* only inside of mb5_vm_enter() */
};

struct mb5_chain {
    char       *name;       /* NULL: RUN without a file, the same program */
    int         command;    /* MB5_VM_PROGRAM: the keyword */
    int         dash;       /* and its range is from-to, from- or -to */
    int         run;        /* RUN: no variables are kept */
    int         files;      /* but open files are */
    int         all;        /* keep all variables, not only COMMON */
    int         merge;      /* add the file to the program */
    const char *from, *to;  /* lines (to delete first), or NULL */
    long        line;       /* where to start, 0 at the beginning */
};

struct mb5_vm *mb5_vm_new(const struct mb5_host *host);
void mb5_vm_free(struct mb5_vm *vm);

/* Loads a program; it has to stay until the next one or mb5_vm_free().
 * After MB5_VM_CHAIN the old program must still be there: variables of COMMON
 * or ALL go over to the new one and files stay open. Otherwise all is new.
 * Returns an error number; the new program stays loaded if that is 8 (no such
 * line), not if it is 7. */
int mb5_vm_load(struct mb5_vm *vm, const struct mb5_program *program);

/* Direct mode: program is the loaded one again, now with a direct line, which
 * the next mb5_vm_run() executes. All variables stay. Returns an error
 * number. */
int mb5_vm_direct(struct mb5_vm *vm, const struct mb5_program *program);
enum mb5_vm_status mb5_vm_run(struct mb5_vm *vm);

/* The system calls a SUB with CALLBACK while the program is in a library: arg has its
 * three addresses. NULL: the SUB of a task. Returns its value. */
long mb5_vm_enter(struct mb5_vm *vm, long pc, const long *arg);

/* TASKPROC: where a task is in the program; variables, files and memory are for all
 * tasks. Only one of them may be in mb5_vm_... at a time, and mb5_vm_switch() keeps
 * in from where the last one was. host is what the new one may use. */
struct mb5_thread;
struct mb5_thread *mb5_thread_new(const struct mb5_vm *vm, const struct mb5_host *host,
                                  const volatile unsigned char *signal);
void mb5_thread_free(struct mb5_vm *vm, struct mb5_thread *t);
void mb5_vm_switch(struct mb5_vm *vm, struct mb5_thread *from, struct mb5_thread *to);
/* After an error in a task: the program of to has it as soon as it runs. */
void mb5_vm_blame(const struct mb5_vm *vm, struct mb5_thread *to);

/* What MB5_VM_CHAIN or MB5_VM_PROGRAM asked for did not work: the next
 * mb5_vm_run() goes on with this error, which ON ERROR can catch. */
void        mb5_vm_raise(struct mb5_vm *vm, int error);

int         mb5_vm_error(const struct mb5_vm *vm);
int         mb5_vm_keyword(const struct mb5_vm *vm);
/* Name of the included file mb5_vm_line() belongs to, or NULL: the program. */
const char *mb5_vm_file(const struct mb5_vm *vm);
const struct mb5_chain *mb5_vm_chain(const struct mb5_vm *vm);
long        mb5_vm_line(const struct mb5_vm *vm);    /* of the source, from 1;
                                                        0 the direct line */

/* ---- for a debugger; compiled programs have none of it */

enum mb5_why { MB5_AT_STATEMENT, MB5_AT_STOP, MB5_AT_ERROR };

/* Is called before every statement, at STOP (the program goes on behind it)
 * and when an error ends the program, mb5_vm_error(). The variables may be
 * looked at. Returns 0 to end the program as SYSTEM does. */
typedef int (*mb5_watch)(void *ctx, struct mb5_vm *vm, enum mb5_why why);
void mb5_vm_watch(struct mb5_vm *vm, mb5_watch watch, void *ctx);

struct mb5_call {
    int         kind;       /* 0 GOSUB, 1 SUB, 2 DEF FN, 3 ON TIMER and others */
    const char *name;       /* of the SUB, function or event, or NULL */
    long        line;       /* of the statement that has called */
    const char *file;       /* like mb5_vm_file() */
};
const struct mb5_program *mb5_vm_program(const struct mb5_vm *vm);
long mb5_vm_place(const struct mb5_vm *vm);          /* of the statement */
int  mb5_vm_trace(const struct mb5_vm *vm);          /* after TRON */
int  mb5_vm_depth(const struct mb5_vm *vm);          /* number of calls */
/* Call n, 0 is the last one. Returns 0 if there are not so many. */
int  mb5_vm_call(const struct mb5_vm *vm, int n, struct mb5_call *call);
int  mb5_vm_scope(const struct mb5_vm *vm);          /* see struct mb5_var */
/* Name with its type, and value of a variable, cut to what fits. */
void mb5_vm_show(const struct mb5_vm *vm, int var, char *name, long name_size,
                 char *value, long value_size);

/* English text of an error number. */
const char *mb5_runtime_text(int error);

#endif
