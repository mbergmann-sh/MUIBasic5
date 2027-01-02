/*
 * MUIBasic5 - SOUND and WAVE on a PC: only the errors, nothing to hear.
 */
#include "mb5_code.h"
#include "mb5_sound.h"

int snd_play(int keyword, int form, struct mb5_arg *a, int count)
{
    struct mb5_tone t;

    if (keyword == MB5_K_WAVE)
        return mb5_wave_error(a, form, count);
    if (MB5_WORD(form) == MB5_K_WAIT || MB5_WORD(form) == MB5_K_RESUME)
        return 0;
    return mb5_tone(&t, a, form, 3546895, 0);
}

void snd_limit(int tones) { (void)tones; }
void snd_quiet(int wait) { (void)wait; }
void snd_close(int wait) { (void)wait; }
