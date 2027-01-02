/* Cut shapes stay near the window and cover the same dots inside it. The first
 * ones are like those of the demo on the Extras disk, 2.4 times the window. */
#include <math.h>
#include <stdio.h>
#include <stdlib.h>
#include "mb5_area.h"

enum { WIDE = 261, HIGH = 76 };

/* How near the dot is to an edge; cutting moves slanted edges a little. */
static double near(short (*p)[2], int n, double x, double y)
{
    double best = 1e9, dx, dy, t, d;
    int i;

    for (i = 0; i < n; i++) {
        const short *a = p[i], *b = p[(i + 1) % n];

        dx = b[0] - a[0];
        dy = b[1] - a[1];
        t = dx || dy ? ((x - a[0]) * dx + (y - a[1]) * dy) / (dx * dx + dy * dy) : 0;
        t = t < 0 ? 0 : t > 1 ? 1 : t;
        d = hypot(a[0] + t * dx - x, a[1] + t * dy - y);
        best = d < best ? d : best;
    }
    return best;
}

static int covers(short (*p)[2], int n, double x, double y)
{
    int i, in = 0;

    for (i = 0; i < n; i++) {
        const short *a = p[i], *b = p[(i + 1) % n];

        if ((a[1] > y) != (b[1] > y) &&
            x < a[0] + (y - a[1]) * ((double)b[0] - a[0]) / ((double)b[1] - a[1]))
            in = !in;
    }
    return in;
}

int main(void)
{
    short from[MB5_POINTS][2], to[MB5_CORNERS][2];
    int test, n, m, i, x, y, bad, wrong = 0;

    for (test = 0; test < 2000; test++) {
        if (test < 8) {
            double c = (8 - test) * .4 * cos(test + 1), s = (8 - test) * .4 * sin(test + 1);
            double r = WIDE / 2, h = HIGH / 2;

            n = 4;
            from[0][0] = (short)(r + r * c); from[0][1] = (short)(h + h * s);
            from[1][0] = (short)(r + r * s); from[1][1] = (short)(h - h * c);
            from[2][0] = (short)(r - r * c); from[2][1] = (short)(h - h * s);
            from[3][0] = (short)(r - r * s); from[3][1] = (short)(h + h * c);
        } else {
            n = 1 + rand() % MB5_POINTS;
            for (i = 0; i < n; i++) {
                from[i][0] = (short)(rand() % 1000 - 400);
                from[i][1] = (short)(rand() % 500 - 200);
            }
        }
        m = mb5_area_clip(from, n, to, WIDE, HIGH);
        bad = m < 0 || m > MB5_CORNERS;
        for (i = 0; i < m && !bad; i++)
            bad = to[i][0] < -MB5_MARGIN || to[i][0] >= WIDE + MB5_MARGIN ||
                  to[i][1] < -MB5_MARGIN || to[i][1] >= HIGH + MB5_MARGIN;
        for (y = 0; y < HIGH && !bad; y += 5)
            for (x = 0; x < WIDE && !bad; x += 5)
                bad = covers(from, n, x + .5, y + .5) != covers(to, m, x + .5, y + .5) &&
                      near(from, n, x + .5, y + .5) > 2;
        if (bad)
            printf("shape %d: %d corners, then %d\n", test, n, m);
        wrong += bad;
    }
    printf("area: %d good, %d wrong\n", test - wrong, wrong);
    return wrong != 0;
}
