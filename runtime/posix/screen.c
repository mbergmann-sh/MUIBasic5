/*
 * MUIBasic5 - no windows on a PC, and in the runtime for tests with vamos.
 */
#include <stddef.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include "mb5_pcdraw.h"
#include "mb5_screen.h"
#include "mb5_sys.h"

const char *scr_title;

int scr_graphic(int keyword, int form, struct mb5_arg *arg, int count)
{
    (void)keyword;
    (void)form;
    (void)arg;
    (void)count;
    return -1;
}

int  scr_active(void) { return 0; }
void scr_write(const char *s, long length) { (void)s; (void)length; }
int  scr_key(int wait) { (void)wait; return -1; }
long scr_read_line(char *buffer, long size) { (void)buffer; (void)size; return -1; }

/* ------------------------------------------------------------- timer --- */

static double every, next;
static int again;

static double now(void)
{
    return sys_clock(NULL, NULL, NULL);          /* wrong at midnight */
}

int scr_poll(void)
{
    double t;

    again = 0;
    if (every <= 0 || (t = now()) < next)
        return 0;
    next = next + every > t ? next + every : t + every;
    return MB5_ON_TIMER;
}

void scr_event(int keyword, double seconds)
{
    if (!keyword) {
        again = 1;
        return;
    }
    every = seconds;
    next = now() + seconds;
}

void scr_sleep(void)
{
    while (every > 0 && !again && now() < next)
        ;
}

void scr_close(int wait) { (void)wait; }

int scr_console(int keyword, const long *arg, int count)
{
    (void)keyword;
    (void)arg;
    (void)count;
    return 0;
}
void scr_changed(void) {}

/* ------------------------------------------------- the screen of a PC --- */

/* Nobody sees it, but graphics are there for POINT, GET and the tests. With
 * MB5_PICTURE=file the last picture is written as PPM. Letters are blocks. */
static struct pc_mode mode;
static unsigned char *dots;
static unsigned char colour[256][3];

static void save(void);

int dev_open(const struct pc_mode *m)
{
    save();
    mode = *m;
    dots = m->mode ? calloc((size_t)m->width, (size_t)m->height) : NULL;
    return 0;
}

static void save(void)
{
    const char *name = getenv("MB5_PICTURE");
    FILE *f = dots && name ? fopen(name, "wb") : NULL;
    long i;

    if (f) {
        fprintf(f, "P6\n%d %d\n255\n", mode.width, mode.height);
        for (i = 0; i < (long)mode.width * mode.height; i++)
            fwrite(colour[dots[i]], 1, 3, f);
        fclose(f);
    }
    free(dots);
    dots = NULL;
}

void dev_close(void) { save(); }

static unsigned char *dot(long x, long y)
{
    return dots && x >= 0 && y >= 0 && x < mode.width && y < mode.height
         ? dots + y * mode.width + x : NULL;
}

void dev_plot(long x, long y, int c)
{
    if (dot(x, y))
        *dot(x, y) = (unsigned char)c;
}

int dev_point(long x, long y) { return dot(x, y) ? *dot(x, y) : -1; }

void dev_box(long x1, long y1, long x2, long y2, int c)
{
    long x;

    for (; y1 <= y2; y1++)
        for (x = x1; x <= x2; x++)
            dev_plot(x, y1, c);
}

void dev_line(long x1, long y1, long x2, long y2, int c)
{
    long dx = labs(x2 - x1), dy = labs(y2 - y1), error = dx - dy, twice;

    for (;;) {
        dev_plot(x1, y1, c);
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

/* Line by line; seen has a bit for each dot, todo places where a line begins. */
static int is_free(const unsigned char *seen, long at, int border)
{
    return dots[at] != border && !(seen[at >> 3] >> (at & 7) & 1);
}

int dev_paint(long x, long y, int c, int border)
{
    long wide = mode.width, *todo = NULL, *more, room = 0, count = 0, at, from, to, k, i;
    unsigned char *seen = dots ? calloc((size_t)wide * (size_t)mode.height / 8 + 1, 1) : NULL;
    int side, good = seen != NULL;

    if (!dots)
        return 1;
    at = y * wide + x;
    for (;;) {
        if (good && is_free(seen, at, border)) {
            for (from = at; from % wide && is_free(seen, from - 1, border); from--)
                ;
            for (to = at; (to + 1) % wide && is_free(seen, to + 1, border); to++)
                ;
            for (i = from; i <= to; i++) {
                dots[i] = (unsigned char)c;
                seen[i >> 3] |= (unsigned char)(1 << (i & 7));
            }
            for (side = -1; side < 2 && good; side += 2)
                for (i = from; i <= to; i++) {
                    k = i + side * wide;
                    if (k < 0 || k >= wide * mode.height || !is_free(seen, k, border) ||
                        (i > from && is_free(seen, k - 1, border)))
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
    free(seen);
    free(todo);
    return good;
}

int dev_get(long x, long y, long width, long height, unsigned char *to)
{
    long i;

    for (i = 0; dots && i < width * height; i++)
        to[i] = *dot(x + i % width, y + i / width);
    return 1;
}

int dev_put(long x, long y, long width, long height, const unsigned char *from, int action)
{
    int max = (1 << mode.depth) - 1, old;
    long i;

    for (i = 0; dots && i < width * height; i++) {
        old = dev_point(x + i % width, y + i / width);
        dev_plot(x + i % width, y + i / width,
                 action == MB5_K_PSET ? from[i] : action == MB5_K_PRESET ? ~from[i] & max
                 : action == MB5_K_AND ? from[i] & old : action == MB5_K_OR ? from[i] | old
                 : from[i] ^ old);
    }
    return 1;
}

void dev_colour(int number, int red, int green, int blue)
{
    colour[number & 255][0] = (unsigned char)red;
    colour[number & 255][1] = (unsigned char)green;
    colour[number & 255][2] = (unsigned char)blue;
}

void dev_text(int column, int row, const unsigned char *s, int count, int front, int back)
{
    int high = mode.mode ? mode.height / mode.rows : 0, y = row * high;

    for (; dots && count; count--, column++, s++) {
        dev_box(column * 8L, y, column * 8L + 7, y + high - 1, back);
        if (*s != ' ')
            dev_box(column * 8L + 1, y + 1, column * 8L + 6, y + high - 2, front);
    }
}

void dev_scroll(int from, int to, int back)
{
    int high = mode.mode ? mode.height / mode.rows : 0;
    size_t line = (size_t)mode.width * (size_t)high;

    if (!dots)
        return;
    memmove(dots + (size_t)from * line, dots + (size_t)(from + 1) * line,
            (size_t)(to - from - 1) * line);
    dev_box(0, (to - 1L) * high, mode.width - 1, (long)to * high - 1, back);
}

void dev_clear(int back) { dev_box(0, 0, mode.width - 1, mode.height - 1, back); }
void dev_cursor(int column, int row) { (void)column, (void)row; }
void dev_beep(void) {}

int dev_key(int wait)
{
    int c = sys_key(wait);

    return c > -2 ? c : wait ? getchar() : -1;
}

int dev_wait(double seconds)
{
    double end = now() + seconds;

    while (now() < end)
        ;
    return 1;
}
