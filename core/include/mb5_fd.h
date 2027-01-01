/*
 * MUIBasic5 - makes the .bmap file of a library, as LIBRARY needs it, from its
 * .fd file (AmigaOS 1.3 to 3.2).
 */
#ifndef MB5_FD_H
#define MB5_FD_H

struct mb5_fd {
    unsigned char *map;         /* to be freed by the caller */
    long           size;
    int            routines;
    int            left_out;    /* BASIC cannot load their registers */
    long           line;        /* of a mistake */
};

/* text has length bytes. left_out() gets the name of each routine that needs a5,
 * a6 or more than one register for an argument; it may be NULL. Returns an error
 * number: 0, 7, or 2 with the line in fd->line. */
int mb5_fd_convert(const char *text, long length, struct mb5_fd *fd,
                   void (*left_out)(const char *name));

#endif
