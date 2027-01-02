/*
 * MUIBasic5 - test of the assembler: every line of the file has a processor, a
 * source (\n is a new line) and the bytes that vasm makes of it, or ! and a part
 * of the message.
 */
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include "mb5_asm.h"

int main(int argc, char **argv)
{
    static char text[4096], got[8192];
    char *source, *want, *p, *q;
    struct mb5_machine m;
    struct mb5_asm_text t;
    int good = 0, wrong = 0, line = 0, cpu, ok, fpu;
    long i;
    FILE *f = argc > 1 ? fopen(argv[1], "rb") : NULL;

    if (!f)
        return 20;
    while (fgets(text, sizeof text, f)) {
        line++;
        text[strcspn(text, "\r\n")] = '\0';
        if (!*text || *text == '*')
            continue;
        source = strchr(text, '\t');
        want = source ? strchr(source + 1, '\t') : NULL;
        if (!want) {
            printf("line %d is not complete\n", line);
            return 20;
        }
        *source++ = *want++ = '\0';
        fpu = text[strlen(text) - 1] == 'f';
        cpu = atoi(text);
        for (p = q = source; *p; p++)
            if (*p == '\\' && p[1] == 'n') {
                *q++ = '\n';
                p++;
            } else {
                *q++ = *p;
            }
        *q = '\0';
        memset(&m, 0, sizeof m);
        memset(&t, 0, sizeof t);
        t.text = source;
        t.length = (long)strlen(source);
        t.line = 1;
        ok = mb5_assemble(&m, &t, 1, cpu, fpu) && mb5_link(&m);
        *got = '\0';
        if (ok)
            for (i = 0; i < m.size && i < 4000; i++)
                sprintf(got + 2 * i, "%02X", m.data[i]);
        else
            snprintf(got, sizeof got, "!%d %s", m.line, m.message);
        /* the block ends at a multiple of 4 */
        if (*want == '!' ? ok || !strstr(got, want + 1)
                         : !ok || strncmp(got, want, strlen(want)) ||
                           strspn(got + strlen(want), "0") != strlen(got) - strlen(want) ||
                           strlen(got) - strlen(want) > 6) {
            wrong++;
            printf("%d: %s %s\n  want %s\n  got  %s\n", line, text, source, want, got);
        } else {
            good++;
        }
        mb5_machine_free(&m);
    }
    fclose(f);
    printf("assembler: %d good, %d wrong\n", good, wrong);
    return wrong != 0;
}
