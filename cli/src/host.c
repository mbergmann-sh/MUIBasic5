/*
 * MUIBasic5 - command line tool: screen, files and clock for the interpreter.
 * Only the C library, so it works on the Amiga and elsewhere.
 */
#include <errno.h>
#include <signal.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <time.h>
#include <unistd.h>
#include "host.h"

static volatile sig_atomic_t pressed;

static void on_break(int number)
{
    signal(number, on_break);
    pressed = 1;
}

void host_init(void)
{
    signal(SIGINT, on_break);
}

int host_break(void)
{
    int was = pressed;

    pressed = 0;
    return was;
}

static int poll_break(void *ctx)
{
    (void)ctx;
    return host_break();
}

static int write_text(void *ctx, int printer, const char *s, long length)
{
    (void)ctx;
    if (printer)
        return 0;
    return fwrite(s, 1, (size_t)length, stdout) == (size_t)length;
}

static long read_line(void *ctx, char *buffer, long size)
{
    long n = 0;
    int c;

    (void)ctx;
    fflush(stdout);
    while ((c = getchar()) != EOF && c != '\n')
        if (n < size && c != '\r')
            buffer[n++] = (char)c;
    return c == EOF && !n ? -1 : n;
}

/* Without waiting there never is a key: the C library cannot look. */
static int key(void *ctx, int wait)
{
    (void)ctx;
    if (!wait)
        return -1;
    fflush(stdout);
    return getchar();
}

static int console(void *ctx, int keyword, const long *arg, int count)
{
    (void)ctx;
    switch (keyword) {
    case MB5_K_CLS:
        fputs("\f", stdout);
        break;
    case MB5_K_LOCATE:
        printf("\033[%ld;%ldH", count > 0 && arg[0] > 0 ? arg[0] : 1,
               count > 1 && arg[1] > 0 ? arg[1] : 1);
        break;
    case MB5_K_BEEP:
        putchar('\a');
        break;
    }
    return 0;
}

static int error_number(int missing)
{
    switch (errno) {
    case ENOENT: return missing;
    case EACCES: case EPERM: return 70;
    case EEXIST: return 58;
    case ENOSPC: return 61;
    case EMFILE: return 67;
    }
    return 57;
}

static void *open_file(void *ctx, const char *name, int mode, int *error)
{
    FILE *f;

    (void)ctx;
    errno = 0;
    f = fopen(name, mode == 'I' ? "rb" : mode == 'O' ? "wb"
                  : mode == 'A' ? "ab" : "r+b");
    if (!f && mode == 'R')
        f = fopen(name, "w+b");
    if (!f)
        *error = error_number(53);
    return f;
}

static long read_file(void *ctx, void *file, char *buffer, long size)
{
    (void)ctx;
    return (long)fread(buffer, 1, (size_t)size, file);
}

static int put_file(void *ctx, void *file, const char *s, long length)
{
    (void)ctx;
    return fwrite(s, 1, (size_t)length, file) == (size_t)length;
}

static int seek_file(void *ctx, void *file, long position)
{
    (void)ctx;
    return !fseek(file, position, SEEK_SET);
}

static long size_file(void *ctx, void *file)
{
    long at = ftell(file), size;

    (void)ctx;
    if (fseek(file, 0, SEEK_END))
        return 0;
    size = ftell(file);
    fseek(file, at < 0 ? 0 : at, SEEK_SET);
    return size < 0 ? 0 : size;
}

static int close_file(void *ctx, void *file)
{
    (void)ctx;
    return fclose(file) ? 57 : 0;
}

static int command(void *ctx, int keyword, const char *a, const char *b)
{
    FILE *f;

    (void)ctx;
    errno = 0;
    switch (keyword) {
    case MB5_K_KILL:
        return remove(a) ? error_number(53) : 0;
    case MB5_K_NAME:
        f = fopen(b, "rb");             /* rename() may replace a file */
        if (f) {
            fclose(f);
            return 58;
        }
        return rename(a, b) ? error_number(53) : 0;
    case MB5_K_CHDIR:
        return chdir(a) ? error_number(76) : 0;
    }
    return 73;
}

static double clock_now(void *ctx, int *year, int *month, int *day)
{
    time_t now = time(NULL);
    const struct tm *t = localtime(&now);

    (void)ctx;
    if (!t)
        return 0;
    if (year) {
        *year = t->tm_year + 1900;
        *month = t->tm_mon + 1;
        *day = t->tm_mday;
    }
    return t->tm_hour * 3600.0 + t->tm_min * 60.0 + t->tm_sec;
}

static long memory(void *ctx)
{
    (void)ctx;
    return 1000000;                     /* the C library does not know */
}

const struct mb5_host host_stdio = {
    NULL, write_text, read_line, key, console, open_file, read_file, put_file,
    seek_file, size_file, close_file, command, NULL, clock_now, memory, poll_break
};
