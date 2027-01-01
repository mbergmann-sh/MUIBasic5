/*
 * MUIBasic5 - SAY and TRANSLATE$ on a PC: only the errors, nothing to hear, and
 * texts stay as they are.
 */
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

const char *say_hint(void) { return ""; }
void say_close(int wait) { (void)wait; }
