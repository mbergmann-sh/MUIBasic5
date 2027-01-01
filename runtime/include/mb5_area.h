/*
 * MUIBasic5 - shapes of AREAFILL: what is far outside the window is cut off.
 */
#ifndef MB5_AREA_H
#define MB5_AREA_H

enum {
    MB5_POINTS = 20,                    /* the most AREA keeps */
    MB5_CORNERS = MB5_POINTS * 8,       /* room for the result, to spare */
    MB5_MARGIN = 8                      /* so far outside corners can still be */
};

/* Cuts the shape to the window and a margin around it; the same dots inside the
 * window get filled. The system fills into memory of the size of the window and
 * writes beyond its end if a shape is larger. from and to are n corners (x, y).
 * Returns the number of new corners, 0 if nothing is left. */
int mb5_area_clip(short (*from)[2], int n, short (*to)[2], int width, int height);

#endif
