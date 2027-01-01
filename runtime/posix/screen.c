/*
 * MUIBasic5 - no windows on a PC.
 */
#include <stddef.h>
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
int  scr_poll(void) { return 0; }
void scr_close(int wait) { (void)wait; }

int scr_console(int keyword, const long *arg, int count)
{
    (void)keyword;
    (void)arg;
    (void)count;
    return 0;
}
