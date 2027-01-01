/*
 * MUIBasic5 - no windows on a PC.
 */
#include <stddef.h>
#include <time.h>
#include "mb5_screen.h"

const char *scr_title;

int scr_graphic(int keyword, int form, struct mb5_arg *arg, int count)
{
    (void)keyword;
    (void)form;
    (void)arg;
    (void)count;
    return -1;
}

int  scr_active(void) { return 0; }
void scr_write(const char *s, long length) { (void)s; (void)length; }
int  scr_key(int wait) { (void)wait; return -1; }
long scr_read_line(char *buffer, long size) { (void)buffer; (void)size; return -1; }

/* ------------------------------------------------------------- timer --- */

static double every, next;
static int again;

static double now(void)
{
    struct timespec t;

    clock_gettime(CLOCK_MONOTONIC, &t);
    return t.tv_sec + t.tv_nsec / 1e9;
}

int scr_poll(void)
{
    double t;

    again = 0;
    if (every <= 0 || (t = now()) < next)
        return 0;
    next = next + every > t ? next + every : t + every;
    return MB5_ON_TIMER;
}

void scr_event(int keyword, double seconds)
{
    if (!keyword) {
        again = 1;
        return;
    }
    every = seconds;
    next = now() + seconds;
}

void scr_sleep(void)
{
    struct timespec t = {0, 10000000};

    while (every > 0 && !again && now() < next)
        nanosleep(&t, NULL);
}

void scr_close(int wait) { (void)wait; }

int scr_console(int keyword, const long *arg, int count)
{
    (void)keyword;
    (void)arg;
    (void)count;
    return 0;
}
