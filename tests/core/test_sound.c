/* SOUND: pitch and length of the tones, and the copies of a wave. */
#include <math.h>
#include <stdio.h>
#include <string.h>
#include "mb5_code.h"
#include "mb5_sound.h"

static int good, wrong;

static void check(const char *name, double want, double got, double off)
{
    if (fabs(want - got) <= off) {
        good++;
    } else {
        wrong++;
        printf("%s: wanted %g, got %g\n", name, want, got);
    }
}

static struct mb5_tone tone(double high, double time, int form, long own)
{
    struct mb5_arg a[4];
    struct mb5_tone t;

    memset(a, 0, sizeof a);
    a[0].type = a[1].type = 'n';
    a[0].d = high;
    a[0].n = (long)high;
    a[1].d = time;
    check("error", 0, mb5_tone(&t, a, form, 3546895, own), 0);
    return t;
}

int main(void)
{
    static const double highs[] = {20, 65.41, 110, 261.63, 440, 523.25, 1000, 4000, 14000};
    signed char wave[MB5_WAVES];
    short from[MB5_WAVE];
    struct mb5_tone t;
    double high;
    unsigned i;
    int n, at;

    for (i = 0; i < sizeof highs / sizeof *highs; i++) {
        t = tone(highs[i], 18.2, MB5_FORM(-1), 0);
        high = 3546895. / (t.period * t.length);
        check("pitch", highs[i], high, highs[i] * .005);
        check("second", 1, t.cycles / high, .5 / high + 1e-9);
        check("fast enough", 1, t.period >= 124 && t.period <= 65535, 0);
        check("place", 512, t.from + 2 * t.length, 0);
    }
    t = tone(440, 0, MB5_FORM(-1), 0);
    check("nothing", 0, t.cycles, 0);
    t = tone(20, .5, MB5_FORM(-1), 0);          /* a cycle has 50 ms, this 27 */
    check("one cycle", 1, t.cycles, 0);
    t = tone(-1, 18.2, MB5_FORM(-1), 0);         /* no error, measured */
    check("no tone", 0, t.cycles, 0);
    /* ACE: a sample of 8000 bytes at 8000 per second */
    t = tone(443, 18.2, MB5_FORM(MB5_PERIOD), 8000);
    check("sample", 1, t.cycles, 0);
    check("all of it", 8000, t.length, 0);
    check("volume", 64, t.volume, 0);
    t = tone(443, 4.55, MB5_FORM(MB5_PERIOD), 8000);
    check("a quarter", 2000, t.length, 4);
    t = tone(252, 18.2, MB5_FORM(MB5_PERIOD), 0);
    check("pitch of ACE", 440, 3546895. / (t.period * t.length), 1);
    mb5_wave(wave, NULL);
    for (n = MB5_WAVE, at = 0; n > 1; at += n, n /= 2)
        for (i = 0; i < (unsigned)n; i += n / 2) /* the middle of each half */
            check("sine", i ? -1 : 1, wave[at + i + n / 4] > 0 ? 1 : -1, 0);
    check("size", MB5_WAVES, at, 0);
    check("top", 127, wave[64], 0);
    for (i = 0; i < MB5_WAVE; i++)
        from[i] = (short)((int)i * 4 - 512);
    mb5_wave(wave, from);
    check("lowest", -128, wave[0], 0);
    check("highest", 127, wave[255], 0);
    printf("sound: %d good, %d wrong\n", good, wrong);
    return wrong != 0;
}
