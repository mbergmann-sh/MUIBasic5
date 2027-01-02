/*
 * MUIBasic5 - LIBRARY and CALL: runtime/src/mb5_library.c finds the routines in
 * .bmap files, runtime/amiga/library.c opens libraries and jumps.
 */
#ifndef MB5_LIBRARY_H
#define MB5_LIBRARY_H

#include "mb5_vm.h"

enum { MB5_REGISTERS = 13 };            /* d0 to d7, a0 to a4 */

/* LIBRARY and LIBRARY CLOSE, see graphic() in struct mb5_host. */
int  lib_statement(int form, const struct mb5_arg *a, int count);
/* See outside() in struct mb5_host. */
int  lib_call(const char *name, int flags, long address, const long *arg, int count,
              long *result);
void lib_done(void);

/* Entry of a routine: its offset, and the registers behind it. NULL if there is
 * none. Names of BASIC words have an x in front (ACE: also _). */
const unsigned char *mb5_bmap_find(const unsigned char *map, long size, const char *name);

/* ---- the system, with a stub for the PC */
void *nat_open(const char *name);
void  nat_close(void *base);
void  nat_quiet(int on);                /* no requester for a missing disk */
void  nat_library(void *base, int offset, const long *reg, long *result);
void  nat_code(long address, const long *arg, int count);
int   nat_machine(void *ctx, struct mb5_jump *j);   /* see machine() in struct mb5_host */

#endif
