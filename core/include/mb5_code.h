/*
 * MUIBasic5 - intermediate code: a program for a stack machine.
 *
 * The code is an array of 32 bit words: an operation, then its operands. The
 * table in mb5_ops.def says how many operands there are. Values on the stack
 * know their type, because the type of a result may depend on the value:
 * 32767+1 is no INTEGER any more (docs/NUMBERS.md).
 */
#ifndef MB5_CODE_H
#define MB5_CODE_H

#include <stdint.h>
#include "mb5_parse.h"

#define MB5_OUTSIDE 32                  /* arguments for outside() */
#define MB5_BASES   4
#define MB5_NOWHERE (-9)     /* a jump to a label that does not exist */

#define OP(name, operands) MB5_C_##name,
enum mb5_op {
#include "mb5_ops.def"
    MB5_CODES
};
#undef OP

/* Form of a graphics command: MB5_FORM() of the word that belongs to it (CLOSE,
 * OUTPUT, PSET, XOR ..., MB5_BOX or MB5_BOXFILL), and STEP. MB5_PERIOD: SOUND as in
 * ACE, which wants a period instead of a frequency. MB5_PC: SCREEN as in QBasic,
 * with less than five numbers. MB5_PLANE: WINDOW as there, which has no number.
 * GADGET: MB5_TAG keeps number and value of a tag for the GADGET that follows, which is
 * MB5_GADTOOLS or SETATTR. */
enum { MB5_STEP1 = 1, MB5_STEP2 = 2, MB5_BOX = 1000, MB5_BOXFILL,
       MB5_PERIOD, MB5_PC, MB5_PLANE, MB5_GADTOOLS, MB5_TAG };
/* CALL of something that is no SUB: a function, rules of ACE; the type of the
 * function is in the upper byte. */
enum { MB5_OUT_FUNCTION = 1, MB5_OUT_ACE = 2 };
#define MB5_FORM(word)  (((word) + 1) << 8)
#define MB5_WORD(form)  (((form) >> 8) - 1)

/* A variable, array or hidden value. Every SUB has its own ones. In AmigaBASIC
 * they keep their values between two calls (STATIC); local ones do not, and a
 * call from inside the SUB puts them aside. */
struct mb5_var {
    char  *name;          /* in capitals, without type character */
    char   type;          /* MB5_TY_ */
    char   array;
    char   common;        /* COMMON, for CHAIN */
    char   shared;        /* DIM SHARED */
    int    scope;         /* 0 main program, n SUB or DEF FN n-1 */
    int    local;         /* 0, or 1 + its number among those of the SUB */
};

struct mb5_sub {
    char  *name;
    char   type;          /* result of DEF FN */
    char   fn;
    char   suffix;
    int    params;        /* they are the variables first ... */
    int    first;
    long   pc, end;       /* the code of a SUB */
    int    result;        /* variable with the value of a FUNCTION, or -1 */
    int    again;         /* may call itself */
    int    from, to;      /* its variables that are no parameters, with others
                             between them */
    int    locals;
    int    entry;         /* only for the system: MB5_K_CALLBACK, MB5_K_TASKPROC */
};

struct mb5_data {
    char  *text;
    long   length;
    int    quoted;
    long   line;
};

struct mb5_number {       /* a line number of the program, for ERL */
    long   number;
    long   pc;
};

/* ASSEM: where the code looks for a variable. MB5_IN_SUB: -n(a5), else -n(a4);
 * MB5_IN_ADDRESS: its address is there, not its value. */
enum { MB5_IN_SUB = 1, MB5_IN_ADDRESS = 2 };

/* ASSEM, external functions and their memory as one block, see mb5_asm.h */
struct mb5_native_block {
    unsigned char *data;
    long           size;
    long          *reloc;                        /* LONGs: add the address of the block */
    int            relocs;
    int            chip;                         /* has to be in Chip RAM */
    long           base[MB5_BASES];              /* 1 + place for the address of dos,
                                                    graphics, intuition.library and for
                                                    Output(), or 0 */
};

#define MB5_BY_GOTO 0x4000                       /* see ONEVENT in mb5_ops.def */

struct mb5_program {
    int32_t           *code;
    long               size;
    long               entry;    /* the direct line behind the program */
    struct mb5_var    *var;
    int                vars;
    int                own;      /* those not only used in direct lines */
    struct mb5_sub    *sub;
    int                subs;
    struct mb5_data   *data;
    int                datas;
    struct mb5_string *text;     /* constants */
    int                texts;
    int                files;    /* so many at the end: names of included files */
    struct mb5_number *number;
    int                numbers;
    struct mb5_native_block machine;
    long               room[6];  /* allocated entries of the tables above */
};

struct mb5_string {
    long   refs;
    long   length;
    char  *s;
};

/* Makes code from a tree that went through mb5_parse() and mb5_check() without
 * hard errors; the others become errors at run time. Returns 0 after reporting what went wrong. Statements the interpreter does not know
 * yet become MB5_C_UNSUPPORTED and only stop the program when they are
 * reached. Free the program with mb5_program_free() in any case.
 *
 * direct may be NULL, or a child of the root: a line typed in direct mode, put
 * behind the program. Its code comes behind that of the program, which is the
 * same with and without it. before is the program with the direct line before
 * this one, or NULL: its variables keep their places. */
int mb5_generate(struct mb5_program *program, const struct mb5_tree *tree,
                 const struct mb5_node *direct,
                 const struct mb5_program *before, mb5_report report, void *ctx);
/* Notes the names of included files, file[1] to file[count - 1], for messages.
 * Returns 0 without memory. */
int mb5_program_files(struct mb5_program *program, char *const *file, int count);
void mb5_program_free(struct mb5_program *program);

/* The first line of the same file that has a statement and is not above this
 * one; 0 if there is none. */
long mb5_program_line(const struct mb5_program *program, long line);

/* Prints the code, for tests and for the curious. */
void mb5_program_dump(const struct mb5_program *program,
                      int (*put)(void *ctx, const char *text, long length),
                      void *ctx);

#endif
