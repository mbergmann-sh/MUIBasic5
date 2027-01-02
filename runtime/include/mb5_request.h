/*
 * MUIBasic5 - MSGBOX, INPUTBOX$ and FILEBOX$ of ACE.
 * runtime/amiga/request.c opens requesters, runtime/posix/request.c asks in the
 * terminal, for tests.
 */
#ifndef MB5_REQUEST_H
#define MB5_REQUEST_H

#include "mb5_vm.h"

/* Arguments as in BASIC. MSGBOX gives -1 or 0 in arg[0].n, the others a text in
 * arg[0].s with its length, good until the next call. SAYSAVE is like FILEBOX$, but
 * asks for a file to write. Returns an error number. */
int req_command(int keyword, struct mb5_arg *arg, int count);

#endif
