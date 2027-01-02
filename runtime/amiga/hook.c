/*
 * MUIBasic5 - SUB ... CALLBACK and SUB ... TASKPROC, see mb5_hook.h.
 */
#include <dos/dos.h>
#include <exec/execbase.h>
#include <exec/memory.h>
#include <proto/exec.h>
#include <string.h>
#include "mb5_hook.h"
#include "mb5_screen.h"
#include "mb5_sys.h"

#define WAKE   SIGBREAKF_CTRL_E
#define STACK  16384                            /* the one of the task may be small */

/* What the program gets the address of. */
struct entry {
    UWORD          code[18];
    struct entry  *next;
    struct mb5_vm *vm;
    long           pc;
};

struct thread {
    struct StackSwapStruct swap;                /* first, see _hook_task */
    struct thread         *next;
    struct Task           *task;
    struct mb5_vm         *vm;
    struct mb5_thread     *state;
    long                   pc;
    ULONG                  waits;               /* since this turn, or 0 */
};

static struct entry  *entries;
static struct thread  first;                    /* the program itself */
static struct thread *threads;                  /* the others */
static struct thread *owner;                    /* is in the program */
static struct thread *now;                      /* whose state is in struct mb5_vm */
static int   many;                              /* there was a TASKPROC */
static volatile int wanted;
static ULONG turn, since;

/* d0 is for the system, all other registers stay. */
long hook_callback(struct entry *e, long a0, long a2, long a1);
struct thread *hook_begin(struct entry *e);
void hook_run(struct thread *t);
void hook_task(void);
__asm(
"	.text\n"
"	.even\n"
"	.globl	_hook_task\n"
"_hook_task:\n"                                 /* struct entry * is on the stack */
"	jsr	_hook_begin\n"
"	move.l	d0,d2\n"
"	beq.s	1f\n"
"	move.l	d0,a0\n"
"	move.l	4.w,a6\n"
"	jsr	-732(a6)\n"                        /* StackSwap() */
"1:	move.l	d2,-(sp)\n"
"	jsr	_hook_run\n"
"2:	bra.s	2b\n"
);

/* ----------------------------------------------------- who is in there --- */

static struct thread *find_me(void)
{
    struct Task *task = FindTask(NULL);
    struct thread *t;

    if (task == first.task)
        return &first;
    Forbid();
    for (t = threads; t && t->task != task; t = t->next)
        ;
    Permit();
    return t;
}

static int in_list(const struct List *list, const struct Task *task)
{
    const struct Node *n;

    for (n = list->lh_Head; n->ln_Succ; n = n->ln_Succ)
        if (n == &task->tc_Node)
            return 1;
    return 0;
}

/* The program may have ended a task with RemTask(). */
static int alive(const struct thread *t)
{
    int found;

    if (t == &first || t->task == FindTask(NULL))
        return 1;
    Disable();
    found = in_list(&SysBase->TaskWait, t->task) || in_list(&SysBase->TaskReady, t->task);
    Enable();
    return found;
}

static void lock(struct thread *me)
{
    Forbid();
    me->waits = ++turn;
    while (owner && owner != me) {
        if (!alive(owner)) {
            owner = NULL;
            break;
        }
        wanted = 1;
        Signal(owner->task, WAKE);
        Wait(SIGF_SINGLE);                       /* others run while it waits */
    }
    owner = me;
    me->waits = 0;
    Permit();
}

static void take(struct thread *me)
{
    lock(me);
    if (now != me) {
        mb5_vm_switch(me->vm, now->state, me->state);
        now = me;
    }
    since = sys_frames();
}

static void give(void)
{
    struct thread *t;

    Forbid();
    owner = NULL;
    if (first.waits)
        Signal(first.task, SIGF_SINGLE);
    for (t = threads; t; t = t->next)
        if (t->waits && alive(t))
            Signal(t->task, SIGF_SINGLE);
    Permit();
}

/* The one that waits longest goes on, but not before this one had its time. */
void hook_yield(void)
{
    struct thread *me = owner, *t, *next;

    if (!many || !wanted)
        return;
    if (sys_frames() == since) {
        Signal(me->task, WAKE);                  /* ask again */
        return;
    }
    Forbid();
    if (me != &first || !scr_listens())
        SetSignal(0, WAKE);                      /* or scr_poll() does it */
    wanted = 0;
    next = first.waits ? &first : NULL;
    for (t = threads; t; t = t->next)
        if (t->waits && (!next || t->waits < next->waits) && alive(t))
            next = t;
    if (next) {
        owner = next;
        Signal(next->task, SIGF_SINGLE);
    }
    Permit();
    if (next)
        take(me);
}

int hook_asked(void) { return many && wanted; }

int hook_inside(void) { return many && FindTask(NULL) != first.task; }

void hook_release(void)
{
    if (many)
        give();
}

void hook_take(void)
{
    if (many)
        take(find_me());
}

int hook_out(const void *base, int offset, long a1)
{
    if (!many || (base == SysBase && offset != -318 && offset != -384 && offset != -456 &&
                  offset != -474 && offset != -564 && (offset != -288 || a1)))
        return 0;           /* not Wait, WaitPort, DoIO, WaitIO, ObtainSemaphore or the
                               end of this task: Forbid() has to hold */
    give();
    return 1;
}

void hook_in(int out)
{
    if (out)
        take(find_me());
}

/* ------------------------------------------------------------ CALLBACK --- */

long hook_callback(struct entry *e, long a0, long a2, long a1)
{
    struct thread *me = find_me();
    long arg[3], value;
    int out;

    if (!me)                                     /* a task that is not ours */
        return 0;
    arg[0] = a0;
    arg[1] = a2;
    arg[2] = a1;
    out = many && owner != me;
    if (out)
        take(me);
    value = mb5_vm_enter(e->vm, e->pc, arg);
    if (out)
        give();
    return value;
}

int hook_call(long address, const long *arg, int count)
{
    (void)address, (void)arg, (void)count;
    return 0;                                    /* it is real code */
}

/* ------------------------------------------------------------ TASKPROC --- */

/* Still on the stack of the task, with no more than Exec. */
struct thread *hook_begin(struct entry *e)
{
    struct thread *t = AllocVec(sizeof *t + STACK, MEMF_PUBLIC | MEMF_CLEAR);

    if (t) {
        t->swap.stk_Lower = t + 1;
        t->swap.stk_Upper = (ULONG)(t + 1) + STACK;
        t->swap.stk_Pointer = (APTR)((ULONG)(t + 1) + STACK);
        t->task = FindTask(NULL);
        t->vm = e->vm;
        t->pc = e->pc;
        Forbid();
        t->next = threads;
        threads = t;
        Permit();
    }
    return t;
}

void hook_run(struct thread *t)
{
    if (t) {
        lock(t);
        t->state = mb5_thread_new(t->vm, &host_task,
                                  (const unsigned char *)&t->task->tc_SigRecvd + 2);
        if (t->state) {
            take(t);
            mb5_vm_enter(t->vm, t->pc, NULL);
            mb5_vm_blame(t->vm, first.state);
        }
        give();
    }
    for (;;)
        Wait(0);                                 /* the program removes the task */
}

void *hook_entry(struct mb5_vm *vm, long pc, int task)
{
    static const UWORD call[] = {
        0x48E7, 0x7FFE,                          /* movem.l d1-d7/a0-a6,-(sp) */
        0x2F09, 0x2F0A, 0x2F08,                  /* move.l  a1,a2,a0,-(sp) */
        0x4879, 0, 0,                            /* pea     entry */
        0x4EB9, 0, 0,                            /* jsr     _hook_callback */
        0x4FEF, 16,                              /* lea     16(sp),sp */
        0x4CDF, 0x7FFE,                          /* movem.l (sp)+,d1-d7/a0-a6 */
        0x4E75
    };
    struct entry *e;
    int at = task ? 1 : 6;
    ULONG to = task ? (ULONG)hook_task : (ULONG)hook_callback;

    first.task = FindTask(NULL);
    first.vm = vm;
    if (task && !many) {
        first.state = mb5_thread_new(vm, &host_task, NULL);
        if (!first.state || SysBase->LibNode.lib_Version < 37) {
            if (first.state)
                mb5_thread_free(vm, first.state);
            first.state = NULL;
            return NULL;
        }
        owner = now = &first;
        since = sys_frames();
        many = 1;
    }
    e = AllocVec(sizeof *e, MEMF_PUBLIC | MEMF_CLEAR);
    if (!e)
        return NULL;
    if (task) {
        e->code[0] = 0x4879;                     /* pea */
        e->code[3] = 0x4EF9;                     /* jmp _hook_task */
    } else {
        memcpy(e->code, call, sizeof call);
    }
    e->code[at] = (UWORD)((ULONG)e >> 16);
    e->code[at + 1] = (UWORD)(ULONG)e;
    e->code[at + 3] = (UWORD)(to >> 16);
    e->code[at + 4] = (UWORD)to;
    e->vm = vm;
    e->pc = pc;
    e->next = entries;
    entries = e;
    if (SysBase->LibNode.lib_Version >= 37)
        CacheClearU();
    return e;
}

/* The program has the lock, so no task is in the middle of anything of ours. */
void hook_forget(struct mb5_vm *vm)
{
    struct thread *t;
    struct entry *e;

    Forbid();
    for (t = threads; t; t = t->next)
        if (alive(t))
            RemTask(t->task);
    Permit();
    while ((t = threads) != NULL) {
        threads = t->next;
        if (t->state)
            mb5_thread_free(vm, t->state);
        FreeVec(t);
    }
    if (first.state)
        mb5_thread_free(vm, first.state);
    first.state = NULL;
    owner = now = NULL;
    many = wanted = 0;
    while ((e = entries) != NULL) {
        entries = e->next;
        FreeVec(e);
    }
}
