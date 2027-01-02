/*
 * MUIBasic5 - the objects of OBJECT.SHAPE and how they move and collide.
 *
 * All rules were found out with obj1.bas to obj4.bas and objects.bas in the
 * original (tests/amigabasic). One difference: negative speeds that are no
 * multiple of 10 are a little slower there.
 */
#include <stdlib.h>
#include <string.h>
#include "mb5_object.h"

#define QUEUE  16
#define HEADER 26
#define BIGGEST 1024

static struct { long a, b, window; } queue[QUEUE];
static int queued;

static unsigned long number(const char *s, int bytes)
{
    unsigned long n = 0;

    while (bytes--)
        n = n << 8 | (unsigned char)*s++;
    return n;
}

long mb5_dots(long tenths)
{
    return tenths >= 0 ? tenths / 10 : -((9 - tenths) / 10);
}

struct mb5_object *mb5_object_find(const struct mb5_objects *all, long id)
{
    struct mb5_object *o;

    for (o = all->first; o && o->id != id; o = o->next)
        ;
    return o;
}

void mb5_object_close(struct mb5_objects *all, struct mb5_object *o)
{
    struct mb5_object **at;

    for (at = &all->first; *at && *at != o; at = &(*at)->next)
        ;
    if (*at)
        *at = o->next;
    free(o->image);
    free(o);
}

/* The data: see "Aufbau der Objektdaten" in the manual, page 7-10. Flags: 1
 * sprite, 2 with its own mask for collisions, 4 with a mask for drawing. */
static struct mb5_object *read_shape(const char *s, long length)
{
    unsigned long width, height, depth, flags;
    struct mb5_object *o;
    long plane, need, i, k;

    if (length < HEADER)
        return NULL;
    depth = number(s + 8, 4);
    width = number(s + 12, 4);
    height = number(s + 16, 4);
    flags = number(s + 20, 2);
    if (!depth || depth > 5 || !width || width > BIGGEST || !height || height > BIGGEST)
        return NULL;
    plane = (long)((width + 15) / 16 * 2 * height);
    need = HEADER + plane * (long)(depth + !!(flags & 4) + !!(flags & 2));
    if (length < need + (flags & 1 ? 6 : 0))
        return NULL;
    o = calloc(1, sizeof *o);
    if (!o)
        return NULL;
    o->width = (int)width;
    o->height = (int)height;
    o->depth = (int)depth;
    o->row = plane / o->height;
    o->pick = (unsigned)number(s + 22, 2);
    o->onoff = (unsigned)number(s + 24, 2);
    o->image = malloc((size_t)(plane * (o->depth + 1)));
    if (!o->image) {
        free(o);
        return NULL;
    }
    memcpy(o->image, s + HEADER, (size_t)(plane * o->depth));
    o->mask = o->image + plane * o->depth;
    if (flags & 2) {
        memcpy(o->mask, s + need - plane, (size_t)plane);
    } else {
        memset(o->mask, 0, (size_t)plane);
        for (k = 0; k < o->depth; k++)
            for (i = 0; i < plane; i++)
                o->mask[i] |= o->image[k * plane + i];
    }
    if (flags & 1) {
        o->sprite = 1;
        for (i = 0; i < 3; i++)
            o->colour[i] = (unsigned short)number(s + need + 2 * i, 2);
    }
    return o;
}

static struct mb5_object *copy(const struct mb5_object *from)
{
    struct mb5_object *o = malloc(sizeof *o);
    size_t size = (size_t)(from->row * from->height * (from->depth + 1));

    if (!o)
        return NULL;
    *o = *from;
    o->image = malloc(size);
    if (!o->image) {
        free(o);
        return NULL;
    }
    memcpy(o->image, from->image, size);
    o->mask = o->image + (from->mask - from->image);
    return o;
}

int mb5_object_shape(struct mb5_objects *all, long id, const char *data, long length,
                     const struct mb5_object *other)
{
    struct mb5_object *o, *old, **at;

    if (id < 1 || (!data && !other))
        return 5;
    o = data ? read_shape(data, length) : copy(other);
    if (!o)
        return 5;
    o->id = id;
    o->x = o->y = o->vx = o->vy = o->ax = o->ay = 0;
    o->on = o->started = o->priority = 0;
    o->me = o->hit = 0xFFFF;
    o->last = 0;
    o->picture = NULL;
    o->next = NULL;
    old = mb5_object_find(all, id);
    if (old)
        mb5_object_close(all, old);
    for (at = &all->first; *at; at = &(*at)->next)
        ;
    *at = o;
    return 0;
}

/* ------------------------------------------------------- collisions --- */

long mb5_collision(long id)
{
    long found;
    int i;

    if (id <= 0)
        return !queued ? 0 : id ? queue[0].window : queue[0].a;
    for (i = 0; i < queued; i++)
        if (queue[i].a == id || queue[i].b == id) {
            found = queue[i].a == id ? queue[i].b : queue[i].a;
            queued--;
            memmove(queue + i, queue + i + 1, (size_t)(queued - i) * sizeof *queue);
            return found;
        }
    return 0;
}

void mb5_no_collisions(void)
{
    queued = 0;
}

static void note(long window, long a, long b)
{
    if (queued < QUEUE) {
        queue[queued].a = a;
        queue[queued].b = b;
        queue[queued++].window = window;
    }
}

static int dot(const struct mb5_object *o, long x, long y)
{
    return o->mask[y * o->row + x / 8] >> (7 - x % 8) & 1;
}

static int touch(const struct mb5_object *a, const struct mb5_object *b)
{
    long ax = mb5_dots(a->x), ay = mb5_dots(a->y);
    long dx = mb5_dots(b->x) - ax, dy = mb5_dots(b->y) - ay;
    long left = dx > 0 ? dx : 0, top = dy > 0 ? dy : 0, x, y;
    long right = dx + b->width < a->width ? dx + b->width : a->width;
    long bottom = dy + b->height < a->height ? dy + b->height : a->height;

    for (y = top; y < bottom; y++)
        for (x = left; x < right; x++)
            if (dot(a, x, y) && dot(b, x - dx, y - dy))
                return 1;
    return 0;
}

static int border(const struct mb5_objects *all, const struct mb5_object *o)
{
    long x = mb5_dots(o->x), y = mb5_dots(o->y);

    return y < all->top ? MB5_TOP : y + o->height - 1 > all->bottom ? MB5_BOTTOM
         : x < all->left ? MB5_LEFT : x + o->width - 1 > all->right ? MB5_RIGHT : 0;
}

/* Is a the first of both? The mask of the upper one (of the left one in the
 * same line) decides together with the hit mask of the other. */
static int before(const struct mb5_object *a, const struct mb5_object *b)
{
    long ay = mb5_dots(a->y), by = mb5_dots(b->y);

    return ay < by || (ay == by && mb5_dots(a->x) <= mb5_dots(b->x));
}

int mb5_object_step(struct mb5_objects *all)
{
    struct mb5_object *o, *k, *a, *b;
    int found = 0, side;

    for (o = all->first; o; o = o->next) {
        if (!o->on || !o->started)
            continue;
        o->vx += o->ax;
        o->vy += o->ay;
        o->x += o->vx;
        o->y += o->vy;
    }
    for (o = all->first; o; o = o->next) {
        if (!o->on)
            continue;
        side = o->started && o->hit & 1 ? border(all, o) : 0;
        /* nothing is hit twice in a row */
        if (side && o->last != side) {
            note(all->window, o->id, side);
            o->last = side;
            o->started = 0;
            found = 1;
        }
        for (k = o->next; k; k = k->next) {
            if (!k->on || (!o->started && !k->started) ||
                (o->last == k->id && k->last == o->id))
                continue;
            a = before(o, k) ? o : k;
            b = a == o ? k : o;
            if (!(a->me & b->hit) || !touch(a, b))
                continue;
            note(all->window, a->id, b->id);
            a->last = b->id;
            b->last = a->id;
            a->started = b->started = 0;
            found = 1;
        }
    }
    return found;
}
