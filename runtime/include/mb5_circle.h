/*
 * MUIBasic5 - the circle of AmigaBASIC, without any system calls.
 */
#ifndef MB5_CIRCLE_H
#define MB5_CIRCLE_H

struct mb5_circle {
    long   x, y, radius;
    double start, end;      /* -2 pi to 2 pi; negative: with a line */
    int    arc;             /* start and end count */
    double aspect;
    void (*plot)(void *ctx, long x, long y);
    void (*line)(void *ctx, long x1, long y1, long x2, long y2);
    void  *ctx;
};

/* Returns an error number. */
int mb5_circle(const struct mb5_circle *c);

#endif
