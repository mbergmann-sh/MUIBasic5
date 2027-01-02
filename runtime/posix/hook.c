/*
 * MUIBasic5 - CALLBACK on a PC: CALL address(a, b, c) stands for the system. A task
 * gets an address, but nothing can start it.
 */
#include <stdlib.h>
#include "mb5_hook.h"

#define ENTRIES 100
#define FIRST   0x7E000000

static struct { struct mb5_vm *vm; long pc; int task; } entry[ENTRIES];
static int entries;

void *hook_entry(struct mb5_vm *vm, long pc, int task)
{
    if (entries == ENTRIES)
        return NULL;
    entry[entries].vm = vm;
    entry[entries].pc = pc;
    entry[entries].task = task;
    return (void *)(uintptr_t)(FIRST + 4 * entries++);
}

int hook_call(long address, const long *arg, int count)
{
    long a[3] = {0}, i = (address - FIRST) / 4;
    int k;

    if (address < FIRST || i >= entries || entry[i].task)
        return 0;
    for (k = 0; k < 3 && k < count; k++)
        a[k] = arg[k];
    mb5_vm_enter(entry[i].vm, entry[i].pc, a);
    return 1;
}

void hook_forget(struct mb5_vm *vm) { (void)vm; entries = 0; }
void hook_yield(void) {}
int  hook_asked(void) { return 0; }
int  hook_inside(void) { return 0; }
void hook_release(void) {}
void hook_take(void) {}
int  hook_out(const void *base, int offset, long a1)
{
    (void)base, (void)offset, (void)a1;
    return 0;
}
void hook_in(int out) { (void)out; }
