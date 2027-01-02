/*
 * MUIBasic5 - windows on the Workbench with colours of their own, see shadow.c.
 */
#ifndef MB5_SHADOW_H
#define MB5_SHADOW_H

#include <intuition/intuition.h>

#define SHADOW_PLANES  2
#define SHADOW_COLOURS 4

struct shadow {
    struct Layer_Info *info;
    struct Layer      *layer;           /* NULL: the program draws in the window */
    struct BitMap      bits;
    PLANEPTR           memory;
    ULONG              size;
    WORD               width, height;   /* of the memory */
    WORD               left, top, right, bottom;    /* drawn, not shown yet */
};

extern struct Library *LayersBase;

/* The four colours: first those of the screen, or the classic ones. */
void sh_begin(struct Screen *s, int classic);
void sh_end(void);
void sh_colour(int n, unsigned rgb);    /* 4 bits each */
unsigned sh_rgb(int n);
int  sh_nearest(unsigned rgb);          /* the one that is most like it */

/* Memory for a window up to this size; what is in the window is copied. */
int  sh_open(struct shadow *s, struct Window *w, long width, long height);
void sh_close(struct shadow *s);
/* After the user has changed the size of the window. */
void sh_fit(struct shadow *s, struct Window *w);
void sh_touch(struct shadow *s, long x1, long y1, long x2, long y2);
void sh_all(struct shadow *s);
/* only in clip, if that is not NULL */
void sh_show(struct shadow *s, struct Window *w, struct Region *clip);
int  sh_waits(const struct shadow *s);

#endif
