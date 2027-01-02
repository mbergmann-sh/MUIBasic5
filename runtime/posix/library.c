/*
 * MUIBasic5 - LIBRARY and CALL on a PC: every library is there. A routine gives
 * back a number made of its registers, for tests.
 */
#include "mb5_hook.h"
#include "mb5_library.h"

static int base;

void *nat_open(const char *name) { return name[0] == '-' ? 0 : &base; }
void nat_close(void *b) { (void)b; }
void nat_quiet(int on) { (void)on; }

void nat_library(void *b, int offset, const long *reg, long *result)
{
    int i;

    (void)b;
    result[0] = offset;
    for (i = 0; i < MB5_REGISTERS; i++)
        result[0] += (i + 1) * reg[i];
}

/* No processor for it here: the program can only use its data. */
int nat_machine(void *ctx, struct mb5_jump *j)
{
    (void)ctx;
    return j->kind == MB5_J_CALL || j->kind == MB5_J_BELOW ? 73 : 0;
}

void nat_code(long address, const long *arg, int count)
{
    hook_call(address, arg, count);
}
