/*
 * MUIBasic5 - test of ide/src/messages.c, runs on the PC.
 */
#include <stdio.h>
#include <string.h>
#include "messages.h"

static int good, wrong;

static void check(const char *line, const char *file, long row, long column, const char *text)
{
    struct message m;
    const char *at = line;
    int is = message_next(&at, &m) &&
             (file ? m.file && (long)strlen(file) == m.file_length &&
                     !memcmp(m.file, file, strlen(file)) : !m.file) &&
             m.line == row && m.column == column &&
             (long)strlen(text) == m.length && !memcmp(m.text, text, strlen(text));

    good += is;
    wrong += !is;
    if (!is)
        printf("messages: wrong: %s\n", line);
}

int main(void)
{
    static const char two[] = "a.bas:1:2: one\n\na.bas:3: two\r\nthree\n";
    struct message m;
    const char *at = two;
    int n = 0;

    check("x.bas:12:3: syntax error at PRINT", "x.bas", 12, 3, "syntax error at PRINT");
    check("T:dir/x.bas:12:3: type mismatch: a$", "T:dir/x.bas", 12, 3, "type mismatch: a$");
    check("Ram Disk:my file:7: #endif is missing", "Ram Disk:my file", 7, 0, "#endif is missing");
    check("T:12:34: text", "T", 12, 34, "text");
    check("T:1:2:3: text", "T:1", 2, 3, "text");
    check("mb5: cannot read the runtime x", NULL, 0, 0, "mb5: cannot read the runtime x");
    check("a.bas:5:1: expected: :", "a.bas", 5, 1, "expected: :");
    check("a.bas:5:1:", "a.bas", 5, 1, "");
    while (message_next(&at, &m))
        n++;
    if (n == 3 && !memcmp(m.text, "three", 5))
        good++;
    else
        wrong++;
    at = "a:1:1: out of memory\n";
    message_next(&at, &m);
    if (message_is(&m, "out of memory") == 13 && !message_is(&m, "out of mem"))
        good++;
    else
        wrong++;
    printf("messages: %d good, %d wrong\n", good, wrong);
    return wrong != 0;
}
