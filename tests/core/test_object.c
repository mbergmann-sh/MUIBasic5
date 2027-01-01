/* Objects against the results of obj1.bas, obj2.bas, obj3.bas and objects.bas in
 * the original (tests/amigabasic/original). */
#include <stdio.h>
#include <string.h>
#include "mb5_object.h"

static int good, wrong;

static void check(const char *name, long want, long got)
{
    if (want == got) {
        good++;
        return;
    }
    wrong++;
    printf("%s: wanted %ld, got %ld\n", name, want, got);
}

static char data[200];

static long shape(unsigned one, unsigned two, int flags)
{
    static const char head[26] = {0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 2, 0, 0, 0, 16,
                                  0, 0, 0, 8, 0, 24, 0, 3, 0, 0};
    long n = 26;
    int i;

    memcpy(data, head, 26);
    data[21] = (char)flags;
    for (i = 0; i < 16; i++) {
        data[n++] = (char)((i < 8 ? one : two) >> 8);
        data[n++] = (char)(i < 8 ? one : two);
    }
    return n;
}

static struct mb5_objects all;
static struct mb5_object *a, *b;

static void fresh(unsigned one, unsigned two)
{
    while (all.first)
        mb5_object_close(&all, all.first);
    mb5_no_collisions();
    all.window = 2;
    all.left = all.top = 0;
    all.right = 300;
    all.bottom = 120;
    check("shape", 0, mb5_object_shape(&all, 1, data, shape(one, two, 24), NULL));
    check("shape", 0, mb5_object_shape(&all, 2, data, shape(0xFFFF, 0xFFFF, 24), NULL));
    a = mb5_object_find(&all, 1);
    b = mb5_object_find(&all, 2);
}

static void place(long x, long vx)
{
    a->x = x * 10;
    a->y = b->y = 200;
    b->x = 600;
    a->vx = vx;
    a->on = b->on = a->started = b->started = 1;
}

static int steps(int n)
{
    int found = 0;

    while (n--)
        found += mb5_object_step(&all);
    return found;
}

int main(void)
{
    static const struct { unsigned one, two; long x; } dots[] = {
        {0xFFFF, 0xFFFF, 45}, {0xFFFF, 0xFF00, 45}, {0xFF00, 0xFFFF, 45},
        {0x0F00, 0xF000, 53}, {0xF000, 0, 57}, {0, 0xF000, 57}};
    static const struct { unsigned me1, hit1, me2, hit2; long x, first; } hits[] = {
        {2, 0, 0, 2, 46, 1}, {2, 0, 2, 0, 90, 0}, {0, 2, 2, 0, 62, 2},
        {2, 2, 2, 2, 46, 1}, {2, 2, 4, 4, 90, 0}};
    static const struct { int clip; long vx, vy, x, y, side; } sides[] = {
        {0, 70, 0, 289, 50, -4}, {0, -70, 0, -5, 50, -2}, {0, 0, 70, 100, 120, -3},
        {0, 0, -70, 100, -6, -1}, {0, 70, 70, 170, 120, -3}, {1, 70, 0, 149, 50, -4},
        {1, -70, 0, 58, 50, -2}, {1, 0, 70, 100, 85, -3}, {1, 0, -70, 100, 29, -1},
        {1, 70, 70, 135, 85, -3}};
    unsigned i;
    int n;

    for (i = 0; i < sizeof dots / sizeof *dots; i++) {
        fresh(dots[i].one, dots[i].two);
        place(30, 10);
        steps(40);
        check("planes", dots[i].x, mb5_dots(a->x));
        check("COLLISION(0)", 1, mb5_collision(0));
        check("COLLISION(-1)", 2, mb5_collision(-1));
        check("COLLISION(1)", 2, mb5_collision(1));
        check("empty", 0, mb5_collision(2));
    }
    for (i = 0; i < sizeof hits / sizeof *hits; i++) {
        fresh(0xFFFF, 0xFFFF);
        a->me = hits[i].me1;
        a->hit = hits[i].hit1;
        b->me = hits[i].me2;
        b->hit = hits[i].hit2;
        place(30, 40);
        steps(15);
        check("hit", hits[i].x, mb5_dots(a->x));
        check("first", hits[i].first, mb5_collision(0));
        check("partner", hits[i].first ? 2 : 0, mb5_collision(1));
    }
    /* again and again */
    fresh(0xFFFF, 0xFFFF);
    place(30, 40);
    check("one collision", 1, steps(25));
    check("stops", 46, mb5_dots(a->x));
    check("speed", 40, a->vx);
    a->started = 1;
    check("goes on", 0, steps(10));
    check("through it", 86, mb5_dots(a->x));
    place(30, 40);
    check("not twice", 0, steps(15));
    check("passes", 90, mb5_dots(a->x));
    fresh(0xFFFF, 0xFFFF);                       /* turn: 2, -2, 2, -2 ... */
    place(30, 80);
    for (n = i = 0; i < 80; i++)
        if (mb5_object_step(&all)) {
            check("turn", n++ & 1 ? -2 : 2, mb5_collision(1));
            check("where", n & 1 ? 46 : -2, mb5_dots(a->x));
            a->vx = -a->vx;
            a->started = b->started = 1;
        }
    check("turns", 1, n >= 13);
    for (i = 0; i < sizeof sides / sizeof *sides; i++) {
        fresh(0xFFFF, 0xFFFF);
        b->on = 0;
        if (sides[i].clip) {
            all.left = 60;
            all.top = 30;
            all.right = 160;
            all.bottom = 90;
        }
        a->x = 1000;
        a->y = 500;
        a->vx = sides[i].vx;
        a->vy = sides[i].vy;
        a->on = a->started = 1;
        check("one border", 1, steps(40));
        check("border x", sides[i].x, mb5_dots(a->x));
        check("border y", sides[i].y, mb5_dots(a->y));
        check("side", sides[i].side, mb5_collision(1));
    }
    fresh(0xFFFF, 0xFFFF);                       /* objects.bas */
    all.right = 617;
    b->on = 0;
    a->x = 700;
    a->vx = 20;
    a->ax = 10;
    a->on = a->started = 1;
    steps(10);
    check("AX", 145, mb5_dots(a->x));
    steps(7);
    check("AX", 257, mb5_dots(a->x));
    a->vx = 100;
    steps(30);
    check("AX", 608, mb5_dots(a->x));
    check("VX", 280, a->vx);
    check("no data", 5, mb5_object_shape(&all, 1, "abc", 3, NULL));
    check("id 0", 5, mb5_object_shape(&all, 0, data, shape(1, 1, 24), NULL));
    check("sprite without colours", 5, mb5_object_shape(&all, 1, data, shape(1, 1, 25), NULL));
    check("copy", 0, mb5_object_shape(&all, 7, NULL, 0, a));
    check("where", 0, mb5_object_find(&all, 7)->x);
    while (all.first)
        mb5_object_close(&all, all.first);
    printf("objects: %d good, %d wrong\n", good, wrong);
    return wrong != 0;
}
