/*
 * MUIBasic5 - SAY and TRANSLATE$. runtime/src/mb5_say.c knows the arguments,
 * runtime/amiga/say.c has narrator.device and translator.library.
 */
#ifndef MB5_SAY_H
#define MB5_SAY_H

#include "mb5_vm.h"

struct mb5_speech {
    unsigned short pitch, mode, rate, sex, frequency, volume;
    unsigned char  channel[4];          /* bits of voices, to be tried in turn */
    int            channels;
    int            alongside;           /* the program goes on meanwhile */
    int            control;             /* if it still speaks: 0 wait, 1 stop it and
                                           say nothing, 2 stop it */
};

/* The INTEGER array of SAY, or nothing. Returns an error number. */
int  mb5_speech(struct mb5_speech *s, const struct mb5_arg *mode);

/* Like graphic() in struct mb5_host. SAY: text and array. SAY(n): one number.
 * TRANSLATE$: the text; the result comes as a[1].s and a[1].n and has to be used
 * before the next call. */
int  say_command(int keyword, struct mb5_arg *a, int count);
/* Says it to nobody and keeps the samples, 8 bits with sign. *samples is for free(),
 * NULL with error 0 after Ctrl-C. */
int  say_record(const struct mb5_arg *text, const struct mb5_speech *s,
                signed char **samples, long *count, long *rate);
/* FILE.8svx and FILE.wav; one of these endings at the end of the name goes away.
 * 0 if all is well, otherwise errno tells more. */
int  mb5_speech_files(const char *name, const signed char *samples, long count, long rate);
/* Behind the text of error 5: what is missing for SAY, or "". */
const char *say_hint(void);
/* With wait after the last word or Ctrl-C. */
void say_close(int wait);

#endif
