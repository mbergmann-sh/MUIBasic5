/*
 * MUIBasic5 - no windows on a PC, and in the runtime for tests with vamos.
 */
#include <stddef.h>
#include <stdio.h>
#include "mb5_pc.h"
#include "mb5_screen.h"
#include "mb5_sys.h"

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
    return sys_clock(NULL, NULL, NULL);          /* wrong at midnight */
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
    while (every > 0 && !again && now() < next)
        ;
}

void scr_close(int wait) { (void)wait; }

int scr_console(int keyword, const long *arg, int count)
{
    (void)keyword;
    (void)arg;
    (void)count;
    return 0;
}
void scr_changed(void) {}

/* ------------------------------------------- the screen of a PC: none --- */

int  dev_open(const struct pc_mode *m) { (void)m; return 0; }
void dev_close(void) {}
void dev_text(int column, int row, const unsigned char *s, int count, int front, int back)
{
    (void)column, (void)row, (void)s, (void)count, (void)front, (void)back;
}
void dev_scroll(int from, int to, int back) { (void)from, (void)to, (void)back; }
void dev_clear(int back) { (void)back; }
void dev_cursor(int column, int row) { (void)column, (void)row; }
void dev_beep(void) {}

int dev_key(int wait)
{
    int c = sys_key(wait);

    return c > -2 ? c : wait ? getchar() : -1;
}

int dev_wait(double seconds)
{
    double end = now() + seconds;

    while (now() < end)
        ;
    return 1;
}
