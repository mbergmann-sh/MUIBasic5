/*
 * MUIBasic5 - keys and directories on a PC, for the tests.
 */
#include <dirent.h>
#include <poll.h>
#include <stddef.h>
#include <stdlib.h>
#include <string.h>
#include <sys/stat.h>
#include <termios.h>
#include <time.h>
#include <unistd.h>
#include "mb5_sys.h"

const char *const sys_printer = NULL;

static struct termios before;
static int raw;

void sys_start(void) { }

int sys_break(void) { return 0; }

int sys_key(int wait)
{
    struct pollfd in = {0, POLLIN, 0};
    struct termios t;
    unsigned char c;

    if (!isatty(0))
        return -2;
    if (!raw && !tcgetattr(0, &before)) {
        t = before;
        t.c_lflag &= ~(tcflag_t)(ICANON | ECHO);
        t.c_iflag &= ~(tcflag_t)ICRNL;           /* Return is 13, as on the Amiga */
        raw = !tcsetattr(0, TCSANOW, &t);
    }
    if (!wait && poll(&in, 1, 0) != 1)
        return -1;
    return read(0, &c, 1) == 1 ? c : -1;
}

void sys_cooked(void)
{
    if (raw)
        tcsetattr(0, TCSANOW, &before);
    raw = 0;
}

int sys_files(const char *path, void (*show)(const char *name, int directory))
{
    char full[1024];
    struct stat s;
    struct dirent *e;
    DIR *d;

    if (!*path)
        path = ".";
    if (stat(path, &s))
        return 0;
    if (!S_ISDIR(s.st_mode)) {
        show(strrchr(path, '/') ? strrchr(path, '/') + 1 : path, 0);
        return 1;
    }
    d = opendir(path);
    while (d && (e = readdir(d)) != NULL) {
        if (!strcmp(e->d_name, ".") || !strcmp(e->d_name, "..") ||
            strlen(path) + strlen(e->d_name) + 2 > sizeof full)
            continue;
        strcat(strcat(strcpy(full, path), "/"), e->d_name);
        show(e->d_name, !stat(full, &s) && S_ISDIR(s.st_mode));
    }
    if (d)
        closedir(d);
    return d != NULL;
}

long sys_memory(long which)
{
    (void)which;
    return 1000000;
}

void *sys_allocate(long size, int kind)
{
    (void)kind;
    return calloc(1, (size_t)size);
}

void sys_release(void *memory) { free(memory); }

double sys_clock(int *year, int *month, int *day)
{
    time_t now = time(NULL);
    const struct tm *t = localtime(&now);
    struct timespec exact;

    if (!t)
        return 0;
    if (year) {
        *year = t->tm_year + 1900;
        *month = t->tm_mon + 1;
        *day = t->tm_mday;
    }
    clock_gettime(CLOCK_REALTIME, &exact);
    return t->tm_hour * 3600.0 + t->tm_min * 60.0 + t->tm_sec +
           exact.tv_nsec / 20000000 / 50.0;      /* as on the Amiga */
}

int sys_assign(const char *name)
{
    (void)name;
    return 0;
}

long sys_handle(FILE *file)
{
    return fileno(file) + 1;
}

unsigned long sys_frames(void) { return 0; }
int  sys_chipset(void) { return 0; }
int  sys_pot(int y) { (void)y; return 0; }
void sys_done(void) {}
