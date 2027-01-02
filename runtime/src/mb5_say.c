/*
 * MUIBasic5 - the nine numbers of SAY, with the limits of the AmigaBASIC manual. The
 * original (say1.bas) takes 39 words per minute and 3 for control, too.
 */
#include <ctype.h>
#include <errno.h>
#include <stdio.h>
#include <stdlib.h>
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

static void number(unsigned char *at, unsigned long n, int bytes, int big)
{
    int i;

    for (i = 0; i < bytes; i++)
        at[big ? bytes - 1 - i : i] = (unsigned char)(n >> 8 * i);
}

static int write_file(const char *name, const unsigned char *head, size_t length,
                      const signed char *samples, long count, int sign)
{
    FILE *f = fopen(name, "wb");
    unsigned char part[512];
    long i, n;
    int good;

    if (!f)
        return 1;
    good = fwrite(head, 1, length, f) == length;
    for (i = 0; good && i < count; i += n) {
        for (n = 0; n < (long)sizeof part && i + n < count; n++)
            part[n] = (unsigned char)(samples[i + n] ^ sign);
        good = fwrite(part, 1, (size_t)n, f) == (size_t)n;
    }
    if (good && count & 1)                       /* both formats have even lengths */
        good = putc(0, f) != EOF;
    return fclose(f) || !good;
}

static int ends(const char *name, size_t length, const char *end)
{
    size_t n = strlen(end), i;

    if (length <= n)
        return 0;
    for (i = 0; i < n; i++)
        if (tolower((unsigned char)name[length - n + i]) != end[i])
            return 0;
    return 1;
}

int mb5_speech_files(const char *name, const signed char *samples, long count, long rate)
{
    unsigned char svx[48] = "FORM....8SVXVHDR", wav[44] = "RIFF....WAVEfmt ";
    size_t length = strlen(name);
    char *path;
    int error;

    length -= ends(name, length, ".8svx") ? 5 : ends(name, length, ".wav") ? 4 : 0;
    path = malloc(length + 6);
    if (!path) {
        errno = ENOMEM;
        return 1;
    }
    memcpy(path, name, length);

    number(svx + 4, (unsigned long)(sizeof svx - 8 + count + (count & 1)), 4, 1);
    number(svx + 16, 20, 4, 1);
    number(svx + 20, (unsigned long)count, 4, 1);          /* once, no part to repeat */
    number(svx + 32, (unsigned long)rate, 2, 1);
    svx[34] = 1;                                           /* octaves */
    number(svx + 36, 0x10000, 4, 1);                       /* full volume */
    memcpy(svx + 40, "BODY", 4);
    number(svx + 44, (unsigned long)count, 4, 1);
    strcpy(path + length, ".8svx");
    error = write_file(path, svx, sizeof svx, samples, count, 0);

    number(wav + 4, (unsigned long)(sizeof wav - 8 + count + (count & 1)), 4, 0);
    number(wav + 16, 16, 4, 0);
    number(wav + 20, 1, 2, 0);                             /* PCM */
    number(wav + 22, 1, 2, 0);
    number(wav + 24, (unsigned long)rate, 4, 0);
    number(wav + 28, (unsigned long)rate, 4, 0);
    number(wav + 32, 1, 2, 0);
    number(wav + 34, 8, 2, 0);
    memcpy(wav + 36, "data", 4);
    number(wav + 40, (unsigned long)count, 4, 0);
    strcpy(path + length, ".wav");
    if (!error)                                            /* WAV has 8 bits without sign */
        error = write_file(path, wav, sizeof wav, samples, count, 0x80);
    free(path);
    return error;
}
