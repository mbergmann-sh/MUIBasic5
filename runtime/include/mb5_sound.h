/*
 * MUIBasic5 - SOUND and WAVE. What to play is found out in
 * runtime/src/mb5_sound.c; runtime/amiga/sound.c plays it.
 */
#ifndef MB5_SOUND_H
#define MB5_SOUND_H

#include "mb5_vm.h"

/* A wave of AmigaBASIC has 256 values. High tones need shorter ones, so there
 * are copies with 128, 64 ... 2 values behind it. */
enum { MB5_WAVE = 256, MB5_WAVES = 510 };

struct mb5_tone {
    int  voice;             /* 0 to 3 */
    int  volume;            /* 0 to 64 */
    long from, length;      /* part of the wave, in bytes */
    long period;            /* ticks of the clock per value */
    long cycles;            /* may be more than 65535; 0: nothing to hear */
};

/* SOUND with these arguments. The clock counts per second. own is the length of a
 * wave that has no copies (ACE), or 0. Returns an error number. */
int  mb5_tone(struct mb5_tone *t, const struct mb5_arg *a, int form, long clock, long own);

/* SIN, or 256 numbers of an INTEGER array. */
void mb5_wave(signed char *to, const short *from);

/* Arguments of WAVE: an error number. */
int  mb5_wave_error(const struct mb5_arg *a, int form, int count);

/* Like graphic() in struct mb5_host, for both words. */
int  snd_play(int keyword, int form, struct mb5_arg *a, int count);
/* So many tones of a voice may wait; 0: as many as in AmigaBASIC. */
void snd_limit(int tones);
/* Gives the voices back, waves stay. */
void snd_quiet(int wait);
/* Silence; with wait after the last tone or Ctrl-C. */
void snd_close(int wait);

#endif
