/*
 * MUIBasic5 - shapes of AREAFILL: what is far outside the window is cut off.
 */
#include <string.h>
#include "mb5_area.h"

/* Cuts off what is beyond one border: axis 0 or 1, above or below limit. */
static int cut(short (*from)[2], int n, short (*to)[2], int axis, long limit, int above)
{
    int i, k = 0, in, was;
    const short *a, *b;

    for (i = 0; i < n; i++) {
        a = from[i ? i - 1 : n - 1];
        b = from[i];
        was = above ? a[axis] <= limit : a[axis] >= limit;
        in = above ? b[axis] <= limit : b[axis] >= limit;
        if (was != in) {
            to[k][axis] = (short)limit;
            to[k++][!axis] = (short)(a[!axis] + ((double)b[!axis] - a[!axis]) *
                                     (limit - a[axis]) / ((double)b[axis] - a[axis]));
        }
        if (in) {
            to[k][0] = b[0];
            to[k++][1] = b[1];
        }
    }
    return k;
}

int mb5_area_clip(short (*from)[2], int n, short (*to)[2], int width, int height)
{
    short other[MB5_CORNERS][2];

    n = cut(from, n, to, 0, -MB5_MARGIN, 0);
    n = cut(to, n, other, 0, width - 1 + MB5_MARGIN, 1);
    n = cut(other, n, to, 1, -MB5_MARGIN, 0);
    n = cut(to, n, other, 1, height - 1 + MB5_MARGIN, 1);
    memcpy(to, other, (size_t)n * sizeof *to);
    return n;
}
