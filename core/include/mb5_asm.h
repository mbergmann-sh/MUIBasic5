/*
 * MUIBasic5 - machine code: a small assembler, object files and the linker.
 *
 * All of it becomes one block that can be loaded anywhere: sections follow each
 * other, memory that starts with zeros is part of it. A name that is not defined
 * is looked for when everything is there.
 */
#ifndef MB5_ASM_H
#define MB5_ASM_H

#include <stddef.h>

#define MB5_ASM_NAME 64                          /* with the 0 at the end */

enum mb5_ref_kind {                              /* what a place needs */
    MB5_REF_32, MB5_REF_16, MB5_REF_8,           /* the value itself */
    MB5_REF_PC32, MB5_REF_PC16, MB5_REF_PC8      /* counted from the place */
};

struct mb5_symbol {
    char          name[MB5_ASM_NAME];
    long          value;                         /* place in the block, or a number */
    unsigned char state;                         /* MB5_SYM_ */
    unsigned char weak;                          /* set: may change */
    unsigned char public;                        /* others may use it */
    long          common;                        /* so much memory if nobody defines it */
};
enum { MB5_SYM_UNKNOWN, MB5_SYM_PLACE, MB5_SYM_NUMBER };

struct mb5_ref {
    long at;
    long add;
    int  symbol;
    int  kind;
    int  line;
};

struct mb5_machine {
    unsigned char     *data;
    long               size, room;
    struct mb5_symbol *symbol;
    int                symbols, symbol_room;
    struct mb5_ref    *ref;                      /* to names that are not here */
    int                refs, ref_room;
    long              *reloc;                    /* LONGs: add the start of the block */
    int                relocs, reloc_room;
    int                chip;                     /* some of it has to be in Chip RAM */
    int                failed;                   /* no memory */
    int                line;                     /* of the error */
    char               message[120];
};

/* One piece of source; line: number of its first line. */
struct mb5_asm_text {
    const char *text;
    long        length;
    int         line;
    const char *label;                           /* stands in front, or NULL */
    int         leave;                           /* RTS behind it */
};

void mb5_machine_free(struct mb5_machine *m);

/* Appends the code of all pieces together: labels of one are known in the
 * others. cpu: 0 68000, 20, 30, 40, 60; fpu: its commands are allowed.
 * 0: error, see line and message. */
int mb5_assemble(struct mb5_machine *m, const struct mb5_asm_text *text, int texts,
                 int cpu, int fpu);

/* Appends an object file, or from a library what is missing so far.
 * 0: error, see message. */
int mb5_object(struct mb5_machine *m, const unsigned char *data, long size);

/* -1: there is no such name. */
int mb5_symbol_find(const struct mb5_machine *m, const char *name);
/* Makes it if it is missing; -1 without memory. */
int mb5_symbol_make(struct mb5_machine *m, const char *name);
int mb5_machine_zeros(struct mb5_machine *m, long size);     /* long-aligned; 0: no memory */
int mb5_machine_ref(struct mb5_machine *m, long at, int symbol, long add, int kind, int line);

/* Puts in all names. 0: one is missing or too far away. */
int mb5_link(struct mb5_machine *m);

#endif
