/*
 * MUIBasic5 - SAY and TRANSLATE$ on a PC: only the errors, nothing to hear, and
 * texts stay as they are.
 */
#include <stdlib.h>
#include <string.h>
#include "mb5_code.h"
#include "mb5_say.h"

int say_command(int keyword, struct mb5_arg *a, int count)
{
    struct mb5_speech s;

    if (keyword == MB5_K_TRANSLATE_S) {
        a[1] = a[0];
        return 0;
    }
    if (count == 1) {
        a[0].n = 0;
        return 0;
    }
    return mb5_speech(&s, &a[1]);
}

/* For tests the letters themselves are the samples. */
int say_record(const struct mb5_arg *text, const struct mb5_speech *s,
               signed char **samples, long *count, long *rate)
{
    *samples = malloc((size_t)text->n + 1);
    if (!*samples)
        return 7;
    memcpy(*samples, text->s, (size_t)text->n);
    *count = text->n;
    *rate = s->frequency;
    return 0;
}

const char *say_hint(void) { return ""; }
void say_close(int wait) { (void)wait; }
