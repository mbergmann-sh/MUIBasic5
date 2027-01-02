/*
 * MUIBasic5 - runtime: screen, files and clock for the interpreter.
 */
#ifndef MB5_HOST_H
#define MB5_HOST_H

#include "mb5_vm.h"

extern const struct mb5_host host_stdio;
/* Command line of the BASIC program, for ARG$. */
extern char **host_args;
extern int host_arg_count;

/* True if the user has pressed Ctrl-C since the last call. */
int  host_break(void);
void host_init(void);
void host_done(void);

/* Prints why the program has stopped. Returns an exit code. */
int host_ended(const struct mb5_vm *vm, enum mb5_vm_status status,
               const char *name);

/* Another file than the printer of the system for LPRINT and LLIST. */
extern const char *host_printer;

#endif
