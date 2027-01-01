/*
 * MUIBasic5 - command line tool: breakpoints, steps and a look at the
 * variables. See debug.h and mb5_debug.h.
 */
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include "debug.h"
#include "mb5_pre.h"

#define VALUE_SIZE 200

enum mode { GO, STEP, OVER, OUT };

struct stop {
    long  wanted, line;          /* line has a statement; 0 if there is none */
    char *file;
};

static struct {
    int           open, started, alone, trace;
    enum mode     mode;
    int           depth;         /* where the last command was given */
    struct stop  *stop;
    int           stops;
    char *const  *name;
    const struct mb5_program *program;
    long          line, place;   /* the last statement */
    int           last_depth;
    char         *text;          /* question */
    size_t        used, room;
} d;

/* ------------------------------------------------------------- question --- */

static void say(const char *s)
{
    size_t n = strlen(s);
    char *more;

    if (d.used + n + 1 > d.room) {
        more = realloc(d.text, (d.used + n + 1) * 2);
        if (!more)
            return;
        d.text = more;
        d.room = (d.used + n + 1) * 2;
    }
    memcpy(d.text + d.used, s, n + 1);
    d.used += n;
}

static void say_place(const char *file, long line)
{
    char number[24];

    sprintf(number, "%ld ", line);
    say(number);
    say(file ? file : *d.name);
    say("\n");
}

static void say_variables(const struct mb5_vm *vm, int scope)
{
    const struct mb5_program *p = mb5_vm_program(vm);
    char value[VALUE_SIZE], name[80];
    int i;

    for (i = 0; i < p->vars; i++) {
        if (p->var[i].scope != scope || !p->var[i].name)
            continue;
        mb5_vm_show(vm, i, name, sizeof name, value, sizeof value);
        say("var ");
        say(scope && p->sub[scope - 1].name ? p->sub[scope - 1].name : "-");
        say(" ");
        say(name);
        say(" ");
        say(value);
        say("\n");
    }
}

static void describe(const struct mb5_vm *vm, const char *why, int all)
{
    static const char *const kind[] = {"gosub", "sub", "fn", "event"};
    struct mb5_call call;
    char number[24];
    int i, scope;

    d.used = 0;
    say(why);
    say("\nline ");
    say_place(mb5_vm_file(vm), MB5_LINE(mb5_vm_line(vm)));
    if (!all)
        return;
    if (!strcmp(why, "error")) {
        sprintf(number, "error %d ", mb5_vm_error(vm));
        say(number);
        if (mb5_vm_error(vm))
            say(mb5_runtime_text(mb5_vm_error(vm)));
        else
            say(mb5_vm_keyword(vm) < 0 ? "-" : mb5_keyword(mb5_vm_keyword(vm)));
        say("\n");
    }
    for (i = 0; i < 50 && mb5_vm_call(vm, i, &call); i++) {
        say("call ");
        say(kind[call.kind]);
        say(" ");
        if (call.name) {
            say(call.name);
            say(" ");
        }
        say_place(call.file, MB5_LINE(call.line));
    }
    scope = mb5_vm_scope(vm);
    if (scope)
        say_variables(vm, scope);
    say_variables(vm, 0);
}

/* --------------------------------------------------------------- answer --- */

static const char *file_part(const char *s)
{
    const char *part = s;

    for (; *s; s++)
        if (*s == '/' || *s == ':' || *s == '\\')
            part = s + 1;
    return part;
}

static int lower(int c) { return c >= 'A' && c <= 'Z' ? c + 32 : c; }

static int same_file(const char *a, const char *b)
{
    for (a = file_part(a), b = file_part(b); *a && lower(*a) == lower(*b); a++, b++)
        ;
    return *a == *b;
}

/* Lines without a statement: the next one that has one counts. */
static void find_lines(const struct mb5_program *p)
{
    struct stop *s;
    int i, file;

    d.program = p;
    for (i = 0; i < d.stops; i++) {
        s = &d.stop[i];
        s->line = 0;
        for (file = 0; file <= p->files && !s->line; file++)
            if (same_file(s->file, file ? p->text[p->texts - p->files + file - 1].s
                                        : *d.name))
                s->line = mb5_program_line(p, (long)file << MB5_LINE_BITS | s->wanted);
    }
}

static void forget_stops(void)
{
    while (d.stops)
        free(d.stop[--d.stops].file);
}

static void add_stop(const char *s, size_t length)
{
    struct stop *more = realloc(d.stop, (size_t)(d.stops + 1) * sizeof *more);
    size_t at = 0;
    char *file;
    long line = 0;

    if (!more)
        return;
    d.stop = more;
    for (; at < length && s[at] >= '0' && s[at] <= '9'; at++)
        line = line * 10 + s[at] - '0';
    while (at < length && s[at] == ' ')
        at++;
    file = malloc(length - at + 1);
    if (!file)
        return;
    memcpy(file, s + at, length - at);
    file[length - at] = '\0';
    d.stop[d.stops].wanted = line;
    d.stop[d.stops].line = 0;
    d.stop[d.stops++].file = file;
}

static int is(const char *s, size_t length, const char *word)
{
    return strlen(word) == length && !memcmp(s, word, length);
}

/* Returns 0 if the program has to end. */
static int obey(const struct mb5_vm *vm, const char *s)
{
    size_t length;
    int go_on = 1, changed = 0;

    d.mode = GO;
    d.depth = mb5_vm_depth(vm);
    for (; *s; s += length, s += *s == ';') {
        length = strcspn(s, ";");
        if (is(s, length, "step")) {
            d.mode = STEP;
        } else if (is(s, length, "over")) {
            d.mode = OVER;
        } else if (is(s, length, "out")) {
            d.mode = OUT;
        } else if (is(s, length, "end")) {
            go_on = 0;
        } else if (is(s, length, "trace 0") || is(s, length, "trace 1")) {
            d.trace = s[6] == '1';
        } else if (is(s, length, "clear")) {
            forget_stops();
            changed = 1;
        } else if (length > 6 && !memcmp(s, "break ", 6)) {
            add_stop(s + 6, length - 6);
            changed = 1;
        }
    }
    if (changed)
        find_lines(mb5_vm_program(vm));
    return go_on;
}

static int ask(const struct mb5_vm *vm, const char *why)
{
    const char *answer;

    describe(vm, why, 1);
    answer = channel_ask(d.text ? d.text : why);
    if (!answer) {                               /* the debugger has gone */
        d.alone = 1;
        return 1;
    }
    return obey(vm, answer);
}

static int at_breakpoint(long line, long place, int depth)
{
    int i;

    /* not for every statement of the line */
    if (line == d.line && place > d.place && depth == d.last_depth)
        return 0;
    for (i = 0; i < d.stops; i++)
        if (d.stop[i].line == line)
            return 1;
    return 0;
}

static int watch(void *ctx, struct mb5_vm *vm, enum mb5_why why)
{
    const char *reason = NULL;
    long line = mb5_vm_line(vm), place = mb5_vm_place(vm);
    int depth = mb5_vm_depth(vm);

    (void)ctx;
    if (d.alone)
        return 1;
    if (mb5_vm_program(vm) != d.program)
        find_lines(mb5_vm_program(vm));
    if (why == MB5_AT_ERROR)
        reason = "error";
    else if (why == MB5_AT_STOP)
        reason = "stop";
    else if (!d.started)
        reason = "start";
    else if (at_breakpoint(line, place, depth))
        reason = "breakpoint";
    else if (d.mode == STEP || (d.mode == OVER && depth <= d.depth) ||
             (d.mode == OUT && depth < d.depth))
        reason = "step";
    else if (channel_pause())
        reason = "pause";
    d.started = 1;
    d.line = line;
    d.place = place;
    d.last_depth = depth;
    if (reason)
        return ask(vm, reason);
    if (d.trace || mb5_vm_trace(vm)) {
        describe(vm, "trace", 0);
        if (d.text)
            channel_ask(d.text);
        channel_wait();
    }
    return 1;
}

/* ---------------------------------------------------------------- start --- */

int debug_open(const char *where)
{
    d.open = channel_open(where);
    return d.open;
}

void debug_start(struct mb5_vm *vm, char *const *name)
{
    if (!d.open)
        return;
    d.name = name;
    mb5_vm_watch(vm, watch, NULL);
}

void debug_close(void)
{
    if (!d.open)
        return;
    if (!d.alone)
        channel_ask("end\n");
    channel_close();
    forget_stops();
    free(d.stop);
    free(d.text);
    memset(&d, 0, sizeof d);
}
