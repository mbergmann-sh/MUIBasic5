/*
 * MUIBasic5 - command line tool.
 *
 *   mb5 --list FILE    print a program as text, tokenised or not
 *
 * Exit codes are those of AmigaDOS: 0 good, 10 error in the program, 20 the
 * tool could not work.
 */
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include "mb5_tok.h"

#ifdef __amigaos__
unsigned long __stack = 65536;
#endif

static unsigned char *load(const char *name, long *size)
{
    FILE *f = fopen(name, "rb");
    unsigned char *data = NULL;

    if (f && !fseek(f, 0, SEEK_END) && (*size = ftell(f)) >= 0 &&
        !fseek(f, 0, SEEK_SET)) {
        data = malloc((size_t)*size + 1);
        if (data && fread(data, 1, (size_t)*size, f) != (size_t)*size) {
            free(data);
            data = NULL;
        }
    }
    if (f)
        fclose(f);
    if (!data)
        fprintf(stderr, "mb5: cannot read %s\n", name);
    return data;
}

static int to_stdout(void *ctx, const char *text, long length)
{
    (void)ctx;
    return fwrite(text, 1, (size_t)length, stdout) == (size_t)length;
}

static int list(const char *name)
{
    static const char *const what[] = {
        "", "not tokenised", "damaged file", "unknown token", "cannot write"
    };
    enum mb5_tok_status st = MB5_TOK_OK;
    long size, line = 0;
    unsigned char *data = load(name, &size);

    if (!data)
        return 20;
    if (mb5_tok_is(data, size))
        st = mb5_tok_list(data, size, to_stdout, NULL, &line);
    else if (size && !to_stdout(NULL, (const char *)data, size))
        st = MB5_TOK_STOPPED;
    free(data);
    if (fflush(stdout))
        st = MB5_TOK_STOPPED;
    if (st == MB5_TOK_OK)
        return 0;
    fprintf(stderr, "%s:%ld: %s\n", name, line, what[st]);
    return st == MB5_TOK_STOPPED ? 20 : 10;
}

int main(int argc, char **argv)
{
    if (argc == 3 && !strcmp(argv[1], "--list"))
        return list(argv[2]);
    fprintf(stderr, "usage: mb5 --list FILE\n");
    return 20;
}
