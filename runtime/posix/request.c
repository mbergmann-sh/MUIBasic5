/*
 * MUIBasic5 - requesters in the terminal: a line is the answer.
 */
#include <stdio.h>
#include <string.h>
#include "mb5_code.h"
#include "mb5_request.h"

int req_command(int keyword, struct mb5_arg *arg, int count)
{
    static char line[1024];
    int got;

    if (keyword == MB5_K_MSGBOX) {
        printf("[%s] <%s>", arg[0].s, arg[1].s);
        if (count > 2)
            printf(" <%s>", arg[2].s);
    } else {
        printf("[%s]", arg[0].s);
    }
    putchar('\n');
    fflush(stdout);
    got = fgets(line, sizeof line, stdin) != NULL;
    if (!got)
        line[0] = '\0';
    line[strcspn(line, "\r\n")] = '\0';
    if (keyword == MB5_K_MSGBOX) {               /* the text of the second button */
        arg[0].n = count > 2 && got && !strcmp(line, arg[2].s) ? 0 : -1;
        return 0;
    }
    if (!got && keyword != MB5_K_FILEBOX_S && count > 2 && arg[2].type)
        snprintf(line, sizeof line, "%s", arg[2].s);
    arg[0].s = line;
    arg[0].n = (long)strlen(line);
    return 0;
}
