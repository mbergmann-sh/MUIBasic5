/*
 * MUIBasic5 - command line tool: the side of the program in debugging.
 * What is said to the debugger stands in mb5_debug.h.
 */
#ifndef MB5_CLI_DEBUG_H
#define MB5_CLI_DEBUG_H

#include "mb5_vm.h"

/* Returns 0 if there is no debugger. */
int  debug_open(const char *where);
/* name points to the name of the program, also after CHAIN */
void debug_start(struct mb5_vm *vm, char *const *name);
void debug_close(void);

/* The way to the debugger, channel.c. channel_ask() returns NULL if nobody
 * answers any more. */
int         channel_open(const char *where);
const char *channel_ask(const char *question);
int         channel_pause(void);
void        channel_wait(void);          /* so that TRON can be seen */
void        channel_close(void);

#endif
