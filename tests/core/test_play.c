/* The music of PLAY: tones and lengths. */
#include <math.h>
#include <stdio.h>
#include <string.h>
#include "mb5_play.h"

static int good, wrong;
static char got[1000];

static int tone(void *ctx, double hertz, double seconds)
{
    (void)ctx;
    snprintf(got + strlen(got), sizeof got - strlen(got), "%.0f:%.4g ", hertz, seconds);
    return 0;
}

static void test(const char *music, int error, const char *want)
{
    struct mb5_music m;
    int is;

    mb5_music_start(&m);
    got[0] = '\0';
    is = mb5_play(&m, music, (long)strlen(music), tone, NULL);
    if (is == error && !strcmp(got, want)) {
        good++;
    } else {
        wrong++;
        printf("PLAY %s: error %d, %s\n   wanted: %d, %s\n", music, is, got, error, want);
    }
}

int main(void)
{
    /* L4 at T120 is half a second, MN sounds for 7/8 of it */
    test("MLO2A", 0, "440:0.5 ");
    test("o2a", 0, "440:0.4375 0:0.0625 ");
    test("MSO2A", 0, "440:0.375 0:0.125 ");
    test("ML O2 L8 A", 0, "440:0.25 ");
    test("ML O2 A8", 0, "440:0.25 ");
    test("ML O2 A8..", 0, "440:0.5625 ");
    test("ML O2 T240 A", 0, "440:0.25 ");
    test("ML O3 C", 0, "523:0.5 ");
    test("ML N37", 0, "523:0.5 ");              /* as a short reference has it */
    test("ML N0 P2 P", 0, "0:0.5 0:1 0:0.5 ");
    test("ML O2 G+ A- G#", 0, "415:0.5 415:0.5 415:0.5 ");
    test("ML O1 > A < A", 0, "440:0.5 220:0.5 ");
    test("ML O6 > B O0 < C", 0, "7902:0.5 65:0.5 ");
    test("MBT160O1>L20CDEDCDL10ECC", 0,
         "262:0.06563 0:0.009375 294:0.06563 0:0.009375 330:0.06563 0:0.009375 "
         "294:0.06563 0:0.009375 262:0.06563 0:0.009375 294:0.06563 0:0.009375 "
         "330:0.1313 0:0.01875 262:0.1313 0:0.01875 262:0.1313 0:0.01875 ");
    test("", 0, "");
    test("H", 5, "");
    test("O7", 5, "");
    test("L0", 5, "");
    test("T20", 5, "");
    test("MX", 5, "");
    test("N85", 5, "");
    printf("play: %d good, %d wrong\n", good, wrong);
    return wrong != 0;
}
