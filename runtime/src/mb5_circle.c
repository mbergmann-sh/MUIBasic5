/*
 * MUIBasic5 - the circle of AmigaBASIC.
 *
 * Found by measuring, see tests/amigabasic/draw.bas: one eighth of a circle
 * with whole numbers, mirrored, and then made flat or narrow. An angle becomes
 * the number of points from the nearest axis.
 */
#include <math.h>
#include "mb5_circle.h"

#define PI     3.14159265358979323846

static long nearest(double d) { return (long)floor(d + 0.5); }

/* Place on the way around the circle: eighth * size + points. */
static long place(const struct mb5_circle *c, double angle)
{
    long size = c->radius + 1, minor;
    int eighth = (int)(angle / (PI / 4));

    if (eighth > 7)
        eighth = 7;
    minor = nearest(c->radius * fabs((eighth + 1) & 2 ? cos(angle) : sin(angle)));
    return eighth * size + (eighth & 1 ? size - minor : minor);
}

/* x and y of the circle become a point of the ellipse. */
static void to_screen(const struct mb5_circle *c, double *x, double *y)
{
    if (c->aspect <= 1)
        *y *= c->aspect;
    else
        *x /= c->aspect;
}

/* The point of the circle nearest to a place: there the line ends. */
struct side { long away, x, y; };

static void look(struct side *s, long away, long x, long y)
{
    away = away < 0 ? -away : away;
    if (s->away < 0 || away < s->away) {
        s->away = away;
        s->x = x;
        s->y = y;
    }
}

int mb5_circle(const struct mb5_circle *c)
{
    long x = c->radius, y = 0, error = 0, size = c->radius + 1, from = 0, to = 0, at;
    long px, py;
    struct side first = {-1, 0, 0}, last = {-1, 0, 0};
    double from_angle = fabs(c->start), to_angle = fabs(c->end), u, v;
    int i;

    if (c->radius < 0 || c->aspect < 0 || (c->arc &&
        (from_angle > (float)(2 * PI) || to_angle > (float)(2 * PI))))
        return 5;
    if (c->arc) {
        from = place(c, from_angle);
        to = place(c, to_angle);
    }
    while (y <= x) {
        for (i = 0; i < 8; i++) {
            at = i * size + (i & 1 ? size - y : y);
            u = (i + 1) & 2 ? y : x;
            v = (i + 1) & 2 ? x : y;
            to_screen(c, &u, &v);
            px = c->x + (i >= 2 && i < 6 ? -nearest(u) : nearest(u));
            py = c->y + (i < 4 ? -nearest(v) : nearest(v));
            look(&first, at - from, px, py);
            look(&last, at - to, px, py);
            if (!c->arc || (from <= to ? at >= from && at <= to : at >= from || at <= to))
                c->plot(c->ctx, px, py);
        }
        y++;
        error += 2 * y - 1;
        if (error + y >= x) {
            error -= 2 * x - 1;
            x--;
        }
    }
    if (c->arc && c->start < 0)
        c->line(c->ctx, c->x, c->y, first.x, first.y);
    if (c->arc && c->end < 0)
        c->line(c->ctx, c->x, c->y, last.x, last.y);
    return 0;
}
