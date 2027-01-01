/*
 * MUIBasic5 - compiler: 68k code from intermediate code.
 */
#ifndef MB5_68K_H
#define MB5_68K_H

#include "mb5_code.h"

enum mb5_cpu { MB5_68000, MB5_68020, MB5_68030, MB5_68040, MB5_68060 };

struct mb5_target {
    enum mb5_cpu cpu;
    int          fpu;
    int          level;       /* of optimisation, 0 to 2 */
};

/* A compiled program: one block of data, big-endian, that runs wherever it is
 * loaded. mb5_image_open() is the other end of it. */
struct mb5_image {
    unsigned char *data;
    long           size;      /* a multiple of 4 */
    long           room;
    int            failed;    /* no memory */
};

/* Returns 0 without memory. Free data in any case. */
int mb5_compile(const struct mb5_program *program,
                const struct mb5_target *target, struct mb5_image *image);

/* Makes the tables of a compiled program; the data has to stay. Only for
 * big-endian computers. Returns 0 if it is none or without memory. */
int mb5_image_open(struct mb5_program *program, const unsigned char **native,
                   const unsigned char *data);
/* Frees what mb5_image_open() has made, but not the data. */
void mb5_image_close(struct mb5_program *program);

/* Is this a compiled program for this runtime and processor (1: 68020 or
 * better)? */
int mb5_image_check(const unsigned char *data, long size, int cpu);

/* Operands of an operation at code. */
int mb5_operands(const int32_t *code);

#endif
