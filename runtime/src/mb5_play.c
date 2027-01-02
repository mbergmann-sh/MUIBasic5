/*
 * MUIBasic5 - the music of PLAY as in QBasic.
 *
 * Commands and defaults as books on QBasic describe them. Not compared with a PC:
 * which A has 440 Hz (here the one of octave 2), and that a number that is too
 * high or an unknown letter is error 5.
 */
#include <math.h>
#include "mb5_play.h"

void mb5_music_start(struct mb5_music *m)
{
    m->octave = 4;
    m->length = 4;
    m->tempo = 120;
    m->part = 7;
    m->background = 0;
}

struct reader {
    const char *s;
    long        left;
};

/* The next character in capitals without spaces, or 0. */
static int look(struct reader *r)
{
    while (r->left > 0 && (*r->s == ' ' || *r->s == '\t'))
        r->s++, r->left--;
    return r->left <= 0 ? 0 : *r->s >= 'a' && *r->s <= 'z' ? *r->s - 32 : *r->s;
}

static int next(struct reader *r)
{
    int c = look(r);

    if (c)
        r->s++, r->left--;
    return c;
}

/* A number, or -1 if there is none. */
static long number(struct reader *r)
{
    long n = -1;

    while (look(r) >= '0' && look(r) <= '9') {
        n = (n < 0 ? 0 : n) * 10 + next(r) - '0';
        if (n > 999)
            n = 999;
    }
    return n;
}

static double dots(struct reader *r, double seconds)
{
    while (look(r) == '.') {
        next(r);
        seconds *= 1.5;
    }
    return seconds;
}

/* key: half tones from the C of octave 0, or -1 for a pause */
static int note(const struct mb5_music *m, int key, double seconds, mb5_tone_out out,
                void *ctx)
{
    int error;

    if (key < 0)
        return out(ctx, 0, seconds);
    error = out(ctx, 440 * pow(2, (key - 33) / 12.0), seconds * m->part / 8);
    return error || m->part == 8 ? error : out(ctx, 0, seconds * (8 - m->part) / 8);
}

int mb5_play(struct mb5_music *m, const char *s, long length, mb5_tone_out out, void *ctx)
{
    static const signed char keys[] = {9, 11, 0, 2, 4, 5, 7};    /* A to G */
    struct reader r;
    int c, key, error = 0;
    long n;

    r.s = s;
    r.left = length;
    while (!error && (c = next(&r)) != 0) {
        if (c >= 'A' && c <= 'G') {
            key = keys[c - 'A'] + 12 * m->octave;
            if (look(&r) == '#' || look(&r) == '+')
                next(&r), key++;
            else if (look(&r) == '-')
                next(&r), key--;
            n = number(&r);
            if (key < 0 || key > 83 || !n || n > 64)
                return 5;
            error = note(m, key, dots(&r, 240.0 / m->tempo / (n < 0 ? m->length : n)), out,
                         ctx);
            continue;
        }
        switch (c) {
        case ';':
            break;
        case '>':
            m->octave += m->octave < 6;
            break;
        case '<':
            m->octave -= m->octave > 0;
            break;
        case 'M':
            switch (next(&r)) {
            case 'N': m->part = 7; break;
            case 'L': m->part = 8; break;
            case 'S': m->part = 6; break;
            case 'F': m->background = 0; break;
            case 'B': m->background = 1; break;
            default: return 5;
            }
            break;
        case 'O':
            n = number(&r);
            if (n < 0 || n > 6)
                return 5;
            m->octave = (int)n;
            break;
        case 'L':
            n = number(&r);
            if (n < 1 || n > 64)
                return 5;
            m->length = (int)n;
            break;
        case 'T':
            n = number(&r);
            if (n < 32 || n > 255)
                return 5;
            m->tempo = (int)n;
            break;
        case 'N':
            n = number(&r);
            if (n < 0 || n > 84)
                return 5;
            error = note(m, (int)n - 1, dots(&r, 240.0 / m->tempo / m->length), out, ctx);
            break;
        case 'P':
            n = number(&r);
            if (!n || n > 64)
                return 5;
            error = note(m, -1, dots(&r, 240.0 / m->tempo / (n < 0 ? m->length : n)), out,
                         ctx);
            break;
        default:                                 /* X needs VARPTR$ */
            return 5;
        }
    }
    return error;
}
