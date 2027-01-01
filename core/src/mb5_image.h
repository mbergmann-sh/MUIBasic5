/* MUIBasic5 - writing the tables of a compiled program, see mb5_image.c. */
#ifndef MB5_IMAGE_H
#define MB5_IMAGE_H

#include "mb5_68k.h"

void mb5_image_bytes(struct mb5_image *m, const void *s, long length);
void mb5_image_long(struct mb5_image *m, long n);

/* Header, tables and intermediate code. cpu is 1 if the 68k code needs a 68020
 * or better. Returns the place of the code. */
long mb5_image_start(struct mb5_image *m, const struct mb5_program *p, int cpu);
/* The operation at pc has 68k code, place counts from its start. */
void mb5_image_place(struct mb5_image *m, long code, long pc, long place);
/* native: where the 68k code starts. */
void mb5_image_end(struct mb5_image *m, long native);

#endif
