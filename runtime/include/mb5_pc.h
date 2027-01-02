/*
 * MUIBasic5 - the screen of a PC, for programs that come from QBasic: text in
 * cells with 16 colours, the characters of code page 437, keys with two codes.
 * SCREEN with one to four numbers (only in the dialect MB5) switches it on.
 *
 * runtime/src/mb5_pc.c has all that needs no AmigaOS. The dev_ functions are in
 * runtime/amiga/screen.c and runtime/posix/screen.c.
 */
#ifndef MB5_PC_H
#define MB5_PC_H

#include "mb5_vm.h"

struct pc_mode {
    int mode;                   /* number for SCREEN */
    int width, height;          /* in dots; text: 8 for each line */
    int depth;                  /* so many bits for the colour */
    int columns, rows;
};

/* True after the first SCREEN. The functions below are for that case only,
 * except pc_screen() and pc_close(). */
int  pc_active(void);

/* SCREEN mode. Returns an error number, and the columns in a[0].n. */
int  pc_screen(struct mb5_arg *a);
/* See struct mb5_host; also WIDTH columns, lines. */
int  pc_console(int keyword, const long *arg, int count);
void pc_write(const char *s, long length);
int  pc_key(int wait);
long pc_read_line(char *buffer, long size);
/* SCREEN(line, column [, colour]) */
int  pc_cell(struct mb5_arg *a, int count);
/* SOUND waits until the tone before it is over. */
int  pc_sound(int form, struct mb5_arg *a, int count);
/* PLAY, also without this screen. */
int  pc_play(const char *s, long length);
/* TIMER: waits if a program asks for it all the time. */
void pc_hurry(double time);
/* SLEEP FOR, also without this screen. */
int  pc_sleep(double seconds);
/* Graphics on this screen, see mb5_pcdraw.h. Returns an error number, or -1 if
 * the keyword is not for it. */
int  pc_graphic(int keyword, int form, struct mb5_arg *a, int count);
const struct pc_mode *pc_now(void);
/* Waits for a key at the end of the program. */
void pc_end(void);
void pc_close(void);

/* The 256 characters, 8 lines each; those of latin-1 are there already, at
 * their place in latin-1. */
void pc_glyphs(unsigned char to[256][8], unsigned char latin[256][8]);

/* ---- what the computer has to do */

/* Opens a screen, or the same again with other lines. 0: there is none, the
 * text is printed at the end. */
int  dev_open(const struct pc_mode *m);
void dev_close(void);
/* count characters of one colour. */
void dev_text(int column, int row, const unsigned char *s, int count, int front, int back);
/* Lines from to to-1 go up by one, the last one becomes empty. */
void dev_scroll(int from, int to, int back);
void dev_clear(int back);
/* Turns the cursor on or off at this cell. */
void dev_cursor(int column, int row);
/* A character of latin-1, or 256 + code for special keys, or -1. */
int  dev_key(int wait);
void dev_beep(void);
/* Until the clock has moved on, or Ctrl-C: then 0. */
int  dev_wait(double seconds);

#endif
