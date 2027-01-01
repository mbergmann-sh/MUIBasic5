/*
 * MUIBasic5 - main program of every compiled program.
 *
 * The compiler (cli/src/exe.c) adds the program as the last hunk to a file
 * that holds this, the routines of the interpreter and the C library.
 */
#include <dos/dosextens.h>
#include <exec/tasks.h>
#include <proto/exec.h>
#include <stddef.h>
#include <stdio.h>
#include "mb5_68k.h"
#include "mb5_host.h"
#include "mb5_native.h"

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

/* Another program cannot be loaded: that needs the compiler. */
static int no_program(const char *name)
{
    FILE *f = name ? fopen(name, "rb") : NULL;

    if (f)
        fclose(f);
    return name && !f ? 53 : 73;
}

int main(int argc, char **argv)
{
    struct mb5_host host = host_stdio;
    struct mb5_program program;
    const struct mb5_chain *chain;
    const unsigned char *native;
    enum mb5_vm_status status;
    struct mb5_vm *vm;
    int result;

    host.save = cannot_save;
    host_init();
    vm = mb5_vm_new(&host);
    if (!vm || !mb5_image_open(&program, &native, last_hunk()) ||
        mb5_vm_load(vm, &program)) {
        fputs("The program is damaged or there is not enough memory.\n", stderr);
        return 20;
    }
    mb5_vm_native(vm, native, (const unsigned char *)
                  &FindTask(NULL)->tc_SigRecvd + 2);
    for (;;) {
        status = mb5_vm_run(vm);
        chain = mb5_vm_chain(vm);
        if (status == MB5_VM_CHAIN && !chain->name)
            mb5_vm_raise(vm, mb5_vm_load(vm, &program));
        else if (status == MB5_VM_CHAIN || status == MB5_VM_PROGRAM)
            mb5_vm_raise(vm, no_program(chain->name));
        else
            break;
    }
    result = host_ended(vm, status, argc ? argv[0] : "");
    mb5_vm_free(vm);
    fflush(stdout);
    host_done();
    return result;
}
