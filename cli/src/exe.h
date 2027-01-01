/*
 * MUIBasic5 - command line tool: writing programs for the Amiga.
 */
#ifndef MB5_EXE_H
#define MB5_EXE_H

#include "mb5_68k.h"

/* Runtime for this target, like "mb5rt.020"; NULL for a 68000 with FPU. */
const char *exe_runtime(const struct mb5_target *target);

/* The program is the runtime with the image as one more hunk. Returns an exit
 * code; messages go to stderr. */
int exe_write(const char *name, const char *runtime,
              const struct mb5_image *image);

#endif
