/* MUIBasic5 - a function in C for tests/run/machine/calls.b, with memory of its own */
static long calls;
long limit = 3;

long in_c(long a, const char *s)
{
    while (*s)
        a = a * 2 + (*s++ & 1);
    return ++calls > limit ? -calls : a;
}
