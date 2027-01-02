/*
 * MUIBasic5 - mb5_circle.c has to draw what AmigaBASIC has drawn:
 *   test_circle tests/amigabasic/original/draw.out
 */
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include "mb5_circle.h"

#define W 40
#define H 24

static char got[H][W + 1];

static void plot(void *ctx, long x, long y)
{
    (void)ctx;
    if (x >= 0 && x < W && y >= 0 && y < H)
        got[y][x] = '#';
}

static void line(void *ctx, long x1, long y1, long x2, long y2)
{
    long dx = labs(x2 - x1), dy = labs(y2 - y1), sx = x2 < x1 ? -1 : 1;
    long sy = y2 < y1 ? -1 : 1, n = dx > dy ? dx : dy, e = n / 2, i;

    for (i = 0; i <= n; i++) {
        plot(ctx, x1, y1);
        e -= dx > dy ? dy : dx;
        if (dx > dy ? 1 : e < 0)
            x1 += sx;
        if (dx > dy ? e < 0 : 1)
            y1 += sy;
        if (e < 0)
            e += n;
    }
}

int main(int argc, char **argv)
{
    static const struct { const char *name; struct mb5_circle c; int error; } t[] = {
        {"CIRCLE", {20, 12, 15, 0, 0, 0, .44, plot, line, NULL}, 0},
        {"CIRCLE aspect 1", {20, 12, 10, 0, 0, 0, 1, plot, line, NULL}, 0},
        {"CIRCLE aspect 2", {20, 12, 10, 0, 0, 0, 2, plot, line, NULL}, 0},
        {"CIRCLE aspect 5", {20, 12, 10, 0, 0, 0, 5, plot, line, NULL}, 0},
        {"CIRCLE aspect .1", {20, 12, 18, 0, 0, 0, .1, plot, line, NULL}, 0},
        {"CIRCLE arc 0 1.5", {20, 12, 18, 0, 1.5, 1, .5, plot, line, NULL}, 0},
        {"CIRCLE arc 1.5 0", {20, 12, 18, 1.5, 0, 1, .5, plot, line, NULL}, 0},
        {"CIRCLE arc 3 5", {20, 12, 18, 3, 5, 1, .5, plot, line, NULL}, 0},
        {"CIRCLE pie", {20, 12, 18, -.5, -2, 1, .5, plot, line, NULL}, 0},
        {"CIRCLE pie 45", {20, 12, 18, -.01, -1.570796, 1, .5, plot, line, NULL}, 0},
        {"CIRCLE pie one side", {20, 12, 18, -1, 3, 1, .5, plot, line, NULL}, 0},
        {"CIRCLE too far", {20, 12, 18, 0, 7, 1, .44, plot, line, NULL}, 5},
        {"CIRCLE 2 pi", {20, 12, 18, 0, 6.283186, 1, .44, plot, line, NULL}, 5},
        {"CIRCLE negative", {20, 12, -5, 0, 0, 0, .44, plot, line, NULL}, 5},
        {"CIRCLE negative aspect", {20, 12, 9, 0, 0, 0, -1, plot, line, NULL}, 5},
        {"CIRCLE outside", {2, 2, 15, 0, 0, 0, .44, plot, line, NULL}, 0},
    };
    char text[128], want[H][W + 2];
    int i, y, x, bad, wrong = 0, error;
    FILE *f;

    for (i = 0; i < (int)(sizeof t / sizeof *t); i++) {
        f = argc > 1 ? fopen(argv[1], "r") : NULL;
        bad = 1;
        while (f && fgets(text, sizeof text, f)) {
            size_t n = strlen(t[i].name);
            if (strncmp(text, "== ", 3) || strncmp(text + 3, t[i].name, n) ||
                text[n + 3] != ' ' || text[n + 5] != ' ')
                continue;
            for (y = 0; y < H; y++) {
                if (!fgets(want[y], sizeof want[y], f))
                    return 2;
                if (!strchr(want[y], '\n'))
                    fscanf(f, "%*[\n]");
                memset(got[y], '.', W);
            }
            error = mb5_circle(&t[i].c);
            bad = error != t[i].error;
            for (y = 0; y < H; y++)
                for (x = 0; x < W; x++)
                    if ((want[y][x] != '.') != (got[y][x] != '.')) {
                        bad++;
                        got[y][x] = got[y][x] == '.' ? 'o' : 'x';
                    }
            break;
        }
        if (f)
            fclose(f);
        if (bad) {
            wrong++;
            printf("%s: %d differences\n", t[i].name, bad);
            for (y = 0; y < H; y++)
                printf("  %.40s\n", got[y]);
        }
    }
    printf("circle: %d good, %d wrong\n", (int)(sizeof t / sizeof *t) - wrong, wrong);
    return wrong != 0;
}
