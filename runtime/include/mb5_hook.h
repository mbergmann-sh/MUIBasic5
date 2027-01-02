/*
 * MUIBasic5 - code the system can call: SUB ... CALLBACK for hooks and SUB ... TASKPROC
 * for tasks. runtime/amiga/hook.c; in runtime/posix/hook.c CALL can start a CALLBACK.
 *
 * All tasks share one struct mb5_vm, so only one of them is in there at a time. Who
 * wants to go on sets a flag and sends Ctrl-E, as windows and timers do; the other one
 * then lets go in hook_yield(). In libraries and in SLEEP nobody has it.
 */
#ifndef MB5_HOOK_H
#define MB5_HOOK_H

#include "mb5_vm.h"

extern const struct mb5_host host_task;         /* mb5_host.c: what a task may use */

void *hook_entry(struct mb5_vm *vm, long pc, int task);
void  hook_forget(struct mb5_vm *vm);           /* ends the tasks that are still there */
void  hook_yield(void);
int   hook_asked(void);                         /* does another task wait for its turn? */
int   hook_inside(void);                        /* is this another task? */
void  hook_release(void);
void  hook_take(void);
/* Before and after an entry of a library: a few of Exec may not let go. */
int   hook_out(const void *base, int offset, long a1);
void  hook_in(int out);
/* CALL with an address; 0: not one of hook_entry() */
int   hook_call(long address, const long *arg, int count);

#endif
