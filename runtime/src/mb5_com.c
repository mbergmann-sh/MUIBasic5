/*
 * MUIBasic5 - the name after COM1:. What is taken was measured with dev1.bas:
 * parts at the end may be missing, others may not be empty.
 */
#include <string.h>
#include "mb5_com.h"

static long digits(const char **p)
{
    long n = -1;

    for (; **p >= '0' && **p <= '9' && n < 100000; ++*p)
        n = (n < 0 ? 0 : n * 10) + **p - '0';
    return n;
}

int mb5_com_name(struct mb5_com *c, const char *rest)
{
    static const short rate[] = {150, 300, 600, 1200, 1800, 2400, 3600, 4800, 7200, 9600, 19200};
    unsigned i;

    memset(c, 0, sizeof *c);
    if (!*rest)
        return 0;
    c->baud = digits(&rest);
    for (i = 0; i < sizeof rate / sizeof *rate && rate[i] != c->baud; i++)
        ;
    if (i == sizeof rate / sizeof *rate)
        return 64;
    if (*rest == ',') {
        c->parity = *++rest & 0xDF;
        if (c->parity != 'N' && c->parity != 'E' && c->parity != 'O')
            return 64;
        if (*++rest == ',') {
            rest++;
            c->data = (int)digits(&rest);
            if (c->data < 5 || c->data > 8)
                return 64;
            if (*rest == ',') {
                rest++;
                c->stop = (int)digits(&rest);
                if (c->stop < 1 || c->stop > 2)
                    return 64;
            }
        }
    }
    return *rest ? 64 : 0;
}
