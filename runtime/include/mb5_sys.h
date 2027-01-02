/*
 * MUIBasic5 - what the C library cannot do: keys, directories, free memory.
 * runtime/amiga is for AmigaOS, runtime/posix for the tests on a PC.
 */
#ifndef MB5_SYS_H
#define MB5_SYS_H

#include <stdio.h>

/* To be called first. */
void sys_start(void);

/* True if Ctrl-C has been pressed since the last call. */
int  sys_break(void);

/* A key from the terminal, or -1. Without wait it returns at once. -2: the
 * input is no terminal. The terminal stays in raw mode until sys_cooked(). */
int  sys_key(int wait);
void sys_cooked(void);

/* Calls show for every file of a directory, or for the file itself; path ""
 * is the current directory. Returns 0 if there is no such file. */
int  sys_files(const char *path, void (*show)(const char *name, int directory));

/* Free memory as FRE wants it: which -1 all, -2 stack, otherwise for data. */
long sys_memory(long which);

/* Counts the pictures on the screen. */
unsigned long sys_frames(void);

/* CHIPSET: 0 OCS, 1 ECS, 2 AGA */
int  sys_chipset(void);
/* POTX(1), or POTY(1) with y: 0 to 255 */
int  sys_pot(int y);
/* Gives back what these two have opened. */
void sys_done(void);

/* ALLOC: kind 0 chip, 1 fast, 2 public, 3 to 5 the same with zeros, 6 any, 7 any
 * with zeros. */
void *sys_allocate(long size, int kind);
void sys_release(void *memory);

/* Seconds since midnight; the date if year is not NULL. */
double sys_clock(int *year, int *month, int *day);

/* Is there such an assign or volume (name without colon)? Asks nobody for it. */
int  sys_assign(const char *name);

/* The BPTR dos.library knows this open file by, 0 if there is none. On a PC only
 * a number that is not 0. */
long sys_handle(FILE *file);

/* File name of the printer, or NULL. */
extern const char *const sys_printer;

#endif
