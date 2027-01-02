/*
 * MUIBasic5 - graphics on the screen of a PC, see mb5_pc.h.
 *
 * runtime/src/mb5_pcdraw.c has all that needs no AmigaOS. The dev_ functions are
 * in runtime/amiga/screen.c and runtime/posix/screen.c.
 */
#ifndef MB5_PCDRAW_H
#define MB5_PCDRAW_H

#include "mb5_pc.h"

/* After a new screen: its colours, and the point where drawing begins. */
void pc_draw_start(const struct pc_mode *m);
/* PSET and so on. Returns an error number, or -1 if it is not for this file. */
int  pc_draw(int keyword, int form, struct mb5_arg *a, int count, int front);
/* CLS: clears the part of VIEW. 0: there is none. */
int  pc_draw_clear(void);
/* COLOR: it is for DRAW, too. */
void pc_draw_colour(void);
/* COLOR: what colour 0 looks like, and in SCREEN 1 the other three. */
int  pc_ground(long back, long palette);

/* ---- what the computer has to do; points may be outside */

void dev_plot(long x, long y, int colour);
void dev_line(long x1, long y1, long x2, long y2, int colour);
/* Filled; x1 <= x2 and y1 <= y2. */
void dev_box(long x1, long y1, long x2, long y2, int colour);
/* From inside the screen up to the border. 0: no memory, -1: not here. */
int  dev_paint(long x, long y, int colour, int border);
/* -1 outside. */
int  dev_point(long x, long y);
/* A piece of the screen, one byte for each dot; all of it is inside. action is
 * MB5_K_PSET, PRESET, AND, OR or XOR. 0: no memory. */
int  dev_get(long x, long y, long width, long height, unsigned char *to);
int  dev_put(long x, long y, long width, long height, const unsigned char *from,
             int action);
/* 0 to 255 each. */
void dev_colour(int number, int red, int green, int blue);

#endif
