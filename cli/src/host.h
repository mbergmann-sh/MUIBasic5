/*
 * MUIBasic5 - command line tool: screen, files and clock for the interpreter.
 */
#ifndef MB5_HOST_H
#define MB5_HOST_H

#include "mb5_vm.h"

extern const struct mb5_host host_stdio;

/* True if the user has pressed Ctrl-C since the last call. */
int  host_break(void);
void host_init(void);

#endif
