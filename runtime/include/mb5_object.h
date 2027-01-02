/*
 * MUIBasic5 - the objects of OBJECT.SHAPE and how they move and collide.
 * No system calls: runtime/amiga/screen.c draws them.
 */
#ifndef MB5_OBJECT_H
#define MB5_OBJECT_H

/* What an object can hit besides others. */
enum { MB5_TOP = -1, MB5_LEFT = -2, MB5_BOTTOM = -3, MB5_RIGHT = -4 };

struct mb5_object {
    struct mb5_object *next;            /* in the order of definition */
    long           id;
    long           x, y;                /* tenths of a dot */
    long           vx, vy, ax, ay;      /* dots per second; added to them ten
                                           times per second */
    int            on, started;
    unsigned       me, hit;             /* masks of OBJECT.HIT */
    int            priority;
    unsigned       pick, onoff;         /* OBJECT.PLANES */
    long           last;                /* what it has hit last, or 0 */
    /* the picture, as in the data of OBJECT.SHAPE */
    int            width, height, depth, sprite;
    long           row;                 /* bytes per line */
    unsigned char *image;               /* depth planes, then the mask */
    unsigned char *mask;                /* one bit per dot, for collisions */
    unsigned short colour[3];           /* of a sprite */
    void          *picture;             /* for the one who draws */
};

/* All of a window. */
struct mb5_objects {
    struct mb5_object *first;
    long               window;
    long               left, top, right, bottom;     /* OBJECT.CLIP */
};

/* Where a dot is, rounded down. */
long mb5_dots(long tenths);

struct mb5_object *mb5_object_find(const struct mb5_objects *all, long id);

/* OBJECT.SHAPE with data, or with another object. Replaces an old one of that
 * number; that must not be drawn any more, picture is not touched. Returns an
 * error number. */
int  mb5_object_shape(struct mb5_objects *all, long id, const char *data, long length,
                      const struct mb5_object *other);
void mb5_object_close(struct mb5_objects *all, struct mb5_object *o);

/* A tenth of a second. Returns 1 if there is a new collision. */
int  mb5_object_step(struct mb5_objects *all);

/* The function COLLISION. */
long mb5_collision(long id);
void mb5_no_collisions(void);

#endif
