/*
 * MUIBasic5 - SOUND and WAVE: which part of a wave to play, how fast, how long.
 * Limits and errors as measured with sound.bas in the original.
 */
#include <math.h>
#include "mb5_code.h"
#include "mb5_sound.h"

/* Paula cannot fetch values faster. */
#define FASTEST 124
#define SECOND  18.2                    /* of the duration */

int mb5_tone(struct mb5_tone *t, const struct mb5_arg *a, int form, long clock, long own)
{
    int ace = MB5_WORD(form) == MB5_PERIOD;
    double seconds, values;
    long loud = ace ? 64 : 255;

    if (a[1].d < 0 || a[1].d > (ace ? 999 : 77) ||
        (ace ? a[0].n < FASTEST : a[0].d < 0) ||
        (a[2].type && (a[2].n < 0 || a[2].n > loud)) ||
        (a[3].type && (a[3].n < 0 || a[3].n > 3)))
        return 5;
    seconds = a[1].d / SECOND;
    t->voice = a[3].type ? (int)a[3].n : 0;
    t->volume = a[2].type ? (int)((a[2].n * 64 + loud / 2) / loud) : ace ? 64 : 32;
    t->from = 0;
    t->cycles = 0;
    if (ace) {
        t->period = a[0].n;
        t->length = own ? own : 32;              /* its sine is that short */
        if (!own)
            t->from = 2 * MB5_WAVE - 2 * t->length;
    } else {
        if (a[0].d < 1)
            return 0;
        t->length = MB5_WAVE;
        while (t->length > 2 && clock / (a[0].d * t->length) < FASTEST)
            t->length /= 2;
        t->from = 2 * MB5_WAVE - 2 * t->length;
        t->period = (long)(clock / (a[0].d * t->length) + .5);
        if (t->period < FASTEST)
            t->period = FASTEST;
        while (t->period > 65535)                /* lower than 1 Hz */
            t->period = 65535;
    }
    values = seconds * clock / t->period;
    t->cycles = (long)(values / t->length + .5);
    if (!t->cycles && values >= 2) {             /* only the beginning */
        t->cycles = 1;
        t->length = (long)(values / 2) * 2;
    }
    return 0;
}

void mb5_wave(signed char *to, const short *from)
{
    int i, n;
    double d;

    for (i = 0; i < MB5_WAVE; i++) {
        if (from) {
            to[i] = (signed char)(from[i] < -128 ? -128 : from[i] > 127 ? 127 : from[i]);
        } else {
            d = 127 * sin(i * 6.283185307179586 / MB5_WAVE);
            to[i] = (signed char)(d < 0 ? d - .5 : d + .5);
        }
    }
    for (n = MB5_WAVE / 2; n > 1; n /= 2) {
        for (i = 0; i < n; i++)
            to[2 * n + i] = (signed char)((to[2 * i] + to[2 * i + 1]) / 2);
        to += 2 * n;
    }
}

int mb5_wave_error(const struct mb5_arg *a, int form, int count)
{
    if (a[0].n < 0 || a[0].n > 3)
        return 5;
    if (MB5_WORD(form) == MB5_K_SIN)
        return 0;
    if (count == 3 && a[2].type == 'n')          /* ACE: address and length */
        return a[1].n <= 0 || a[2].n < 2 || a[2].n > 131072 ? 5 : 0;
    if (a[1].type != 'm')
        return 5;
    return a[1].element != '%' ? 13 : a[1].n < 2 * MB5_WAVE ? 5 : 0;
}
