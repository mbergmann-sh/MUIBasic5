/*
 * MUIBasic5 - OPEN "COM1:baud,parity,data,stop". runtime/src/mb5_com.c reads the
 * name, runtime/amiga/com.c has serial.device.
 */
#ifndef MB5_COM_H
#define MB5_COM_H

struct mb5_com {
    long baud;              /* 0: as in the preferences */
    int  parity;            /* N, E, O; 0 as in the preferences */
    int  data, stop;        /* bits; 0 as in the preferences */
    /* SERIAL OPEN of ACE; for COM1: all of these are 0 */
    int  own;               /* not shared, and the rest counts */
    int  wires, xon, fast;
    long unit, size;
    char device[108];
};

/* rest is what follows COM1: in the name. Returns 0 or 64, a wrong name. */
int  mb5_com_name(struct mb5_com *c, const char *rest);

void *com_open(const struct mb5_com *c);        /* NULL: not possible */
long  com_waiting(void *com);                   /* characters received */
long  com_lines(void *com);                     /* state of the lines, see io_Status */
long  com_read(void *com, char *to, long size); /* waits; 0 after Ctrl-C */
int   com_write(void *com, const char *s, long length);
void  com_close(void *com);

#endif
