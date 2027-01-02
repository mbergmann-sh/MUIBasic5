/*
 * MUIBasic5 - the screen of a PC, see mb5_pc.h.
 *
 * What it does is in the documentation of QBasic; not compared with a PC yet:
 * the end of a line and CHR$(28) to CHR$(31).
 */
#include <stdio.h>
#include <string.h>
#include "mb5_437.h"
#include "mb5_pc.h"
#include "mb5_pcdraw.h"
#include "mb5_play.h"
#include "mb5_screen.h"
#include "mb5_sound.h"
#include "mb5_sys.h"

enum { COLUMNS = 80, ROWS = 60 };

static const struct pc_mode modes[] = {
    {0, 640, 200, 4, 80, 25}, {1, 320, 200, 2, 40, 25}, {2, 640, 200, 1, 80, 25},
    {7, 320, 200, 4, 40, 25}, {8, 640, 200, 4, 80, 25}, {9, 640, 350, 4, 80, 25},
    {10, 640, 350, 2, 80, 25}, {11, 640, 480, 1, 80, 30}, {12, 640, 480, 4, 80, 30},
    {13, 320, 200, 8, 40, 25}
};

static struct pc_mode now;
static int active, window;              /* window: there is something to see */
static int shows;                       /* text goes to the screen, too */
static int top, bottom;                 /* the lines that scroll */
static int column, row;                 /* from 0 */
static int front, back;
static int seen;                        /* LOCATE ,,1 */
static int shown;                       /* the cursor is to be seen now */
static unsigned char cell[ROWS][COLUMNS], colour[ROWS][COLUMNS];
static double until;                    /* so long there is a tone */

int pc_active(void) { return active; }
const struct pc_mode *pc_now(void) { return &now; }

static void hide(void)
{
    if (shown && window)
        dev_cursor(column, row);
    shown = 0;
}

static void blank(int from, int to)
{
    for (; from < to; from++) {
        memset(cell[from], ' ', COLUMNS);
        memset(colour[from], back << 4 | (front & 15), COLUMNS);
    }
}

static void clear(void)
{
    int y;

    hide();
    blank(top, bottom);
    if (shows && !top && bottom == now.rows)
        dev_clear(back);
    else if (shows)
        for (y = top; y < bottom; y++)
            dev_text(0, y, cell[y], now.columns, front, back);
    column = 0;
    row = top;
}

static int start(const struct pc_mode *m)
{
    hide();
    now = *m;
    top = 0;
    bottom = now.rows;
    front = now.depth > 3 ? 7 : (1 << now.depth) - 1;
    if (now.depth == 8)
        front = 15;
    back = 0;
    active = 1;
    window = dev_open(&now);
    shows = window || now.mode;
    pc_draw_start(&now);
    clear();
    return 0;
}

int pc_screen(struct mb5_arg *a)
{
    unsigned i;

    for (i = 0; i < sizeof modes / sizeof *modes && modes[i].mode != a[0].n; i++)
        ;
    if (a[0].type && i == sizeof modes / sizeof *modes)
        return 5;
    /* the same mode again: only the pages may be others, and there is but one */
    if (a[0].type && (!active || now.mode != modes[i].mode))
        start(&modes[i]);
    if (!active)
        return 5;
    a[0].n = now.columns;
    return 0;
}

static int width(long columns, long rows)
{
    struct pc_mode m = now;

    if (columns == -1)
        columns = now.columns;
    if (rows == -1)
        rows = now.rows;
    if ((columns != 40 && columns != 80) ||
        (rows != 25 && rows != 30 && rows != 43 && rows != 50 && rows != 60))
        return 5;
    if (now.mode && (columns != now.columns ||
                     (rows != now.rows && (now.height < 350 || rows * 8 > now.height))))
        return 5;
    if (!now.mode && (rows == 30 || rows == 60))
        return 5;
    m.columns = (int)columns;
    m.rows = (int)rows;
    if (!now.mode) {
        m.width = (int)columns * 8;
        m.height = (int)rows * 8;
    }
    if (m.columns == now.columns && m.rows == now.rows)
        clear();
    else
        start(&m);
    return 0;
}

static void new_line(void)
{
    int y;

    column = 0;
    if (row + 1 != bottom) {
        row += row + 1 < now.rows;
        return;
    }
    for (y = top; y + 1 < bottom; y++) {
        memcpy(cell[y], cell[y + 1], COLUMNS);
        memcpy(colour[y], colour[y + 1], COLUMNS);
    }
    blank(bottom - 1, bottom);
    if (shows)
        dev_scroll(top, bottom, back);
}

static int is_control(unsigned char c)
{
    return c == 7 || (c >= 9 && c <= 13 && c != 8) || (c >= 28 && c < 32);
}

void pc_write(const char *text, long length)
{
    const unsigned char *s = (const unsigned char *)text;
    int n;

    hide();
    while (length > 0) {
        if (column >= now.columns && *s != '\n' && *s != '\r')
            new_line();
        for (n = 0; n < length && column + n < now.columns && !is_control(s[n]); n++)
            ;
        if (n) {
            memcpy(&cell[row][column], s, (size_t)n);
            memset(&colour[row][column], back << 4 | (front & 15), (size_t)n);
            if (shows)
                dev_text(column, row, s, n, front & 15 & ((1 << now.depth) - 1), back);
            column += n;
            s += n;
            length -= n;
            continue;
        }
        switch (*s) {
        case 7: dev_beep(); break;
        case 9:
            n = (column | 7) + 1;
            while (column < n)
                pc_write(" ", 1);
            break;
        case 10: case 13: new_line(); break;
        case 11: column = 0; row = top; break;
        case 12: clear(); break;
        case 28: column += column + 1 < now.columns; break;
        case 29: column -= column > 0; break;
        case 30: row -= row > top; break;
        case 31: row += row + 1 < bottom; break;
        }
        s++;
        length--;
    }
}

int pc_console(int keyword, const long *arg, int count)
{
    long a[5] = {-1, -1, -1, -1, -1};
    int i, y;

    for (i = 0; i < count && i < 5; i++)
        a[i] = arg[i];
    switch (keyword) {
    case MB5_K_WIDTH:
        return width(a[0], a[1]);
    case MB5_K_CLS:
        if (a[0] < 0 || a[0] == 1) {             /* the graphics of VIEW */
            if (pc_draw_clear())
                break;
            if (now.mode && a[0] == 1)
                a[0] = 0;
        }
        if (a[0] == 0) {                         /* not only the lines of VIEW PRINT */
            i = top;
            y = bottom;
            top = 0;
            bottom = now.rows;
            clear();
            row = top = i;
            bottom = y;
            break;
        }
        clear();
        break;
    case MB5_K_CSRLIN:
        return row + 1;
    case MB5_K_LOCATE:
        if ((a[0] != -1 && (a[0] < 1 || a[0] > now.rows)) ||
            (a[1] != -1 && (a[1] < 1 || a[1] > now.columns)) ||
            a[2] < -1 || a[2] > 1)
            return 5;
        hide();
        if (a[0] != -1)
            row = (int)a[0] - 1;
        if (a[1] != -1)
            column = (int)a[1] - 1;
        if (a[2] != -1)
            seen = (int)a[2];
        break;
    case MB5_K_COLOR:
        if (now.mode == 1)                       /* background, palette */
            return pc_ground(a[0], a[1]);
        if (a[0] < -1 || a[1] < -1 || a[0] > (now.depth == 8 ? 255 : 31) ||
            a[1] > (now.mode == 9 ? 63 : 15) || (now.mode && (now.depth < 2 || a[0] > (1 << now.depth) - 1)))
            return 5;
        if (a[0] != -1) {
            front = (int)a[0];
            pc_draw_colour();
        }
        if (now.mode)
            return pc_ground(a[1], -1);
        if (a[1] != -1)
            back = (int)a[1] & 7;
        break;
    case MB5_K_VIEW:
        if (count && (a[0] < 1 || a[1] < a[0] || a[1] > now.rows))
            return 5;
        hide();
        top = count ? (int)a[0] - 1 : 0;
        bottom = count ? (int)a[1] : now.rows;
        column = 0;
        row = top;
        break;
    case MB5_K_BEEP:
        dev_beep();
        break;
    case MB5_K_SLEEP:
        return scr_console(keyword, arg, count);
    }
    return 0;
}

static int from_latin1(int c)
{
    int i;

    for (i = 0; c > 127 && c < 256 && i < 128; i++)
        if (mb5_437[i] == c)
            return i + 128;
    return c > 127 && c < 256 ? '?' : c;
}

static int get_key(int wait, int cursor)
{
    int c;

    if (cursor && window && !shown && column < now.columns) {
        dev_cursor(column, row);
        shown = 1;
    }
    c = dev_key(wait);
    if (wait)
        hide();
    return from_latin1(c);
}

int pc_key(int wait) { return get_key(wait, seen); }

long pc_read_line(char *buffer, long size)
{
    long n = 0;
    char c;
    int k;

    while ((k = get_key(1, 1)) >= 0) {
        c = (char)k;
        if (k == '\r' || k == '\n') {
            pc_write("\n", 1);
            return n;
        }
        if (k == 8 && n) {
            n--;
            if (column)
                column--;
            else if (row > top)
                row--, column = now.columns - 1;
            pc_write(" ", 1);
            column--;
        } else if (k >= 32 && k < 256 && n < size) {
            buffer[n++] = c;
            pc_write(&c, 1);
        }
    }
    return n ? n : -1;
}

int pc_cell(struct mb5_arg *a, int count)
{
    long y = a[0].n - 1, x = a[1].n - 1;

    if (!active || y < 0 || y >= now.rows || x < 0 || x >= now.columns)
        return 5;
    a[0].n = count > 2 && a[2].n ? colour[y][x] : cell[y][x];
    return 0;
}

int pc_graphic(int keyword, int form, struct mb5_arg *a, int count)
{
    hide();
    scr_graphic(0, 0, a, 0);                     /* only looks after the window */
    return pc_draw(keyword, form, a, count, front);
}

/* On a PC a program goes on while there is a tone, but not at the next SOUND.
 * Many use SOUND with a tone nobody hears to wait. */
int pc_sound(int form, struct mb5_arg *a, int count)
{
    double t, rest;

    /* 0 is not in the documentation, but SORTDEMO.BAS of QBasic uses it */
    if ((a[0].d < 37 && a[0].n) || a[0].d < 0 || a[1].d < 0 || a[1].d > 65535)
        return 5;
    if (!a[1].n) {
        snd_quiet(0);
        until = 0;
        return 0;
    }
    for (t = sys_clock(NULL, NULL, NULL); (rest = until - t) > 0 && rest < 4000;
         t = sys_clock(NULL, NULL, NULL))
        if (!dev_wait(rest))
            return 0;
    until = (rest > -.1 && rest <= 0 ? until : t) + a[1].d / 18.2;
    if (a[0].d > 15000 || !a[0].n)
        return 0;
    for (rest = a[1].d; rest > 0; rest -= 77) {
        a[1].d = rest > 77 ? 77 : rest;
        if (snd_play(MB5_K_SOUND, form, a, count))
            break;
    }
    return 0;
}

/* The clock of the Amiga is too slow for short pauses: many of them are added up,
 * and a pause that was too long makes the next one shorter. */
int pc_sleep(double seconds)
{
    static double owed;
    double end;

    owed += seconds > 0 ? seconds : 0;
    if (owed < .02)
        return 0;
    end = sys_clock(NULL, NULL, NULL) + owed;
    while ((owed = end - sys_clock(NULL, NULL, NULL)) > 0 && owed <= seconds + 1)
        if (!dev_wait(owed))
            break;
    if (owed > 0 || owed < -.1)                  /* Ctrl-C, or the clock was set */
        owed = 0;
    return 0;
}

/* Programs count how often they can ask for TIMER to find out how fast the PC is,
 * and wait longer on a faster one. GORILLA.BAS is right with 1000 times a second. */
void pc_hurry(double t)
{
    static double next;

    if (!active)
        return;
    if (next < t || next > t + 1)
        next = t;
    next += .001;
    if (next - t >= .02)
        dev_wait(next - t);
}

static struct mb5_music music;

/* The tones wait in the queue of the sound, their length is added up in until. */
static int play_tone(void *ctx, double hertz, double seconds)
{
    struct mb5_arg a[4];
    double rest = seconds * 18.2;
    int error = 0;

    (void)ctx;
    memset(a, 0, sizeof a);
    a[0].type = a[1].type = 'n';
    a[0].d = hertz ? hertz : 1000;
    a[0].n = (long)a[0].d;
    if (!hertz)
        a[2].type = 'n';                         /* volume 0 */
    for (; rest > 0 && !error; rest -= 77) {
        a[1].d = rest > 77 ? 77 : rest;
        a[1].n = (long)a[1].d;
        error = snd_play(MB5_K_SOUND, MB5_FORM(-1), a, 4);
    }
    until += seconds;
    return error;
}

int pc_play(const char *s, long length)
{
    double t = sys_clock(NULL, NULL, NULL);
    int error;

    if (!music.tempo)
        mb5_music_start(&music);
    if (until < t || until > t + 4000)
        until = t;
    snd_limit(64);                               /* QBasic: 32 notes */
    error = mb5_play(&music, s, length, play_tone, NULL);
    snd_limit(0);
    while (!error && !music.background && (t = until - sys_clock(NULL, NULL, NULL)) > 0 &&
           t < 4000)
        if (!dev_wait(t)) {
            snd_quiet(0);
            until = 0;
            break;
        }
    return error;
}

/* As QBasic does when a program has ended. */
void pc_end(void)
{
    long at[2];

    if (!active || !window)
        return;
    at[0] = now.rows;
    at[1] = 1;
    front = now.depth == 8 ? 15 : now.depth > 3 ? 7 : (1 << now.depth) - 1;
    back = 0;
    top = 0;
    bottom = now.rows;
    pc_console(MB5_K_LOCATE, at, 2);
    pc_write("Press any key to continue", 25);
    while (dev_key(0) >= 0)
        ;
    get_key(1, 0);
}

/* Without a window all that is on the screen is printed now. */
void pc_close(void)
{
    int y, n, last;

    hide();
    if (active)
        dev_close();
    if (active && !window) {
        for (last = now.rows; last; last--) {
            for (n = 0; n < now.columns && cell[last - 1][n] == ' '; n++)
                ;
            if (n < now.columns)
                break;
        }
        for (y = 0; y < last; y++) {
            for (n = now.columns; n && cell[y][n - 1] == ' '; n--)
                ;
            fwrite(cell[y], 1, (size_t)n, stdout);
            putchar('\n');
        }
        fflush(stdout);
    }
    active = window = seen = 0;
    music.tempo = 0;
    until = 0;
}

/* ------------------------------------------------------ characters --- */

/* Frames from 179 to 218: lines of the arms up, right, down and left. */
static const char frames[40][5] = {
    "1010", "1011", "1012", "2021", "0021", "0012", "2022", "2020", "0022", "2002",
    "2001", "1002", "0011", "1100", "1101", "0111", "1110", "0101", "1111", "1210",
    "2120", "2200", "0220", "2202", "0222", "2220", "0202", "2222", "1202", "2101",
    "0212", "0121", "2100", "1200", "0210", "0120", "2121", "1212", "1001", "0110"
};

/* Characters that are in neither: code, then 8 lines of two hex digits. */
static const char *const others[] = {
    "\x01" "7E81A581BD99817E", "\x02" "7EFFDBFFC3E7FF7E", "\x03" "6CFEFEFE7C381000",
    "\x04" "10387CFE7C381000", "\x05" "387C38FEFE7C387C", "\x06" "1010387CFE7C387C",
    "\x07" "0000183C3C180000", "\x08" "FFFFE7C3C3E7FFFF", "\x09" "003C664242663C00",
    "\x0A" "FFC399BDBD99C3FF", "\x0B" "0F070F7DCCCCCC78", "\x0C" "3C6666663C187E18",
    "\x0D" "3F333F303070F0E0", "\x0E" "7F637F636367E6C0", "\x0F" "995A3CE7E73C5A99",
    "\x10" "80E0F8FEF8E08000", "\x11" "020E3EFE3E0E0200", "\x12" "183C7E18187E3C18",
    "\x13" "6666666666006600", "\x14" "7FDBDB7B1B1B1B00", "\x15" "3E63386C6C38CC78",
    "\x16" "000000007E7E7E00", "\x17" "183C7E187E3C18FF", "\x18" "183C7E1818181800",
    "\x19" "181818187E3C1800", "\x1A" "00180CFE0C180000", "\x1B" "003060FE60300000",
    "\x1C" "0000C0C0C0FE0000", "\x1D" "002466FF66240000", "\x1E" "00183C7EFFFF0000",
    "\x1F" "00FFFF7E3C180000", "\x7F" "0010386CC6C6FE00",
    "\x9E" "F8CCCCFAC6CFC6C7", "\x9F" "0E1B183C1818D870", "\xA9" "000000FCC0C00000",
    "\xE0" "000076DCC8DC7600", "\xE2" "00FCCCC0C0C0C000", "\xE3" "00FE6C6C6C6C6C00",
    "\xE4" "FCCC603060CCFC00", "\xE5" "00007ED8D8D87000", "\xE7" "0076DC1818181800",
    "\xE8" "FC3078CCCC7830FC", "\xE9" "386CC6FEC66C3800", "\xEA" "386CC6C66C6CEE00",
    "\xEB" "1C30187CCCCC7800", "\xEC" "00007EDBDB7E0000", "\xED" "060C7EDBDB7E60C0",
    "\xEE" "3860C0F8C0603800", "\xEF" "78CCCCCCCCCCCC00", "\xF0" "00FC00FC00FC0000",
    "\xF2" "603018306000FC00", "\xF3" "183060301800FC00", "\xF4" "0E1B1B1818181818",
    "\xF5" "1818181818D8D870", "\xF7" "0076DC0076DC0000", "\xF9" "0000001818000000",
    "\xFB" "0F0C0C0CEC6C3C1C", "\xFC" "786C6C6C6C000000", "\xFE" "00003C3C3C3C0000"
};

static void fill(unsigned char *g, int x1, int y1, int x2, int y2)
{
    int y;

    for (y = y1; y <= y2; y++)
        g[y] |= (unsigned char)((0xFF >> x1) & (0xFF << (7 - x2)));
}

/* A double line is two lines; each goes on or ends at the nearer or the farther
 * one of those it meets. */
static void frame(unsigned char *g, const char *arm)
{
    int up = arm[0] - '0', right = arm[1] - '0', down = arm[2] - '0', left = arm[3] - '0';
    int two_v = up == 2 || down == 2, two_h = left == 2 || right == 2, side;
    int x[2], y[2], own, other, near, end;

    x[0] = two_v ? 2 : 3;
    x[1] = two_v ? 5 : 3;
    y[0] = two_h ? 2 : 4;
    y[1] = 4;
    if (!left && !right)
        y[0] = y[1] = 4;
    for (side = 0; side < 2; side++) {
        own = side ? right : left;               /* the vertical line on this side */
        other = side ? left : right;
        near = own ? y[0] : down || !other ? 7 : y[1];
        end = up ? near : 8;
        if (up)
            fill(g, x[side], 0, x[side] + 1, end);
        near = own ? y[1] : up || !other ? 0 : y[0];
        if (down)
            fill(g, x[side], near, x[side] + 1, 7);
        own = side ? down : up;                  /* the horizontal line there */
        other = side ? up : down;
        near = own ? x[0] + 1 : right || !other ? 7 : x[1] + 1;
        if (left)
            fill(g, 0, y[side], near, y[side]);
        near = own ? x[1] : left || !other ? 0 : x[0];
        if (right)
            fill(g, near, y[side], 7, y[side]);
    }
}

static int digit(char c) { return c <= '9' ? c - '0' : c - 'A' + 10; }

void pc_glyphs(unsigned char to[256][8], unsigned char latin[256][8])
{
    static const unsigned char shades[3][2] = {{0x22, 0x88}, {0x55, 0xAA}, {0xDD, 0x77}};
    unsigned i, y;

    memset(to, 0, 256 * 8);
    for (i = 32; i < 127; i++)
        memcpy(to[i], latin[i], 8);
    for (i = 0; i < 128; i++)
        if (mb5_437[i])
            memcpy(to[i + 128], latin[mb5_437[i]], 8);
    for (i = 0; i < 3; i++)
        for (y = 0; y < 8; y++)
            to[176 + i][y] = shades[i][y & 1];
    for (i = 0; i < 40; i++)
        frame(to[179 + i], frames[i]);
    fill(to[219], 0, 0, 7, 7);
    fill(to[220], 0, 4, 7, 7);
    fill(to[221], 0, 0, 3, 7);
    fill(to[222], 4, 0, 7, 7);
    fill(to[223], 0, 0, 7, 3);
    for (i = 0; i < sizeof others / sizeof *others; i++)
        for (y = 0; y < 8; y++)
            to[(unsigned char)others[i][0]][y] =
                (unsigned char)(digit(others[i][2 * y + 1]) << 4 | digit(others[i][2 * y + 2]));
}
