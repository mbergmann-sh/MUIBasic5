/*
 * MUIBasic5 - main program of every compiled program.
 *
 * The compiler (cli/src/exe.c) adds the program as the last hunk to a file
 * that holds this, the routines of the interpreter and the C library.
 */
#include <dos/dosextens.h>
#include <dos/doshunks.h>
#include <exec/execbase.h>
#include <exec/tasks.h>
#include <proto/exec.h>
#include <stddef.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include "mb5_68k.h"
#include "mb5_host.h"
#include "mb5_native.h"
#include "mb5_screen.h"

unsigned long __stack = 65536;

extern const unsigned char mb5_first[];          /* start.s */

static int cannot_save(void *ctx, const char *name, int format)
{
    (void)ctx;
    (void)name;
    (void)format;
    return 73;
}

static const unsigned char *last_hunk(void)
{
    const ULONG *segment = (const ULONG *)(const void *)mb5_first - 1;

    while (*segment)
        segment = BADDR(*segment);
    return (const unsigned char *)(segment + 1);
}

/* The program in a file the compiler has written: its last hunk. The rest is
 * not needed, this program has the same. Returns an error number. */
static int read_program(const char *name, unsigned char **data)
{
    FILE *f = fopen(name, "rb");
    ULONG head[5], words = 0;
    int error = 73;

    *data = NULL;
    if (!f)
        return 53;
    if (fread(head, 4, 5, f) == 5 && head[0] == HUNK_HEADER && !head[1] &&
        head[2] && head[2] < 100 && !fseek(f, 16 + (long)head[2] * 4, SEEK_SET) &&
        fread(&words, 4, 1, f) == 1 && words && words < 0x1000000 &&
        !fseek(f, -(long)words * 4 - 12, SEEK_END) &&
        fread(head, 4, 2, f) == 2 && head[0] == HUNK_CODE && head[1] == words) {
        *data = malloc(words * 4);
        if (!*data)
            error = 7;
        else if (fread(*data, 4, words, f) != words)
            error = 57;
        else if (mb5_image_check(*data, (long)words * 4,
                                 (SysBase->AttnFlags & AFF_68020) != 0))
            error = 0;
    }
    fclose(f);
    if (error) {
        free(*data);
        *data = NULL;
    }
    return error;
}

/* LIST, MERGE and others need the text of the program. */
static int no_text(const char *name)
{
    FILE *f = name ? fopen(name, "rb") : NULL;

    if (f)
        fclose(f);
    return name && !f ? 53 : 73;
}

/* name as the program writes it; or without what follows the last point, so
 * that CHAIN "next.bas" finds the compiled program next. */
static int find_program(const char *name, unsigned char **data)
{
    int error = read_program(name, data), again;
    const char *point = strrchr(name, '.');
    char *copy;

    if ((error != 53 && error != 73) || !point || strpbrk(point, "/:"))
        return error;
    copy = malloc((size_t)(point - name) + 1);
    if (!copy)
        return 7;
    memcpy(copy, name, (size_t)(point - name));
    copy[point - name] = '\0';
    again = read_program(copy, data);
    free(copy);
    return again == 53 ? error : again;
}

/* What is running. */
struct loaded {
    struct mb5_program   program;
    const unsigned char *native;
    unsigned char       *data;       /* NULL for the program of this file */
};

static void unload(struct loaded *p)
{
    mb5_image_close(&p->program);
    free(p->data);
    free(p);
}

#ifdef MB5_VAMOS                 /* for tests: vamos has no signals in the task */
static const unsigned char *signals(void)
{
    static const unsigned char wake = 1 << MB5_WAKE_BIT;

    return &wake;
}
#else
static const unsigned char *signals(void)
{
    return (const unsigned char *)&FindTask(NULL)->tc_SigRecvd + 2;
}
#endif

static int start(struct mb5_vm *vm, struct loaded *p, const unsigned char *data)
{
    int error;

    if (!mb5_image_open(&p->program, &p->native, data)) {
        mb5_image_close(&p->program);
        return 7;
    }
    error = mb5_vm_load(vm, &p->program);
    if (error == 7)
        mb5_image_close(&p->program);
    else
        mb5_vm_native(vm, p->native, signals());
    return error;
}

/* CHAIN and RUN with a name: another compiled program. */
static int follow(struct mb5_vm *vm, struct loaded **now)
{
    const struct mb5_chain *chain = mb5_vm_chain(vm);
    struct loaded *next;
    int error;

    if (chain->merge)
        return no_text(chain->name);
    next = calloc(1, sizeof *next);      /* the interpreter keeps its address */
    if (!next)
        return 7;
    error = find_program(chain->name, &next->data);
    if (!error) {
        CacheClearU();
        error = start(vm, next, next->data);
        if (error != 7) {
            unload(*now);
            *now = next;
            return error;
        }
    }
    free(next->data);
    free(next);
    return error;
}

int main(int argc, char **argv)
{
    struct mb5_host host = host_stdio;
    const struct mb5_chain *chain;
    struct loaded *now;
    enum mb5_vm_status status;
    struct mb5_vm *vm;
    int result;

    host.save = cannot_save;
    host_init();
    host_args = argv;
    host_arg_count = argc;                       /* 0 from the Workbench */
    scr_title = argc && *argv[0] ? argv[0] : NULL;
    vm = mb5_vm_new(&host);
    now = calloc(1, sizeof *now);
    if (!vm || !now || start(vm, now, last_hunk())) {
        fputs("The program is damaged or there is not enough memory.\n", stderr);
        return 20;
    }
    for (;;) {
        status = mb5_vm_run(vm);
        chain = mb5_vm_chain(vm);
        if (status == MB5_VM_CHAIN && !chain->name)
            mb5_vm_raise(vm, mb5_vm_load(vm, &now->program));
        else if (status == MB5_VM_CHAIN)
            mb5_vm_raise(vm, follow(vm, &now));
        else if (status == MB5_VM_PROGRAM)
            mb5_vm_raise(vm, no_text(chain->name));
        else
            break;
    }
    result = host_ended(vm, status, argc ? argv[0] : "");
    mb5_vm_free(vm);
    unload(now);
    fflush(stdout);
    host_done();
    return result;
}
