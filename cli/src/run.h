/*
 * MUIBasic5 - command line tool: running programs.
 */
#ifndef MB5_RUN_H
#define MB5_RUN_H

#include "mb5_68k.h"
#include "mb5_parse.h"

struct source {
    char *s;
    long  length;
};

/* Reads a program as text, tokenised or not. Returns an exit code; the text
 * has to be freed. Messages go to stderr. */
int source_load(struct source *to, const char *name);

/* dialect 0: from the name of the file */
int source_dialect(const char *name, int dialect);

/* ctx is a struct where, see pre.h. */
void report_error(void *ctx, const struct mb5_error *e);

int run_program(const char *name, int dialect);
int run_code(const char *name, int dialect);       /* prints the code */
/* Writes the program to; the runtime is in directory. */
int run_compile(const char *name, int dialect, const struct mb5_target *target,
                const char *directory, const char *to);
int run_direct(const char *name, int dialect);     /* name may be NULL */

#endif
