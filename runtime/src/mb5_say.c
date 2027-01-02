/*
 * MUIBasic5 - the nine numbers of SAY, with the limits of the AmigaBASIC manual. The
 * original (say1.bas) takes 39 words per minute and 3 for control, too.
 */
#include <string.h>
#include "mb5_say.h"

int mb5_speech(struct mb5_speech *s, const struct mb5_arg *mode)
{
    static const struct { short least, most, usual; } limit[9] = {
        {65, 320, 110}, {0, 1, 0}, {40, 400, 150}, {0, 1, 0}, {5000, 28000, 22200},
        {0, 64, 64}, {0, 11, 10}, {0, 1, 0}, {0, 2, 0}
    };
    /* 0 and 3 are on the left, 1 and 2 on the right */
    static const unsigned char channel[12][4] = {
        {1}, {2}, {4}, {8}, {3}, {5}, {10}, {12}, {1, 8}, {2, 4}, {3, 5, 10, 12}, {1, 2, 4, 8}
    };
    short v[9];
    int i;

    for (i = 0; i < 9; i++)
        v[i] = limit[i].usual;
    if (mode->type) {
        if (mode->type != 'm' || mode->element != '%')
            return 13;
        if (mode->n < (long)sizeof v)
            return 5;
        memcpy(v, mode->p, sizeof v);
    }
    if (v[2] >= 0 && v[2] < 40)
        v[2] = 40;
    if (v[8] > 2)
        v[8] = 2;
    for (i = 0; i < 9; i++)
        if (v[i] < limit[i].least || v[i] > limit[i].most)
            return 5;
    s->pitch = (unsigned short)v[0];
    s->mode = (unsigned short)v[1];
    s->rate = (unsigned short)v[2];
    s->sex = (unsigned short)v[3];
    s->frequency = (unsigned short)v[4];
    s->volume = (unsigned short)v[5];
    memcpy(s->channel, channel[v[6]], 4);
    for (s->channels = 1; s->channels < 4 && s->channel[s->channels]; s->channels++)
        ;
    s->alongside = v[7];
    s->control = v[8];
    return 0;
}
