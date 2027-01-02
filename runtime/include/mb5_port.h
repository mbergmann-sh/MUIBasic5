/*
 * MUIBasic5 - MESSAGE and SERIAL of ACE. runtime/src/mb5_port.c has the channels,
 * mb5_com.h the serial port; messages are in runtime/amiga/message.c, and in
 * runtime/posix/message.c inside of one program.
 */
#ifndef MB5_PORT_H
#define MB5_PORT_H

#include "mb5_vm.h"

/* keyword MESSAGE or SERIAL, word OPEN, READ and so on; -1: SERIAL(channel, n).
 * READ: the text comes as a[2].s and a[2].n and has to be used before the next call.
 * Returns an error number. */
int  port_command(int keyword, int word, struct mb5_arg *a);
void port_close(void);                          /* all of them */

/* One channel. NULL: a port with this name is there already, or for writing: is not
 * there. */
void *msg_open(const char *name, int reads);
/* The next message, or NULL. It is there until the next call for this channel. */
const char *msg_read(void *channel, long *length);
int  msg_write(void *channel, const char *text, long length);   /* 0: port has gone */
/* reads: for a message. Otherwise until all messages were read. 0 after Ctrl-C. */
int  msg_wait(void *channel);
void msg_clear(void *channel);
void msg_close(void *channel);

#endif
