/*
 * MUIBasic5 - windows and screens of a BASIC program.
 * runtime/amiga/screen.c for AmigaOS, runtime/posix/screen.c has none.
 */
#ifndef MB5_SCREEN_H
#define MB5_SCREEN_H

#include "mb5_vm.h"

/* Title of the first window; to be set before the program starts. */
extern const char *scr_title;

/* See struct mb5_host. */
int  scr_graphic(int keyword, int form, struct mb5_arg *arg, int count);

/* True if PRINT and INPUT work in a window. The functions below are only for
 * that case, except scr_poll() and scr_close(). */
int  scr_active(void);
void scr_write(const char *s, long length);
int  scr_key(int wait);
long scr_read_line(char *buffer, long size);
/* Somebody else has drawn into the windows. */
void scr_changed(void);
/* CLS, LOCATE, COLOR, BEEP, CSRLIN, POS */
int  scr_console(int keyword, const long *arg, int count);

/* Looks after the windows and the timer: bits MB5_ON_... */
int  scr_poll(void);
/* Does scr_poll() take Ctrl-E away? */
int  scr_listens(void);

/* See event() in struct mb5_host. */
void scr_event(int keyword, double seconds);
/* SLEEP without a window: waits for the timer if that runs. */
void scr_sleep(void);

/* On the Amiga only, for request.c: intuition.library and the others are open; the
 * output window or NULL; waits for one of these signals and looks after the windows
 * meanwhile, 0 is Ctrl-C. */
struct Window;
int  scr_ready(void);
struct Window *scr_window(void);
unsigned long scr_wait(unsigned long signals);

/* Closes all. With wait it waits for a key or the close gadget first. */
void scr_close(int wait);

#endif
