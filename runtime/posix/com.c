/*
 * MUIBasic5 - COM1: on a PC: what is sent comes back, for tests.
 */
#include <string.h>
#include "mb5_com.h"

static char held[4096];
static long count;

void *com_open(const struct mb5_com *c)
{
    (void)c;
    count = 0;
    return held;
}

long com_lines(void *com) { (void)com; return 0; }
long com_waiting(void *com) { (void)com; return count; }

long com_read(void *com, char *to, long size)
{
    (void)com;
    size = size < count ? size : count;
    memcpy(to, held, (size_t)size);
    count -= size;
    memmove(held, held + size, (size_t)count);
    return size;
}

int com_write(void *com, const char *s, long length)
{
    (void)com;
    if (length > (long)sizeof held - count)
        return 0;
    memcpy(held + count, s, (size_t)length);
    count += length;
    return 1;
}

void com_close(void *com) { (void)com; }
