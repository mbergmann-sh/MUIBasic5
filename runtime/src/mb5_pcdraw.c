/*
 * MUIBasic5 - graphics on the screen of a PC.
 *
 * From the manual of QuickBASIC 4.5: the shape of CIRCLE, what PUT does, and the
 * actions, VIEW, WINDOW, PMAP and patterns. From the data in GORILLA.BAS: how a picture lies in an array. Not
 * compared with a PC: which dots a circle has, a negative aspect (here without
 * its sign), error 5 for a colour that is too high, the frame of VIEW outside of
 * it, how DRAW turns a shape, and the order of the sides of a box with a style.
 */
#include <math.h>
#include <stdint.h>
#include <stdlib.h>
#include <string.h>
#include "mb5_circle.h"
#include "mb5_pcdraw.h"

static struct pc_mode now;

/* VIEW: this part of the screen is for graphics, and with origin its corner is
 * 0,0. WINDOW: the numbers at its sides; up: y grows upwards. */
static struct { long x1, y1, x2, y2; int on, origin; } view;
static struct { double x1, y1, x2, y2; int on, up; } world;
static double last_x, last_y;                    /* in numbers of the program */
static unsigned style;                           /* LINE: one bit for each dot */
static struct { int colour, scale; double angle; } pen;     /* of DRAW */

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

/* ------------------------------------------------------------ places --- */

static long near(double d)
{
    return d > 32767 ? 32767 : d < -32767 ? -32767 : (long)floor(d + .5);
}

static long dot_x(double x)
{
    if (world.on)
        return near(view.x1 + (x - world.x1) * (view.x2 - view.x1) / (world.x2 - world.x1));
    return near(x + (view.origin ? view.x1 : 0));
}

static long dot_y(double y)
{
    if (world.on)
        return near(view.y1 + (world.up ? world.y2 - y : y - world.y1) *
                    (view.y2 - view.y1) / (world.y2 - world.y1));
    return near(y + (view.origin ? view.y1 : 0));
}

static double x_of_dot(long x)
{
    if (world.on && view.x2 > view.x1)
        return world.x1 + (x - view.x1) * (world.x2 - world.x1) / (view.x2 - view.x1);
    return world.on ? world.x1 : x - (view.origin ? view.x1 : 0);
}

static double y_of_dot(long y)
{
    double d;

    if (!world.on)
        return y - (view.origin ? view.y1 : 0);
    d = view.y2 > view.y1 ? (y - view.y1) * (world.y2 - world.y1) / (view.y2 - view.y1) : 0;
    return world.up ? world.y2 - d : world.y1 + d;
}

static void to_centre(void)
{
    last_x = x_of_dot((view.x1 + view.x2 + 1) / 2);
    last_y = y_of_dot((view.y1 + view.y2 + 1) / 2);
}

static int inside(long x, long y)
{
    return x >= view.x1 && y >= view.y1 && x <= view.x2 && y <= view.y2;
}

/* POINT(n) and PMAP(n, what) */
static int place_of(int keyword, struct mb5_arg *a)
{
    long what = keyword == MB5_K_PMAP ? a[1].n : a[0].n;
    double d = keyword == MB5_K_PMAP ? a[0].d : what & 1 ? last_y : last_x;

    if (what < 0 || what > 3)
        return 5;
    if (what < 2)
        d = what ? dot_y(d) - (view.origin ? view.y1 : 0)
                 : dot_x(d) - (view.origin ? view.x1 : 0);
    else if (keyword == MB5_K_PMAP)
        d = what == 3 ? y_of_dot(near(d) + (view.origin ? view.y1 : 0))
                      : x_of_dot(near(d) + (view.origin ? view.x1 : 0));
    a[0].d = d;
    return 0;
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
        if (world.on && world.up)                /* y is the lowest line */
            y -= height - 1;
    }
    line = (width * bits + 7) / 8;
    if (!inside(x, y) || !inside(x + width - 1, y + height - 1) ||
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

static void dot(long x, long y, int colour)
{
    if (inside(x, y))
        dev_plot(x, y, colour);
}

static void draw_box(long x1, long y1, long x2, long y2, int colour)
{
    x1 = x1 < view.x1 ? view.x1 : x1;
    y1 = y1 < view.y1 ? view.y1 : y1;
    x2 = x2 > view.x2 ? view.x2 : x2;
    y2 = y2 > view.y2 ? view.y2 : y2;
    if (x1 <= x2 && y1 <= y2)
        dev_box(x1, y1, x2, y2, colour);
}

/* The computer draws it if it is all to be seen; else dot by dot. */
static void draw_line(long x1, long y1, long x2, long y2, int colour)
{
    long dx = labs(x2 - x1), dy = labs(y2 - y1), error = dx - dy, twice;
    unsigned bit = 0x8000;

    if (style == 0xFFFF && (!view.on || (inside(x1, y1) && inside(x2, y2)))) {
        dev_line(x1, y1, x2, y2, colour);
        return;
    }
    for (;;) {
        if (style & bit)
            dot(x1, y1, colour);
        bit = bit > 1 ? bit >> 1 : 0x8000;
        if (x1 == x2 && y1 == y2)
            break;
        twice = 2 * error;
        if (twice > -dy) {
            error -= dy;
            x1 += x1 < x2 ? 1 : -1;
        }
        if (twice < dx) {
            error += dx;
            y1 += y1 < y2 ? 1 : -1;
        }
    }
}

static void line(int word, long x1, long y1, long x2, long y2, int colour)
{
    if (word != MB5_BOX && word != MB5_BOXFILL) {
        draw_line(x1, y1, x2, y2, colour);
        return;
    }
    order(&x1, &x2);
    order(&y1, &y2);
    if (word == MB5_BOXFILL) {
        draw_box(x1, y1, x2, y2, colour);
    } else if (style != 0xFFFF) {
        draw_line(x1, y1, x2, y1, colour);
        draw_line(x1, y2, x2, y2, colour);
        draw_line(x1, y1, x1, y2, colour);
        draw_line(x2, y1, x2, y2, colour);
    } else {
        draw_box(x1, y1, x2, y1, colour);
        draw_box(x1, y2, x2, y2, colour);
        draw_box(x1, y1, x1, y2, colour);
        draw_box(x2, y1, x2, y2, colour);
    }
}

static void plot(void *ctx, long x, long y) { dot(x, y, *(int *)ctx); }

static void side(void *ctx, long x1, long y1, long x2, long y2)
{
    draw_line(x1, y1, x2, y2, *(int *)ctx);
}

static int circle(const struct mb5_arg *a, long x, long y, int colour)
{
    struct mb5_circle c;

    c.x = x;
    c.y = y;
    c.radius = world.on ? near(a[2].d * (view.x2 - view.x1) / (world.x2 - world.x1))
                        : a[2].n;
    c.arc = a[4].type || a[5].type;
    c.start = a[4].type ? a[4].d : 0;
    c.end = a[5].type ? a[5].d : 6.283185;
    c.aspect = a[6].type ? fabs(a[6].d) : 4.0 * now.height / (3.0 * now.width);
    c.plot = plot;
    c.line = side;
    c.ctx = &colour;
    return mb5_circle(&c);
}

/* ----------------------------------------------------------- filling --- */

struct area {
    unsigned char *dots, *seen;                  /* seen: a bit for each dot */
    long wide, high;
    int border;
};

static int is_free(const struct area *a, long at)
{
    return a->dots[at] != a->border && !(a->seen[at >> 3] >> (at & 7) & 1);
}

/* Marks all dots up to the border, line by line; todo has places where a line
 * begins. 0: no memory. */
static int fill(struct area *a, long at)
{
    long *todo = NULL, *more, room = 0, count = 0, from, to, k, i;
    int side, good = 1;

    for (;;) {
        if (is_free(a, at)) {
            for (from = at; from % a->wide && is_free(a, from - 1); from--)
                ;
            for (to = at; (to + 1) % a->wide && is_free(a, to + 1); to++)
                ;
            for (i = from; i <= to; i++)
                a->seen[i >> 3] |= (unsigned char)(1 << (i & 7));
            for (side = -1; side < 2 && good; side += 2)
                for (i = from; i <= to; i++) {
                    k = i + side * a->wide;
                    if (k < 0 || k >= a->wide * a->high || !is_free(a, k) ||
                        (i > from && is_free(a, k - 1)))
                        continue;
                    if (count == room) {
                        more = realloc(todo, (size_t)(room + 256) * sizeof *todo);
                        if (!more) {
                            good = 0;
                            break;
                        }
                        todo = more;
                        room += 256;
                    }
                    todo[count++] = k;
                }
        }
        if (!good || !count)
            break;
        at = todo[--count];
    }
    free(todo);
    return good;
}

/* The colour of a dot in a pattern: lines of 8 bits, each has one plane after
 * the other. */
static int of_pattern(const struct mb5_arg *tile, long x, long y)
{
    int bits = now.mode == 1 ? 2 : now.mode == 13 ? 8 : 1, planes = now.depth / bits;
    int plane, n = 0, shift = 8 - bits - (int)(x * bits & 7);
    const unsigned char *s = (const unsigned char *)tile->s + y % (tile->n / planes) * planes;

    for (plane = 0; plane < planes; plane++)
        n |= (s[plane] >> shift & ((1 << bits) - 1)) << plane;
    return n;
}

static int paint(long x, long y, int colour, int border, const struct mb5_arg *tile)
{
    struct area a;
    int planes = now.mode == 1 || now.mode == 13 ? 1 : now.depth, good;
    long i, k, at, first = -1, last = 0;

    if (tile && (tile->n < planes || tile->n > 64L * planes))
        return 5;
    if (!inside(x, y))
        return 0;
    if (!tile && !view.on && (good = dev_paint(x, y, colour, border)) >= 0)
        return good ? 0 : 7;
    a.wide = view.x2 - view.x1 + 1;
    a.high = view.y2 - view.y1 + 1;
    a.border = border;
    a.dots = calloc((size_t)a.wide, (size_t)a.high);
    a.seen = calloc((size_t)(a.wide * a.high / 8 + 1), 1);
    good = a.dots && a.seen && dev_get(view.x1, view.y1, a.wide, a.high, a.dots) &&
           fill(&a, (y - view.y1) * a.wide + x - view.x1);
    for (k = at = 0; good && k < a.high; k++)
        for (i = 0; i < a.wide; i++, at++)
            if (a.seen[at >> 3] >> (at & 7) & 1) {
                a.dots[at] = (unsigned char)(tile ? of_pattern(tile, view.x1 + i, view.y1 + k)
                                                  : colour);
                first = first < 0 ? k : first;
                last = k;
            }
    if (good && first >= 0)
        good = dev_put(view.x1, view.y1 + first, a.wide, last - first + 1,
                       a.dots + first * a.wide, MB5_K_PSET);
    free(a.dots);
    free(a.seen);
    return good ? 0 : 7;
}

/* -------------------------------------------------------------- DRAW --- */

static void blanks(const char **s)
{
    while (**s == ' ' || **s == ';')
        ++*s;
}

/* A number, or other if there is none; sign: it has one. */
static long number(const char **s, long other, int *sign)
{
    long n = 0;
    int minus;

    blanks(s);
    minus = **s == '-';
    if (sign)
        *sign = minus || **s == '+';
    if (minus || **s == '+') {
        ++*s;
        blanks(s);
    }
    if (**s < '0' || **s > '9')
        return minus ? -other : other;
    while (**s >= '0' && **s <= '9')
        if ((n = n * 10 + *(*s)++ - '0') > 32767)
            n = 32767;
    return minus ? -n : n;
}

static int comma(const char **s)
{
    blanks(s);
    return **s == ',' ? ++*s, 1 : 0;
}

/* Turned shapes look the same on the screen, whose dots are not square. */
static void turn(double *x, double *y)
{
    double flat = 4.0 * now.height / (3.0 * now.width), v = *y / flat, u = *x;
    double c = cos(pen.angle), s = sin(pen.angle);

    *x = u * c + v * s;
    *y = (v * c - u * s) * flat;
}

static int draw(const char *s, int front)
{
    static const char letters[] = "UERFDGLH";    /* clockwise */
    static const signed char across[] = {0, 1, 1, 1, 0, -1, -1, -1};
    const char *at;
    long x = dot_x(last_x), y = dot_y(last_y), to_x, to_y, n, k;
    double dx, dy;
    int max = (1 << now.depth) - 1, hidden = 0, back = 0, relative, c, colour, error;

    style = 0xFFFF;
    for (;;) {
        blanks(&s);
        c = *s ? *s++ : 0;
        if (c >= 'a' && c <= 'z')
            c -= 32;
        colour = pen.colour < 0 ? front : pen.colour;
        if (!c)
            break;
        at = strchr(letters, c);
        if (c == 'B') {
            hidden = 1;
        } else if (c == 'N') {
            back = 1;
        } else if (at || c == 'M') {
            relative = 1;
            if (at) {
                n = number(&s, 1, NULL);
                dx = (double)(across[at - letters] * n);
                dy = (double)(across[(at - letters + 6) & 7] * n);
            } else {
                dx = (double)number(&s, 0, &relative);
                if (!comma(&s))
                    return 5;
                dy = (double)number(&s, 0, NULL);
            }
            if (relative) {
                dx = dx * pen.scale / 4;
                dy = dy * pen.scale / 4;
                if (pen.angle)
                    turn(&dx, &dy);
                to_x = x + (long)(dx < 0 ? ceil(dx - .5) : floor(dx + .5));
                to_y = y + (long)(dy < 0 ? ceil(dy - .5) : floor(dy + .5));
            } else {
                to_x = (long)dx + (view.origin ? view.x1 : 0);
                to_y = (long)dy + (view.origin ? view.y1 : 0);
            }
            to_x = near(to_x);
            to_y = near(to_y);
            if (!hidden)
                draw_line(x, y, to_x, to_y, colour);
            if (!back) {
                x = to_x;
                y = to_y;
            }
            hidden = back = 0;
        } else if (c == 'C') {
            n = number(&s, -1, NULL);
            if (n < 0 || n > max)
                return 5;
            pen.colour = (int)n;
        } else if (c == 'S') {
            n = number(&s, -1, NULL);
            if (n < 1 || n > 255)
                return 5;
            pen.scale = (int)n;
        } else if (c == 'A') {
            n = number(&s, -1, NULL);
            if (n < 0 || n > 3)
                return 5;
            pen.angle = n * 1.5707963267948966;
        } else if (c == 'T' && (*s == 'A' || *s == 'a')) {
            s++;
            n = number(&s, 1000, NULL);
            if (n < -360 || n > 360)
                return 5;
            pen.angle = n * 0.017453292519943295;
        } else if (c == 'P') {
            n = number(&s, -1, NULL);
            if (!comma(&s))
                return 5;
            k = number(&s, -1, NULL);
            if (n < 0 || n > max || k < 0 || k > max)
                return 5;
            error = paint(x, y, (int)n, (int)k, NULL);
            if (error)
                return error;
        } else {
            return 5;                            /* also X, and = with VARPTR$ */
        }
    }
    last_x = x_of_dot(x);
    last_y = y_of_dot(y);
    return 0;
}

/* ------------------------------------------------------------------------ */

static void whole_screen(void)
{
    view.x1 = view.y1 = view.on = view.origin = 0;
    view.x2 = now.width - 1;
    view.y2 = now.height - 1;
}

/* VIEW and WINDOW; the last point stays where it is on the screen. */
static int place(int keyword, int word, const struct mb5_arg *a)
{
    long x = dot_x(last_x), y = dot_y(last_y), x1 = a[0].n, y1 = a[1].n, x2 = a[2].n,
         y2 = a[3].n;
    int max = (1 << now.depth) - 1;

    if (keyword == MB5_K_WINDOW) {
        if (a[0].type && (a[0].d == a[2].d || a[1].d == a[3].d))
            return 5;
        world.on = a[0].type != 0;
        world.up = word != MB5_K_SCREEN;
        world.x1 = a[0].d < a[2].d ? a[0].d : a[2].d;
        world.x2 = a[0].d < a[2].d ? a[2].d : a[0].d;
        world.y1 = a[1].d < a[3].d ? a[1].d : a[3].d;
        world.y2 = a[1].d < a[3].d ? a[3].d : a[1].d;
    } else if (!a[0].type) {
        whole_screen();
    } else {
        order(&x1, &x2);
        order(&y1, &y2);
        if (x1 < 0 || y1 < 0 || x2 >= now.width || y2 >= now.height || x1 == x2 || y1 == y2 ||
            (a[4].type && (a[4].n < 0 || a[4].n > max)) ||
            (a[5].type && (a[5].n < 0 || a[5].n > max)))
            return 5;
        whole_screen();
        style = 0xFFFF;
        if (a[5].type)
            line(MB5_BOX, x1 - 1, y1 - 1, x2 + 1, y2 + 1, (int)a[5].n);
        if (a[4].type)
            dev_box(x1, y1, x2, y2, (int)a[4].n);
        view.x1 = x1;
        view.y1 = y1;
        view.x2 = x2;
        view.y2 = y2;
        view.on = 1;
        view.origin = word != MB5_K_SCREEN;
    }
    last_x = x_of_dot(x);
    last_y = y_of_dot(y);
    return 0;
}

int pc_draw_clear(void)
{
    if (!now.mode)
        return 0;
    to_centre();
    if (view.on)
        dev_box(view.x1, view.y1, view.x2, view.y2, 0);
    return view.on;
}

void pc_draw_colour(void) { pen.colour = -1; }

void pc_draw_start(const struct pc_mode *m)
{
    now = *m;
    world.on = 0;
    whole_screen();
    to_centre();
    pen.colour = -1;
    pen.scale = 4;
    pen.angle = 0;
    first_colours();
}

int pc_draw(int keyword, int form, struct mb5_arg *a, int count, int front)
{
    int word = MB5_WORD(form), at, colour, border, error = 0, max = (1 << now.depth) - 1;
    double u = world.on ? a[0].d : a[0].n, v = world.on ? a[1].d : a[1].n;
    double u2 = world.on ? a[2].d : a[2].n, v2 = world.on ? a[3].d : a[3].n;
    long x, y, x2, y2;

    switch (keyword) {
    case MB5_K_PALETTE:
        /* four numbers are the PALETTE of AmigaBASIC */
        return count > 2 && a[2].type ? -1 : palette_command(word, a);
    case MB5_K_WINDOW:
        if (word != MB5_PLANE && word != MB5_K_SCREEN)
            return -1;
        /* fall through */
    case MB5_K_VIEW:
        return now.mode ? place(keyword, word, a) : 5;
    case MB5_K_DRAW:
        return now.mode ? draw(a[0].s, front & max) : 5;
    case MB5_K_PMAP:
        return now.mode ? place_of(keyword, a) : 5;
    case MB5_K_POINT:
        if (!now.mode)
            return 5;
        if (count == 1)
            return place_of(keyword, a);
        x = dot_x(u);
        y = dot_y(v);
        a[0].n = inside(x, y) ? dev_point(x, y) : -1;
        return 0;
    case MB5_K_PSET: case MB5_K_PRESET: case MB5_K_PAINT: at = 2; break;
    case MB5_K_CIRCLE: at = 3; break;
    case MB5_K_LINE: at = 4; break;
    case MB5_K_GET: case MB5_K_PUT: at = -1; break;
    default:
        return -1;
    }
    if (!now.mode)
        return 5;
    colour = keyword == MB5_K_PRESET ? 0 : front & max;
    if (at >= 0 && a[at].type == 'n') {
        if (a[at].n < 0 || a[at].n > max)
            return 5;
        colour = (int)a[at].n;
    }
    if ((form & MB5_STEP1) || !a[0].type) {
        u += last_x;
        v += last_y;
    }
    if (form & MB5_STEP2) {
        u2 += u;
        v2 += v;
    }
    x = dot_x(u);
    y = dot_y(v);
    style = 0xFFFF;
    switch (keyword) {
    case MB5_K_PSET: case MB5_K_PRESET:
        dot(x, y, colour);
        break;
    case MB5_K_LINE:
        if (a[5].type)
            style = (unsigned)a[5].n & 0xFFFF;
        line(word, x, y, dot_x(u2), dot_y(v2), colour);
        u = u2;
        v = v2;
        break;
    case MB5_K_CIRCLE:
        error = circle(a, x, y, colour);
        break;
    case MB5_K_PAINT:
        border = a[3].type ? (int)a[3].n : a[2].type == '$' ? front & max : colour;
        if (border < 0 || border > max)
            return 5;
        error = paint(x, y, colour, border, a[2].type == '$' ? &a[2] : NULL);
        break;
    case MB5_K_GET:
        x2 = dot_x(u2);
        y2 = dot_y(v2);
        order(&x, &x2);
        order(&y, &y2);
        return picture(keyword, 0, &a[4], x, y, x2 - x + 1, y2 - y + 1);
    case MB5_K_PUT:
        return picture(keyword, word < 0 ? MB5_K_XOR : word, &a[2], x, y, 0, 0);
    }
    if (!error) {
        last_x = u;
        last_y = v;
    }
    return error;
}
