/*
 * MUIBasic5 - runtime: screen, files and clock for the interpreter.
 * Only the C library and mb5_sys.h, so it works on the Amiga and elsewhere.
 */
#include <errno.h>
#include <signal.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <unistd.h>
#include "mb5_host.h"
#include "mb5_pre.h"
#include "mb5_screen.h"
#include "mb5_sound.h"
#include "mb5_library.h"
#include "mb5_request.h"
#include "mb5_say.h"
#include "mb5_com.h"
#include "mb5_hook.h"
#include "mb5_port.h"
#include "mb5_pc.h"
#include "mb5_sys.h"

const char *host_printer;

static FILE *printer;
static int picture;                     /* stays until somebody presses a key */
static int row = 1;                     /* as far as we know, for CSRLIN */

static volatile sig_atomic_t pressed;

static void on_break(int number)
{
    signal(number, on_break);
    pressed = 1;
}

void host_init(void)
{
    sys_start();
    signal(SIGINT, on_break);
}

void host_done(void)
{
    int shell;

    if (pc_active()) {
        if (picture)
            pc_end();
        picture = 0;
        pc_close();
    }
    shell = picture && !scr_active();

    if (shell)
        fflush(stdout);
    else
        scr_close(picture);
    say_close(shell);
    snd_close(shell);                   /* after END the tones are heard */
    if (shell)
        scr_close(0);
    lib_done();
    port_close();
    sys_done();
    sys_cooked();
    if (printer)
        fclose(printer);
    printer = NULL;
}

int host_break(void)
{
    int was = scr_poll() | (pressed || sys_break() ? MB5_ON_BREAK : 0);

    pressed = 0;
    return was;
}

static int poll_break(void *ctx)
{
    int was = host_break();

    (void)ctx;
    hook_yield();                                /* may ask again with the signal that */
    return was;                                  /* host_break() takes away */
}

static int write_text(void *ctx, int to_printer, const char *s, long length)
{
    const char *name = host_printer ? host_printer : sys_printer;
    long i;

    (void)ctx;
    if (to_printer) {
        if (!printer && name)
            printer = fopen(name, "wb");
        return printer && fwrite(s, 1, (size_t)length, printer) == (size_t)length &&
               !fflush(printer);
    }
    if (pc_active()) {
        pc_write(s, length);
        return 1;
    }
    if (scr_active()) {
        scr_write(s, length);
        return 1;
    }
    for (i = 0; i < length; i++)
        row = s[i] == '\f' ? 1 : row + (s[i] == '\n');
    return fwrite(s, 1, (size_t)length, stdout) == (size_t)length;
}

static long read_line(void *ctx, char *buffer, long size)
{
    long n = 0;
    int c;

    (void)ctx;
    if (pc_active())
        return pc_read_line(buffer, size);
    if (scr_active())
        return scr_read_line(buffer, size);
    fflush(stdout);
    sys_cooked();
    row++;
    while ((c = getchar()) != EOF && c != '\n')
        if (n < size && c != '\r')
            buffer[n++] = (char)c;
    return c == EOF && !n ? -1 : n;
}

static int key(void *ctx, int wait)
{
    int c;

    (void)ctx;
    if (pc_active())
        return pc_key(wait);
    if (scr_active())
        return scr_key(wait);
    fflush(stdout);
    c = sys_key(wait);
    if (c == 3)                         /* Ctrl-C in raw mode */
        pressed = 1;
    return c > -2 ? c : wait ? getchar() : -1;
}

/* Not printf(): in the C library it brings FPU instructions along that the
 * 68040 and the 68060 do not have. n is not negative. */
static void number(long n, FILE *to)
{
    if (n > 9)
        number(n / 10, to);
    putc((int)('0' + n % 10), to);
}

static int console(void *ctx, int keyword, const long *arg, int count)
{
    (void)ctx;
    if (pc_active())
        return pc_console(keyword, arg, count);
    if (scr_active())
        return scr_console(keyword, arg, count);
    switch (keyword) {
    case MB5_K_SLEEP:
        fflush(stdout);
        scr_sleep();
        break;
    case MB5_K_CLS:
        fputs("\f", stdout);
        row = 1;
        break;
    case MB5_K_CSRLIN:
        return row < 32767 ? row : 32767;
    case MB5_K_LOCATE:
        row = count > 0 && arg[0] > 0 ? (int)arg[0] : row;
        fputs("\033[", stdout);
        number(row, stdout);
        putchar(';');
        number(count > 1 && arg[1] > 0 ? arg[1] : 1, stdout);
        putchar('H');
        break;
    case MB5_K_BEEP:
        putchar('\a');
        break;
    }
    return 0;
}

/* STYLE in a shell */
static int style(long n)
{
    char text[20] = "\033[0";

    if (n < 0 || n > 15)
        return 5;
    strcat(text, n & 2 ? ";1" : "");
    strcat(text, n & 4 ? ";3" : "");
    strcat(text, n & 1 ? ";4" : "");
    strcat(text, "m");
    write_text(NULL, 0, text, (long)strlen(text));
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

/* SAYSAVE: text, name or a requester, array as for SAY */
static int save_speech(struct mb5_arg *arg)
{
    struct mb5_arg ask[1];
    struct mb5_speech s;
    signed char *samples = NULL;
    const char *name = arg[1].s;
    long count, rate, i;
    int error = mb5_speech(&s, &arg[2]);

    if (!error)
        error = say_record(&arg[0], &s, &samples, &count, &rate);
    if (error || !samples)
        return error;
    for (i = 0; s.volume < 64 && i < count; i++)
        samples[i] = (signed char)(samples[i] * s.volume / 64);
    if (arg[1].type != '$') {
        memset(ask, 0, sizeof ask);
        ask[0].type = '$';
        ask[0].s = "Save speech as (.8svx and .wav)";
        ask[0].n = (long)strlen(ask[0].s);
        fflush(stdout);
        hook_release();
        error = req_command(MB5_K_SAYSAVE, ask, 1);
        hook_take();
        name = ask[0].n ? ask[0].s : NULL;
    } else if (!arg[1].n) {
        error = 64;
    }
    errno = 0;
    if (!error && name && mb5_speech_files(name, samples, count, rate))
        error = error_number(53);
    free(samples);
    return error;
}

static int graphic(void *ctx, int keyword, int form, struct mb5_arg *arg, int count)
{
    int i;

    (void)ctx;
    if (keyword == MB5_K_SCREEN && MB5_WORD(form) == MB5_PC)
        return pc_screen(arg);
    if (keyword == MB5_K_SCREEN && !form && count < 4 && pc_active())
        return pc_cell(arg, count);
    if (keyword == MB5_K_SLEEP) {
        fflush(stdout);
        hook_release();                          /* other tasks run on */
        i = pc_sleep(arg[0].d);
        hook_take();
        return i;
    }
    if (keyword == MB5_K_PLAY)
        return pc_play(arg[0].s, arg[0].n);
    if (keyword == MB5_K_DRAW || keyword == MB5_K_VIEW || keyword == MB5_K_PMAP ||
        (keyword == MB5_K_WINDOW && (MB5_WORD(form) == MB5_PLANE ||
                                     MB5_WORD(form) == MB5_K_SCREEN)) ||
        (keyword == MB5_K_POINT && count == 1))
        return pc_active() ? pc_graphic(keyword, form, arg, count) : 5;
    if (pc_active()) {
        if (keyword == MB5_K_SOUND && MB5_WORD(form) < 0)
            return pc_sound(form, arg, count);
        i = pc_graphic(keyword, form, arg, count);
        if (i >= 0)
            return i;
    }
    if (keyword == MB5_K_SOUND || keyword == MB5_K_WAVE)
        return snd_play(keyword, form, arg, count);
    if (keyword == MB5_K_SAY || keyword == MB5_K_TRANSLATE_S)
        return say_command(keyword, arg, count);
    if (keyword == MB5_K_SAYSAVE)
        return save_speech(arg);
    if (keyword == MB5_K_MESSAGE || keyword == MB5_K_SERIAL) {
        fflush(stdout);
        return port_command(keyword, MB5_WORD(form), arg);
    }
    if (keyword == MB5_K_CHIPSET || keyword == MB5_K_POTX || keyword == MB5_K_POTY) {
        if (keyword != MB5_K_CHIPSET && (arg[0].n < 0 || arg[0].n > 1))
            return 5;
        arg[0].n = keyword == MB5_K_CHIPSET ? sys_chipset()
                 : arg[0].n ? sys_pot(keyword == MB5_K_POTY) : 0;
        return 0;
    }
    if (keyword == MB5_K_STYLE && !scr_active())
        return style(arg[0].n);
    if (keyword == MB5_K_MSGBOX || keyword == MB5_K_INPUTBOX_S || keyword == MB5_K_FILEBOX_S) {
        fflush(stdout);
        hook_release();
        i = req_command(keyword, arg, count);
        hook_take();
        return i;
    }
    if (keyword == MB5_K_LIBRARY)
        return lib_statement(form, arg, count);
    fflush(stdout);
    if (keyword == MB5_K_GADGET && MB5_WORD(form) == MB5_K_WAIT) {
        hook_release();
        i = scr_graphic(keyword, form, arg, count);
        hook_take();
        return i;
    }
    return scr_graphic(keyword, form, arg, count);
}

static int outside(void *ctx, const char *name, int flags, long address, const long *arg,
                   int count, long *result)
{
    (void)ctx;
    if (!hook_inside())
        fflush(stdout);
    return lib_call(name, flags, address, arg, count, result);
}

static int machine(void *ctx, struct mb5_jump *j)
{
    int error;

    if (!hook_inside())
        fflush(stdout);
    error = nat_machine(ctx, j);
    if (j->kind == MB5_J_CALL || j->kind == MB5_J_BELOW)
        scr_changed();
    return error;
}

static void event(void *ctx, int keyword, double seconds)
{
    (void)ctx;
    scr_event(keyword, seconds);
}

#define COMS 4                          /* so many times COM1: may be open */
static void *coms[COMS];

static int is_com(const void *file)
{
    int i;

    for (i = 0; i < COMS; i++)
        if (coms[i] && coms[i] == file)
            return 1;
    return 0;
}

static void *open_com(const char *name, int *error)
{
    struct mb5_com c;
    int i;

    for (i = 0; i < COMS && coms[i]; i++)
        ;
    *error = i == COMS ? 67 : mb5_com_name(&c, name);
    if (*error)
        return NULL;
    coms[i] = com_open(&c);
    if (!coms[i])
        *error = 64;
    return coms[i];
}

static void *open_file(void *ctx, const char *name, int mode, int *error)
{
    FILE *f;

    (void)ctx;
    if (mode == 'C')
        return open_com(name + 5, error);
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
    if (is_com(file))
        return com_read(file, buffer, size);
    return (long)fread(buffer, 1, (size_t)size, file);
}

static int put_file(void *ctx, void *file, const char *s, long length)
{
    (void)ctx;
    if (is_com(file))
        return com_write(file, s, length);
    return fwrite(s, 1, (size_t)length, file) == (size_t)length;
}

static int seek_file(void *ctx, void *file, long position)
{
    (void)ctx;
    return !fseek(file, position, SEEK_SET);
}

static long size_file(void *ctx, void *file)
{
    long at, size;

    (void)ctx;
    if (is_com(file))
        return com_waiting(file);
    at = ftell(file);
    if (fseek(file, 0, SEEK_END))
        return 0;
    size = ftell(file);
    fseek(file, at < 0 ? 0 : at, SEEK_SET);
    return size < 0 ? 0 : size;
}

static int close_file(void *ctx, void *file)
{
    int i;

    (void)ctx;
    for (i = 0; i < COMS; i++)
        if (coms[i] && coms[i] == file) {
            com_close(file);
            coms[i] = NULL;
            return 0;
        }
    return fclose(file) ? 57 : 0;
}

static void show(const char *name, int directory)
{
    const char *end = directory ? " (dir)\n" : "\n";

    write_text(NULL, 0, name, (long)strlen(name));
    write_text(NULL, 0, end, (long)strlen(end));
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
    case MB5_K_FILES:
        return sys_files(a ? a : "", show) ? 0 : 53;
    case MB5_K_CHDIR:
        return chdir(a) ? error_number(53) : 0;
    }
    return 73;
}

static double clock_now(void *ctx, int *year, int *month, int *day)
{
    (void)ctx;
    if (!year)
        pc_hurry(sys_clock(NULL, NULL, NULL));
    return sys_clock(year, month, day);
}

static long memory(void *ctx, long which)
{
    (void)ctx;
    return sys_memory(which);
}

/* Prints why the program has stopped. Returns an exit code. */
int host_ended(const struct mb5_vm *vm, enum mb5_vm_status status,
               const char *name)
{
    int keyword = mb5_vm_keyword(vm);
    long line = MB5_LINE(mb5_vm_line(vm));

    if (mb5_vm_file(vm))
        name = mb5_vm_file(vm);

    fflush(stdout);
    picture = status == MB5_VM_END;
    if (status == MB5_VM_END || status == MB5_VM_SYSTEM)
        return 0;
    if (line) {
        fputs(*name ? name : "program", stderr);
        putc(':', stderr);
        number(line, stderr);
        fputs(": ", stderr);
    }
    switch (status) {
    case MB5_VM_ERROR:
        fputs("error ", stderr);
        number(mb5_vm_error(vm), stderr);
        fputs(": ", stderr);
        fputs(mb5_runtime_text(mb5_vm_error(vm)), stderr);
        if (mb5_vm_error(vm) == 5)
            fputs(say_hint(), stderr);
        putc('\n', stderr);
        return 10;
    case MB5_VM_UNSUPPORTED:
        fputs("not available yet: ", stderr);
        fputs(keyword < 0 ? "this statement" : mb5_keyword(keyword), stderr);
        putc('\n', stderr);
        return 10;
    default:
        fputs(status == MB5_VM_STOP ? "STOP\n" : "Break\n", stderr);
        return 5;
    }
}

char **host_args;
int host_arg_count;

static const char *argument(void *ctx, int n)
{
    (void)ctx;
    return n >= 0 && n < host_arg_count ? host_args[n] : NULL;
}

static void *allocate(void *ctx, long size, int kind)
{
    (void)ctx;
    return sys_allocate(size, kind);
}

static void release(void *ctx, void *memory)
{
    (void)ctx;
    sys_release(memory);
}

/* The system goes on where the program is, not behind what was read ahead. */
static long handle_of(void *ctx, void *file)
{
    long at;

    (void)ctx;
    if (is_com(file))
        return 0;
    fflush(file);
    at = ftell(file);
    if (at >= 0)
        fseek(file, at, SEEK_SET);
    return sys_handle(file);
}

static void *hook(void *ctx, struct mb5_vm *vm, long pc, int task)
{
    (void)ctx;
    if (pc >= 0)
        return hook_entry(vm, pc, task);
    hook_forget(vm);
    return NULL;
}

/* In another task there is neither a shell nor a window of the program. */
static int task_poll(void *ctx)
{
    (void)ctx;
    hook_yield();
    return 0;
}
static int task_text(void *ctx, int to_printer, const char *s, long length)
{
    (void)ctx, (void)to_printer, (void)s, (void)length;
    return 0;
}
static long task_line(void *ctx, char *buffer, long size)
{
    (void)ctx, (void)buffer, (void)size;
    return 0;
}
static int task_key(void *ctx, int wait) { (void)ctx, (void)wait; return -1; }
static int task_console(void *ctx, int keyword, const long *arg, int count)
{
    (void)ctx, (void)keyword, (void)arg, (void)count;
    return 73;
}
static int task_graphic(void *ctx, int keyword, int form, struct mb5_arg *arg, int count)
{
    (void)ctx, (void)keyword, (void)form, (void)arg, (void)count;
    return 73;
}
static void *task_open(void *ctx, const char *name, int mode, int *error)
{
    (void)ctx, (void)name, (void)mode;
    *error = 73;
    return NULL;
}
static int task_command(void *ctx, int keyword, const char *a, const char *b)
{
    (void)ctx, (void)keyword, (void)a, (void)b;
    return 73;
}
static void task_event(void *ctx, int keyword, double seconds)
{
    (void)ctx, (void)keyword, (void)seconds;
}

const struct mb5_host host_task = {
    NULL, task_text, task_line, task_key, task_console, task_graphic, outside, task_open,
    read_file, put_file, seek_file, size_file, close_file, task_command, NULL, clock_now,
    memory, task_poll, task_event, argument, allocate, release, handle_of, NULL, machine
};

const struct mb5_host host_stdio = {
    NULL, write_text, read_line, key, console, graphic, outside, open_file, read_file, put_file,
    seek_file, size_file, close_file, command, NULL, clock_now, memory, poll_break,
    event, argument, allocate, release, handle_of, hook, machine
};
