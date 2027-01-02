/*
 * MUIBasic5 - channels of MESSAGE and SERIAL, as in the manual of ACE.
 */
#include <stdlib.h>
#include <string.h>
#include "mb5_com.h"
#include "mb5_port.h"

#define CHANNELS 256

static void *message[CHANNELS];
static struct port {
    void          *com;
    struct mb5_com set;
} *serial[CHANNELS];
static char *buffer;

static int upper(int c) { return c >= 'a' && c <= 'z' ? c - 32 : c; }

static int message_command(int word, struct mb5_arg *a)
{
    void **m = &message[a[0].n];
    int mode;

    if (word == MB5_K_OPEN) {
        mode = upper((unsigned char)a[2].s[0]);
        if (*m || !a[1].n || (mode != 'R' && mode != 'W'))
            return 400;
        *m = msg_open(a[1].s, mode == 'R');
        return *m ? 0 : 400;
    }
    if (!*m)
        return 405;
    switch (word) {
    case MB5_K_READ:
        a[2].s = msg_read(*m, &a[2].n);
        return a[2].s ? 0 : 402;
    case MB5_K_WRITE:
        return msg_write(*m, a[1].s, a[1].n) ? 0 : 403;
    case MB5_K_WAIT:
        msg_wait(*m);
        break;
    case MB5_K_CLEAR:
        msg_clear(*m);
        break;
    default:
        msg_close(*m);
        *m = NULL;
    }
    return 0;
}

/* Parity, data bits, stop bits; then in any order 3 or 7, X, S, F. */
static int set_up(struct mb5_com *c, const struct mb5_arg *a)
{
    const char *s = a[3].s;

    memset(c, 0, sizeof *c);
    c->unit = a[1].n;
    c->baud = a[2].n;
    c->size = a[4].type == 'n' ? a[4].n : 512;
    if (a[3].n < 3 || c->baud < 110 || c->baud > 292000 || c->unit < 0 || c->size < 1 ||
        (a[5].type && a[5].n >= (long)sizeof c->device))
        return 0;
    if (a[5].type)
        strcpy(c->device, a[5].s);
    c->parity = upper((unsigned char)*s++);
    if (!strchr("NEOMS", c->parity))
        c->parity = 'N';
    c->data = *s++ - '0';
    c->stop = *s++ - '0';
    c->wires = 7;
    c->own = 1;
    for (; *s; s++)
        switch (upper((unsigned char)*s)) {
        case '3': c->wires = 3; break;
        case 'X': c->xon = 1; break;
        case 'S': c->own = 0; break;
        case 'F': c->fast = 1; break;
        }
    return c->data >= 5 && c->data <= 8 && c->stop >= 1 && c->stop <= 2;
}

static int serial_command(int word, struct mb5_arg *a)
{
    struct port **p = &serial[a[0].n], *s = *p;
    long n = a[word == MB5_K_READ ? 1 : 2].n;

    if (word == MB5_K_OPEN) {
        s = *p ? NULL : malloc(sizeof *s);
        if (!s || !set_up(&s->set, a) || !(s->com = com_open(&s->set))) {
            free(s);
            return 300;
        }
        *p = s;
        return 0;
    }
    if (!s)
        return 304;
    switch (word) {
    case MB5_K_READ:
        free(buffer);
        buffer = n < 0 || n > 0x7FFFFF ? NULL : malloc((size_t)n + 1);
        if (!buffer)
            return 302;
        a[2].n = n ? com_read(s->com, buffer, n) : 0;
        buffer[a[2].n] = 0;
        a[2].s = buffer;
        return a[2].n == n ? 0 : 302;
    case MB5_K_WRITE:
        if (n < 0 || n > a[1].n)
            n = a[1].n;
        return !n || com_write(s->com, a[1].s, n) ? 0 : 303;
    case MB5_K_CLOSE:
        com_close(s->com);
        free(s);
        *p = NULL;
        return 0;
    }
    switch (a[1].n) {
    case 0:  n = com_waiting(s->com); break;
    case 1:  n = s->set.unit; break;
    case 2:  n = s->set.baud; break;
    case 3:  n = s->set.parity; break;
    case 4:  n = s->set.data; break;
    case 5:  n = s->set.stop; break;
    case 6:  n = s->set.wires; break;
    case 7:  n = s->set.xon; break;
    case 8:  n = !s->set.own; break;
    case 9:  n = s->set.fast; break;
    case 10: n = s->set.size; break;
    case 11: n = (long)(*s->set.device ? s->set.device : "serial.device"); break;
    case 12: n = com_lines(s->com); break;
    default: return 302;
    }
    a[0].n = n;
    return 0;
}

int port_command(int keyword, int word, struct mb5_arg *a)
{
    if (a[0].n < 1 || a[0].n >= CHANNELS)
        return keyword == MB5_K_MESSAGE ? 405 : 304;
    return keyword == MB5_K_MESSAGE ? message_command(word, a) : serial_command(word, a);
}

void port_close(void)
{
    int i;

    for (i = 0; i < CHANNELS; i++) {
        if (message[i])
            msg_close(message[i]);
        message[i] = NULL;
        if (serial[i]) {
            com_close(serial[i]->com);
            free(serial[i]);
        }
        serial[i] = NULL;
    }
    free(buffer);
    buffer = NULL;
}
