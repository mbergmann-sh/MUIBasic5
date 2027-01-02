/*
 * MUIBasic5 - graphics on the screen of a PC.
 *
 * From the manual of QuickBASIC 4.5: the shape of CIRCLE, what PUT does, and the
 * actions. From the data in GORILLA.BAS: how a picture lies in an array. Not
 * compared with a PC: which dots a circle has, a negative aspect (here without
 * its sign), and error 5 for a colour that is too high.
 */
#include <math.h>
#include <stdint.h>
#include <stdlib.h>
#include <string.h>
#include "mb5_circle.h"
#include "mb5_pcdraw.h"

static struct pc_mode now;
static long last_x, last_y;

/* ----------------------------------------------------------- colours --- */

/* 0xRRGGBB of the 16 colours that every PC has */
static long basic_colour(long n)
{
    long light = n & 8 ? 0x55 : 0, full = 0xAA;

    if (n == 6)
        return 0xAA5500;                         /* brown, not dark yellow */
    return ((n & 4 ? full : 0) + light) << 16 | ((n & 2 ? full : 0) + light) << 8 |
           ((n & 1 ? full : 0) + light);
}

/* An EGA has 64: bits 0 to 2 are two thirds of blue, green and red, 3 to 5 one. */
static long ega_colour(long n)
{
    return ((n >> 1 & 2) | (n >> 5 & 1)) * 0x550000 |
           ((n & 2) | (n >> 4 & 1)) * 0x5500 | ((n << 1 & 2) | (n >> 3 & 1)) * 0x55;
}

static void set(int number, long rgb)
{
    dev_colour(number, (int)(rgb >> 16 & 255), (int)(rgb >> 8 & 255), (int)(rgb & 255));
}

static void first_colours(void)
{
    static const unsigned char four[] = {0, 3, 5, 7};
    int i;

    for (i = 0; i < 32 && i < 1 << now.depth; i++)
        set(i, now.depth == 1 ? (i ? 0xFFFFFF : 0) : now.depth == 2 ? basic_colour(four[i])
             : i < 16 ? basic_colour(i) : (i - 16) * 0x111111L);
}

/* A colour as PALETTE has it; -1 leaves it as it is. */
static int palette(long number, double value)
{
    long n = (long)value;

    if (number < 0 || number >= 1 << now.depth || value < -1 ||
        value > (now.mode > 10 ? 0x3F3F3F : now.mode == 9 || !now.mode ? 63 : 15))
        return 5;
    if (n < 0)
        return 0;
    if (now.mode > 10) {                         /* blue, green, red: 0 to 63 each */
        if (n & 0xC0C0)
            return 5;
        set((int)number, (n & 63) * 255 / 63 << 16 | (n >> 8 & 63) * 255 / 63 << 8 |
                         (n >> 16) * 255 / 63);
    } else {
        set((int)number, now.mode == 9 || n > 15 ? ega_colour(n) : basic_colour(n));
    }
    return 0;
}

int pc_ground(long back, long three)
{
    int i;

    if (back != -1 && (back < 0 || back > (now.mode == 9 ? 63 : now.mode == 1 ? 255 : 15)))
        return 5;
    if (now.mode == 1 && back != -1)
        set(0, basic_colour(back & 15));
    else if (now.mode > 6 && now.mode < 10 && back != -1)
        palette(0, back);
    if (now.mode == 1 && three != -1) {
        if (three < 0 || three > 255)
            return 5;
        for (i = 1; i < 4; i++)                  /* green, red, brown or the others */
            set(i, basic_colour(2 * i + (three & 1)));
    }
    return 0;
}

static int palette_command(int word, const struct mb5_arg *a)
{
    long i, n, size = a[0].element == '%' ? 2 : 4;
    int error = 0;

    if (word == MB5_K_USING) {
        n = 1 << now.depth;
        if ((a[0].element != '%' && a[0].element != '&') || a[0].n / size < n)
            return 5;
        for (i = 0; i < n && !error; i++)
            error = palette(i, size == 2 ? ((const int16_t *)a[0].p)[i]
                                         : ((const int32_t *)a[0].p)[i]);
        return error;
    }
    if (!a[0].type) {
        first_colours();
        return 0;
    }
    return palette(a[0].n, a[1].d);
}

/* ---------------------------------------------------------- pictures --- */

/* Byte i of a picture. Programs have pictures in DATA as numbers, whose first
 * byte is the lowest one on a PC and the highest one here. */
static unsigned char *byte_of(const struct mb5_arg *a, long i)
{
    static const uint16_t one = 1;
    long size = a->element == '%' ? 2 : a->element == '#' ? 8 : 4;

    return (unsigned char *)a->p + (*(const unsigned char *)&one ? i : i ^ (size - 1));
}

static long word_of(const struct mb5_arg *a, long i)
{
    return *byte_of(a, i) | (long)*byte_of(a, i + 1) << 8;
}

static void set_word(const struct mb5_arg *a, long i, long n)
{
    *byte_of(a, i) = (unsigned char)n;
    *byte_of(a, i + 1) = (unsigned char)(n >> 8);
}

/* Width in bits and height, then the lines; each has one plane after the other. */
static int picture(int keyword, int action, const struct mb5_arg *a, long x, long y,
                   long width, long height)
{
    int bits = now.mode == 1 ? 2 : now.mode == 13 ? 8 : 1;      /* of a dot in a plane */
    int planes = now.depth / bits, plane, mask = (1 << bits) - 1, shift, error = 0;
    long line, i, k, at = 4;
    unsigned char *dots, *dot, *to;

    if (!a->type || a->n < 4)
        return 5;
    if (keyword == MB5_K_PUT) {
        width = word_of(a, 0) / bits;
        height = word_of(a, 2);
        if (!width || !height)
            return 0;
    }
    line = (width * bits + 7) / 8;
    if (x < 0 || y < 0 || x + width > now.width || y + height > now.height ||
        line * planes * height > a->n - 4)
        return 5;
    dots = calloc((size_t)width, (size_t)height);
    if (!dots)
        return 7;
    if (keyword == MB5_K_GET) {
        if (!dev_get(x, y, width, height, dots))
            error = 7;
        set_word(a, 0, width * bits);
        set_word(a, 2, height);
    }
    for (k = 0, dot = dots; k < height && !error; k++, dot += width)
        for (plane = 0; plane < planes; plane++, at += line) {
            if (keyword == MB5_K_GET)
                for (i = 0; i < line; i++)
                    *byte_of(a, at + i) = 0;
            for (i = 0; i < width; i++) {
                to = byte_of(a, at + i * bits / 8);
                shift = 8 - bits - (int)(i * bits & 7);
                if (keyword == MB5_K_GET)
                    *to |= (unsigned char)((dot[i] >> plane & mask) << shift);
                else
                    dot[i] |= (unsigned char)((*to >> shift & mask) << plane);
            }
        }
    if (keyword == MB5_K_PUT && !error && !dev_put(x, y, width, height, dots, action))
        error = 7;
    free(dots);
    return error;
}

/* ------------------------------------------------------------- shapes --- */

static void order(long *a, long *b)
{
    long c = *a;

    if (c > *b) {
        *a = *b;
        *b = c;
    }
}

static void line(int word, long x1, long y1, long x2, long y2, int colour)
{
    if (word != MB5_BOX && word != MB5_BOXFILL) {
        dev_line(x1, y1, x2, y2, colour);
        return;
    }
    order(&x1, &x2);
    order(&y1, &y2);
    if (word == MB5_BOXFILL) {
        dev_box(x1, y1, x2, y2, colour);
        return;
    }
    dev_box(x1, y1, x2, y1, colour);
    dev_box(x1, y2, x2, y2, colour);
    dev_box(x1, y1, x1, y2, colour);
    dev_box(x2, y1, x2, y2, colour);
}

static void plot(void *ctx, long x, long y) { dev_plot(x, y, *(int *)ctx); }

static void side(void *ctx, long x1, long y1, long x2, long y2)
{
    dev_line(x1, y1, x2, y2, *(int *)ctx);
}

static int circle(const struct mb5_arg *a, long x, long y, int colour)
{
    struct mb5_circle c;

    c.x = x;
    c.y = y;
    c.radius = a[2].n;
    c.arc = a[4].type || a[5].type;
    c.start = a[4].type ? a[4].d : 0;
    c.end = a[5].type ? a[5].d : 6.283185;
    c.aspect = a[6].type ? fabs(a[6].d) : 4.0 * now.height / (3.0 * now.width);
    c.plot = plot;
    c.line = side;
    c.ctx = &colour;
    return mb5_circle(&c);
}

/* ------------------------------------------------------------------------ */

void pc_draw_start(const struct pc_mode *m)
{
    now = *m;
    last_x = now.width / 2;
    last_y = now.height / 2;
    first_colours();
}

int pc_draw(int keyword, int form, struct mb5_arg *a, int count, int front)
{
    int word = MB5_WORD(form), place, colour, border, error = 0, max = (1 << now.depth) - 1;
    long x = a[0].n, y = a[1].n, x2 = a[2].n, y2 = a[3].n;

    switch (keyword) {
    case MB5_K_PALETTE:
        /* four numbers are the PALETTE of AmigaBASIC */
        return count > 2 && a[2].type ? -1 : palette_command(word, a);
    case MB5_K_POINT:
        if (!now.mode)
            return 5;
        a[0].n = dev_point(x, y);
        return 0;
    case MB5_K_PSET: case MB5_K_PRESET: case MB5_K_PAINT: place = 2; break;
    case MB5_K_CIRCLE: place = 3; break;
    case MB5_K_LINE: place = 4; break;
    case MB5_K_GET: case MB5_K_PUT: place = -1; break;
    default:
        return -1;
    }
    if (!now.mode)
        return 5;
    colour = keyword == MB5_K_PRESET ? 0 : front & max;
    if (place >= 0 && a[place].type) {
        if (a[place].n < 0 || a[place].n > max)
            return 5;
        colour = (int)a[place].n;
    }
    if ((form & MB5_STEP1) || !a[0].type) {
        x += last_x;
        y += last_y;
    }
    if (form & MB5_STEP2) {
        x2 += x;
        y2 += y;
    }
    switch (keyword) {
    case MB5_K_PSET: case MB5_K_PRESET:
        dev_plot(x, y, colour);
        break;
    case MB5_K_LINE:
        line(word, x, y, x2, y2, colour);
        x = x2;
        y = y2;
        break;
    case MB5_K_CIRCLE:
        error = circle(a, x, y, colour);
        break;
    case MB5_K_PAINT:
        border = a[3].type ? (int)a[3].n : colour;
        if (border < 0 || border > max)
            return 5;
        if (x >= 0 && y >= 0 && x < now.width && y < now.height &&
            !dev_paint(x, y, colour, border))
            return 7;
        break;
    case MB5_K_GET:
        order(&x, &x2);
        order(&y, &y2);
        return picture(keyword, 0, &a[4], x, y, x2 - x + 1, y2 - y + 1);
    case MB5_K_PUT:
        return picture(keyword, word < 0 ? MB5_K_XOR : word, &a[2], x, y, 0, 0);
    }
    if (!error) {
        last_x = x;
        last_y = y;
    }
    return error;
}
