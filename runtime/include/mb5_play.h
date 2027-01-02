/*
 * MUIBasic5 - the music of PLAY as in QBasic, without the sound itself.
 */
#ifndef MB5_PLAY_H
#define MB5_PLAY_H

struct mb5_music {
    int octave, length, tempo;
    int part;                   /* eighths of a note that are heard: MN 7, ML 8, MS 6 */
    int background;             /* MB */
};

/* A tone, or a pause with hertz 0. Returns 0 to go on. */
typedef int (*mb5_tone_out)(void *ctx, double hertz, double seconds);

void mb5_music_start(struct mb5_music *m);
/* Returns an error number, or what out() has returned. */
int  mb5_play(struct mb5_music *m, const char *s, long length, mb5_tone_out out, void *ctx);

#endif
