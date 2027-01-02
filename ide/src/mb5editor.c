/*
 * MUIBasic5 - MB5Editor, a subclass of TextEditor.mcc with syntax colours.
 *
 * How it learns about changes: TextEditor.mcc registers its event handler
 * with ehn_Class set to itself, so MUIM_HandleEvent never reaches a subclass.
 * But after every change it sets MUIA_TextEditor_ContentsChanged on the
 * object, and that OM_SET does arrive here. The attribute is switched back
 * to FALSE each time; otherwise only the first change would be reported.
 *
 * The colours already stored in a line are read back with the plain export
 * hook ("ESC p[n]"), and only the differing parts are changed: every
 * SetBlock walks the line list from the top and redraws the line.
 *
 * Even so a SetBlock takes about 15 ms on a 68030/50, so typing only notes
 * which lines need new colours. They get them as soon as no change has come
 * for some ticks of a timer, visible lines first. The work is cut into short
 * pieces, because a key has to wait for the end of a piece: MUI may have
 * taken its message from the port before it calls the timer method.
 */
#include <string.h>
#include <proto/exec.h>
#include <proto/dos.h>
#include <proto/graphics.h>
#include <proto/intuition.h>
#include <proto/utility.h>
#include <proto/muimaster.h>
#include <clib/alib_protos.h>
#include "mb5editor.h"
#include "mb5_lex.h"

#define MAX_COLUMNS 1024   /* longer lines stay uncoloured behind this */
#define ANY_COLOUR  0xff   /* blanks: the colour does not show */
#define TICK_MS     40
#define TICK_PAUSE  3      /* ticks without a change before colouring starts */
#define LOOK_MS     200    /* the word below the mouse */
#define WORD_SIZE   32
#define TICK_WORK   2      /* then work 1 to 2 fiftieths of a second per tick */

enum { C_NORMAL, C_KEYWORD, C_STRING, C_NUMBER, C_COMMENT, COLOURS };

/* For pens 1.. of the colour map */
const ULONG mb5editor_rgb[MB5_COLOURS] = { 0x0000a0, 0x900000, 0x006000, 0x606060 };

struct Data {
    LONG  pens[COLOURS];      /* pens[0] belongs to colour 1 */
    LONG  got[COLOURS];       /* as MUI_ObtainPen() returned them */
    BOOL  have_pens, have_specs;
    struct MUI_PenSpec specs[MB5_COLOURS];
    BOOL  hover, shown, looking;
    LONG  look_x, look_y;     /* column and line at the last look */
    ULONG look_edits;
    char  word[WORD_SIZE];
    struct MUI_InputHandlerNode look;
    Object *wide;             /* horizontal slider */
    BOOL  highlight;
    BOOL  modified;
    LONG  dialect;
    BOOL  busy;               /* ignore changes made by this class */
    LONG  lines;              /* line count after the last change */
    ULONG edits, blocks;
    LONG  dirty_first, dirty_last;   /* lines to colour; none if last < first */
    LONG  seen_first, seen_next;     /* progress in the visible part of them */
    ULONG tick_edits;                /* edits at the last tick */
    LONG  work_start;                /* of the current piece, in 1/50 s */
    LONG  tick_pause;                /* ticks since the last change */
    BOOL  setup, ticking;
    struct MUI_InputHandlerNode tick;
    LONG *stop;               /* breakpoints, lines from 1, in order */
    LONG  stops, stop_room;
    LONG  current;            /* line of the debugger */
    LONG  capitals;           /* enum mb5_dialect, or 0 */
    LONG  ended_first, ended_last;   /* lines RETURN has ended; none if last < first */
    ULONG marks;
    char  text[MAX_COLUMNS];
    UBYTE have[MAX_COLUMNS], want[MAX_COLUMNS];
};

struct MUI_CustomClass *MB5EditorClass;

static UBYTE colour_of(enum mb5_class cls)
{
    switch (cls) {
        case MB5_T_KEYWORD: return C_KEYWORD;
        case MB5_T_STRING:  return C_STRING;
        case MB5_T_NUMBER:  return C_NUMBER;
        case MB5_T_COMMENT: return C_COMMENT;
        default:            return C_NORMAL;
    }
}

static void super_set(struct IClass *cl, Object *obj, ULONG tag, IPTR value)
{
    struct TagItem tags[3];

    tags[0].ti_Tag = MUIA_NoNotify; tags[0].ti_Data = TRUE;
    tags[1].ti_Tag = tag;           tags[1].ti_Data = value;
    tags[2].ti_Tag = TAG_DONE;      tags[2].ti_Data = 0;
    DoSuperMethod(cl, obj, OM_SET, (IPTR)tags, NULL);
}

static LONG super_get(struct IClass *cl, Object *obj, ULONG attr)
{
    IPTR value = 0;
    DoSuperMethod(cl, obj, OM_GET, attr, (IPTR)&value);
    return (LONG)value;
}

/* Splits an exported line into d->text and d->have. Returns its length. */
static LONG read_line(struct Data *d, const char *s)
{
    LONG n = 0;
    UBYTE colour = C_NORMAL;

    while (*s && *s != '\n' && n < MAX_COLUMNS) {
        if (*s == '\033' && s[1] == 'p' && s[2] == '[') {
            LONG v = 0;
            for (s += 3; *s >= '0' && *s <= '9'; s++)
                v = v * 10 + *s - '0';
            if (*s == ']')
                s++;
            colour = (UBYTE)v;
        } else if (*s == '\033' && s[1]) {
            s += 2;                       /* style; MB5Editor sets none */
        } else {
            d->have[n] = colour;
            d->text[n++] = *s++;
        }
    }
    return n;
}

static LONG fiftieths(void)
{
    struct DateStamp ds;
    DateStamp(&ds);
    return ds.ds_Minute * 60 * TICKS_PER_SECOND + ds.ds_Tick;
}

/* The user has done something, or this piece of work has taken long enough. */
static BOOL must_stop(Object *obj, struct Data *d)
{
    struct Window *w = _window(obj);
    if (w && w->UserPort && !IsListEmpty(&w->UserPort->mp_MsgList))
        return TRUE;
    return (ULONG)(fiftieths() - d->work_start) >= TICK_WORK;
}

/* With "yield" the line may stay unfinished (*done FALSE), see must_stop(). */
static ULONG colour_line(struct IClass *cl, Object *obj, struct Data *d, LONG y,
                         BOOL yield, BOOL *done)
{
    struct mb5_lexer lx;
    struct mb5_token t;
    ULONG wrong = 0;
    LONG n, i, j, end;
    STRPTR line = (STRPTR)DoSuperMethod(cl, obj, MUIM_TextEditor_ExportBlock,
        MUIF_TextEditor_ExportBlock_FullLines |
        MUIF_TextEditor_ExportBlock_TakeBlock, 0, y, 0, y);

    *done = TRUE;
    if (!line)
        return 0;
    n = read_line(d, (const char *)line);
    FreeVec(line);

    memset(d->want, ANY_COLOUR, n);
    mb5_lex_init(&lx, d->text, n);
    lx.dialect = (enum mb5_dialect)d->dialect;
    while (mb5_lex_next(&lx, &t) != MB5_T_END)
        memset(d->want + t.start, colour_of(t.cls), t.length);

    for (i = 0; i < n; i = end) {
        UBYTE c = d->want[i];
        end = i + 1;
        if (c == ANY_COLOUR || c == d->have[i])
            continue;
        for (j = end; j < n && (d->want[j] == c || d->want[j] == ANY_COLOUR); j++)
            if (d->want[j] == c && d->have[j] != c)
                end = j + 1;
        if (yield && must_stop(obj, d)) {
            *done = FALSE;
            break;
        }
        wrong += end - i;
        d->blocks++;
        DoSuperMethod(cl, obj, MUIM_TextEditor_SetBlock, i, y, end, y,
                      MUIF_TextEditor_SetBlock_Color, c);
    }
    return wrong;
}

static ULONG colour_lines(struct IClass *cl, Object *obj, LONG first, LONG last)
{
    struct Data *d = INST_DATA(cl, obj);
    BOOL busy = d->busy, done;
    ULONG wrong = 0;

    if (first < 0)
        first = 0;
    if (last >= d->lines)
        last = d->lines - 1;
    d->busy = TRUE;
    for (; first <= last; first++)
        wrong += colour_line(cl, obj, d, first, FALSE, &done);
    d->busy = busy;
    return wrong;
}

static void tick_stop(Object *obj, struct Data *d)
{
    if (d->ticking)
        DoMethod(_app(obj), MUIM_Application_RemInputHandler, (IPTR)&d->tick);
    d->ticking = FALSE;
}

static void tick_start(Object *obj, struct Data *d)
{
    if (d->ticking || !d->setup ||
        (d->dirty_last < d->dirty_first && d->ended_last < d->ended_first))
        return;
    d->tick.ihn_Object = obj;
    d->tick.ihn_Millis = TICK_MS;
    d->tick.ihn_Flags  = MUIIHNF_TIMER;
    d->tick.ihn_Method = MUIM_MB5Editor_Tick;
    d->tick_edits = d->edits;
    d->tick_pause = 0;
    DoMethod(_app(obj), MUIM_Application_AddInputHandler, (IPTR)&d->tick);
    d->ticking = TRUE;
}

static void dirty_none(struct Data *d)
{
    d->dirty_first = 0;
    d->dirty_last = -1;
    d->seen_first = -1;
}

static void dirty_add(struct Data *d, LONG first, LONG last)
{
    if (d->dirty_last < d->dirty_first) {
        d->dirty_first = first;
        d->dirty_last = last;
    } else {
        if (first < d->dirty_first)
            d->dirty_first = first;
        if (last > d->dirty_last)
            d->dirty_last = last;
    }
    d->seen_first = -1;
}

static IPTR get_text(struct IClass *cl, Object *obj);

/* Is the beginning of line y, from 0, inside a comment of several lines? */
static int comment_at(struct IClass *cl, Object *obj, struct Data *d, LONG y)
{
    int in_comment = 0;
    char *text, *s, *end;

    if (d->capitals == MB5_AMIGABASIC || !(text = (char *)get_text(cl, obj)))
        return 0;
    for (s = text; y > 0 && (s = strchr(s, '\n')); y--)
        s++;
    if (s) {
        end = s;
        *end = '\0';
        if (strchr(text, '{') || strstr(text, "/*"))
            mb5_lex_capitals(text, end - text, (enum mb5_dialect)d->capitals, &in_comment);
    }
    FreeVec(text);
    return in_comment;
}

/* The keywords of one line in capitals; two steps for undo. Not in text_changed():
 * there TextEditor.mcc is still busy with the key. */
static void capital_line(struct IClass *cl, Object *obj, struct Data *d, LONG y)
{
    static char now[MAX_COLUMNS];
    BOOL busy = d->busy;
    LONG n, i, first, last, x, line;
    int in_comment;
    char *buffer, *out;
    UBYTE colour = C_NORMAL;
    STRPTR s;

    if (!d->capitals || y < 0 || y >= d->lines ||
        super_get(cl, obj, MUIA_TextEditor_AreaMarked))
        return;
    in_comment = comment_at(cl, obj, d, y);
    d->busy = TRUE;
    s = (STRPTR)DoSuperMethod(cl, obj, MUIM_TextEditor_ExportBlock,
        MUIF_TextEditor_ExportBlock_FullLines |
        MUIF_TextEditor_ExportBlock_TakeBlock, 0, y, 0, y);
    n = s ? read_line(d, (const char *)s) : 0;
    FreeVec(s);
    CopyMem(d->text, now, n);
    if (mb5_lex_capitals(now, n, (enum mb5_dialect)d->capitals, &in_comment)) {
        for (first = 0; now[first] == d->text[first]; first++)
            ;
        for (last = n - 1; now[last] == d->text[last]; last--)
            ;
        buffer = out = AllocVec((last - first + 1) * 6 + 6, MEMF_ANY);
        if (buffer) {
            for (i = first; i <= last; i++) {
                if (d->have[i] != colour) {
                    colour = d->have[i];
                    *out++ = '\033'; *out++ = 'p'; *out++ = '[';
                    *out++ = '0' + colour; *out++ = ']';
                }
                *out++ = now[i];
            }
            *out = '\0';
            x = super_get(cl, obj, MUIA_TextEditor_CursorX);
            line = super_get(cl, obj, MUIA_TextEditor_CursorY);
            DoSuperMethod(cl, obj, MUIM_TextEditor_MarkText, first, y, last + 1, y);
            DoSuperMethod(cl, obj, MUIM_TextEditor_Replace, (IPTR)buffer, 0);
            FreeVec(buffer);
            super_set(cl, obj, MUIA_TextEditor_ContentsChanged, FALSE);
            SetAttrs(obj, MUIA_TextEditor_CursorY, line, TAG_DONE);
            SetAttrs(obj, MUIA_TextEditor_CursorX, x, TAG_DONE);
            d->edits++;
            if (d->highlight)
                dirty_add(d, y, y);
        }
    }
    d->busy = busy;
}

/* Colours line after line while the user does nothing. */
static void tick(struct IClass *cl, Object *obj)
{
    struct Data *d = INST_DATA(cl, obj);
    LONG height, top, bottom;
    BOOL done = TRUE;

    if (d->ended_first <= d->ended_last) {
        capital_line(cl, obj, d, d->ended_first++);
        return;
    }
    if (d->tick_edits != d->edits) {      /* still typing */
        d->tick_edits = d->edits;
        d->tick_pause = 0;
        return;
    }
    if (++d->tick_pause < TICK_PAUSE)
        return;
    d->work_start = fiftieths();
    if (d->dirty_first < 0)
        d->dirty_first = 0;
    if (d->dirty_last >= d->lines)
        d->dirty_last = d->lines - 1;
    height = super_get(cl, obj, MUIA_TextEditor_Prop_DeltaFactor);
    if (height < 1)
        height = 1;
    top = super_get(cl, obj, MUIA_TextEditor_Prop_First) / height;
    bottom = top + super_get(cl, obj, MUIA_TextEditor_Prop_Visible) / height;
    if (d->seen_first != top) {           /* new lines or scrolled */
        d->seen_first = top;
        d->seen_next = top > d->dirty_first ? top : d->dirty_first;
    }
    if (bottom > d->dirty_last)
        bottom = d->dirty_last;

    d->busy = TRUE;
    while (done && !must_stop(obj, d)) {
        /* Visible lines are looked at twice; that costs no SetBlock. */
        if (d->seen_next <= bottom) {
            colour_line(cl, obj, d, d->seen_next, TRUE, &done);
            d->seen_next += done;
        } else if (d->dirty_first <= d->dirty_last) {
            colour_line(cl, obj, d, d->dirty_first, TRUE, &done);
            d->dirty_first += done;
        } else {
            dirty_none(d);
            tick_stop(obj, d);
            break;
        }
    }
    d->busy = FALSE;
}

/* ---- breakpoints */

static void marks_changed(Object *obj, struct Data *d)
{
    d->marks++;
    set(obj, MUIA_MB5Editor_Marks, d->marks);    /* for the line numbers */
}

static void toggle_stop(Object *obj, struct Data *d, LONG line)
{
    LONG i, k, *more;

    if (line < 1 || line > d->lines)
        return;
    for (i = 0; i < d->stops && d->stop[i] < line; i++)
        ;
    if (i < d->stops && d->stop[i] == line) {
        for (d->stops--; i < d->stops; i++)
            d->stop[i] = d->stop[i + 1];
    } else {
        if (d->stops == d->stop_room) {
            more = AllocVec((d->stop_room + 16) * sizeof *more, MEMF_ANY);
            if (!more)
                return;
            if (d->stop)
                CopyMem(d->stop, more, d->stops * sizeof *more);
            FreeVec(d->stop);
            d->stop = more;
            d->stop_room += 16;
        }
        for (k = d->stops++; k > i; k--)
            d->stop[k] = d->stop[k - 1];
        d->stop[i] = line;
    }
    marks_changed(obj, d);
}

static LONG next_stop(const struct Data *d, LONG line)
{
    LONG i;

    for (i = 0; i < d->stops; i++)
        if (d->stop[i] > line)
            return d->stop[i];
    return 0;
}

/* So many lines were added, or deleted if it is less than 0, above or below the
 * cursor in line y, from 0. Breakpoints in deleted lines are gone. */
static void move_stops(struct IClass *cl, Object *obj, struct Data *d, LONG y, LONG added)
{
    LONG i, k = 0, line, first = added > 0 ? y - added + 1 : y + 1;

    if (!d->stops || !added)
        return;
    /* RETURN at the beginning of a line moves that line too */
    if (added > 0 && !super_get(cl, obj, MUIA_TextEditor_CursorX)) {
        STRPTR s = (STRPTR)DoSuperMethod(cl, obj, MUIM_TextEditor_ExportBlock,
            MUIF_TextEditor_ExportBlock_FullLines |
            MUIF_TextEditor_ExportBlock_TakeBlock, 0, y - added, 0, y - added);
        if (s && (!*s || *s == '\n'))
            first--;
        FreeVec(s);
    }
    for (i = 0; i < d->stops; i++) {
        line = d->stop[i];
        if (line > first) {
            if (added < 0 && line <= first - added)
                continue;
            line += added;
        }
        d->stop[k++] = line;
    }
    d->stops = k;
    marks_changed(obj, d);
}

/* The text has changed somewhere around the cursor. */
static void text_changed(struct IClass *cl, Object *obj)
{
    struct Data *d = INST_DATA(cl, obj);
    LONG y = super_get(cl, obj, MUIA_TextEditor_CursorY);
    LONG lines = super_get(cl, obj, MUIA_TextEditor_Prop_Entries);
    LONG added = lines - d->lines;

    d->busy = TRUE;
    super_set(cl, obj, MUIA_TextEditor_ContentsChanged, FALSE);
    d->busy = FALSE;
    d->lines = lines;
    move_stops(cl, obj, d, y, added);
    d->edits++;
    if (!d->modified)
        set(obj, MUIA_MB5Editor_Modified, TRUE);
    if (d->capitals && added == 1 && y > 0 &&    /* RETURN, and not redo */
        !super_get(cl, obj, MUIA_TextEditor_RedoAvailable)) {
        if (d->ended_last < d->ended_first || y - 1 < d->ended_first)
            d->ended_first = y - 1;
        d->ended_last = y - 1;
    } else if (added) {
        d->ended_last = d->ended_first - 1;
    }
    if (!d->highlight) {
        tick_start(obj, d);
        return;
    }
    /* Lines that still wait may have moved by as much as was inserted or
       deleted; a few lines too many do no harm. */
    if (d->dirty_first <= d->dirty_last) {
        if (added > 0)
            d->dirty_last += added;
        else
            d->dirty_first += added;
    }
    if (added < 0)
        added = 0;
    /* After undo the cursor may be in front of the lines that came back. */
    dirty_add(d, y - added, added > 1 ? y + added : y);
    tick_start(obj, d);
}

/* Loading: put the colours into the text. Much cheaper than SetBlock. */
static ULONG set_text(struct IClass *cl, Object *obj, CONST_STRPTR text)
{
    struct Data *d = INST_DATA(cl, obj);
    const char *s = (const char *)text;
    char *buffer = NULL;

    d->busy = TRUE;
    if (d->highlight) {
        /* First pass: count, second pass: write. "ESC p[n]" is 5 characters. */
        ULONG need = 1, pass;
        for (pass = 0; pass < 2; pass++) {
            char *out = buffer;
            const char *line = s;
            need = 1;
            while (*line) {
                const char *nl = strchr(line, '\n');
                LONG length = nl ? nl - line + 1 : (LONG)strlen(line);
                LONG done = 0;
                UBYTE colour = C_NORMAL;
                struct mb5_lexer lx;
                struct mb5_token t;

                mb5_lex_init(&lx, line, length);
                lx.dialect = (enum mb5_dialect)d->dialect;
                while (mb5_lex_next(&lx, &t) != MB5_T_END) {
                    UBYTE c = colour_of(t.cls);
                    if (c == colour)
                        continue;
                    colour = c;
                    need += 5;
                    if (out) {
                        CopyMem((APTR)(line + done), out, t.start - done);
                        out += t.start - done;
                        *out++ = '\033'; *out++ = 'p'; *out++ = '[';
                        *out++ = '0' + c; *out++ = ']';
                    }
                    done = t.start;
                }
                need += length;
                if (out) {
                    CopyMem((APTR)(line + done), out, length - done);
                    out += length - done;
                }
                line += length;
            }
            if (out)
                *out = '\0';
            else if (!(buffer = AllocVec(need, MEMF_ANY)))
                break;                    /* then load without colours */
        }
    }
    super_set(cl, obj, MUIA_TextEditor_Contents,
              (IPTR)(buffer ? (CONST_STRPTR)buffer : text));
    FreeVec(buffer);
    super_set(cl, obj, MUIA_TextEditor_ContentsChanged, FALSE);
    d->lines = super_get(cl, obj, MUIA_TextEditor_Prop_Entries);
    d->busy = FALSE;
    d->stops = d->current = 0;
    d->ended_last = d->ended_first - 1;
    dirty_none(d);
    tick_stop(obj, d);
    set(obj, MUIA_MB5Editor_Modified, FALSE);
    return TRUE;
}

/* The export hook for files leaves the colours out. */
static IPTR get_text(struct IClass *cl, Object *obj)
{
    struct Data *d = INST_DATA(cl, obj);
    BOOL busy = d->busy;
    IPTR text;

    d->busy = TRUE;
    super_set(cl, obj, MUIA_TextEditor_ExportHook, MUIV_TextEditor_ExportHook_NoStyle);
    text = DoSuperMethod(cl, obj, MUIM_TextEditor_ExportText);
    super_set(cl, obj, MUIA_TextEditor_ExportHook, MUIV_TextEditor_ExportHook_Plain);
    d->busy = busy;
    return text;
}

static void free_pens(Object *obj, struct Data *d)
{
    LONG i;
    if (d->have_pens)
        for (i = 0; i < COLOURS - 1; i++) {
            if (d->got[i] != -1)
                MUI_ReleasePen(muiRenderInfo(obj), d->got[i]);
            else
                ReleasePen(_screen(obj)->ViewPort.ColorMap, d->pens[i]);
        }
    d->have_pens = FALSE;
}

static void get_pens(Object *obj, struct Data *d)
{
    LONG i;
    for (i = 0; i < COLOURS - 1; i++) {
        ULONG c = mb5editor_rgb[i];

        d->got[i] = d->have_specs ? MUI_ObtainPen(muiRenderInfo(obj), &d->specs[i], 0) : -1;
        if (d->got[i] != -1) {                   /* other values below 0 are good */
            d->pens[i] = MUIPEN(d->got[i]);
            continue;
        }
        d->pens[i] = ObtainBestPen(_screen(obj)->ViewPort.ColorMap,
            ((c >> 16) & 255) * 0x01010101UL, ((c >> 8) & 255) * 0x01010101UL,
            (c & 255) * 0x01010101UL,
            OBP_Precision, PRECISION_GUI, OBP_FailIfBad, FALSE, TAG_DONE);
    }
    d->have_pens = TRUE;
}

/* New colours from the settings */
static void set_colours(Object *obj, struct Data *d, const struct MUI_PenSpec *specs)
{
    if (d->have_specs && !memcmp(d->specs, specs, sizeof d->specs))
        return;
    CopyMem((APTR)specs, d->specs, sizeof d->specs);
    d->have_specs = TRUE;
    if (!d->setup)
        return;
    free_pens(obj, d);
    get_pens(obj, d);
    if (d->shown)
        MUI_Redraw(obj, MADF_DRAWOBJECT);
    marks_changed(obj, d);
}

/* ---- the word below the mouse */

static void tell_word(Object *obj, struct Data *d, const char *word, LONG length)
{
    if (length >= WORD_SIZE)
        length = 0;
    if ((LONG)strlen(d->word) == length && !memcmp(d->word, word, length))
        return;
    CopyMem((APTR)word, d->word, length);
    d->word[length] = '\0';
    set(obj, MUIA_MB5Editor_Word, d->word);
}

static BOOL in_word(char c)
{
    return (c >= '0' && c <= '9') || (c >= 'A' && c <= 'Z') || (c >= 'a' && c <= 'z') ||
           c == '_' || c == '.';
}

/* A whole word even if only a part of it is marked. Like a keyword it may end with $;
 * the other signs for types do not belong to keywords. */
static const char *word_here(struct IClass *cl, Object *obj, struct Data *d)
{
    static char word[WORD_SIZE];
    ULONG x = 0, y = 0, x2, y2;
    LONG n = 0, from, to;
    BOOL busy = d->busy, marked;
    STRPTR line;

    *word = '\0';
    marked = DoSuperMethod(cl, obj, MUIM_TextEditor_BlockInfo, (IPTR)&x, (IPTR)&y,
                           (IPTR)&x2, (IPTR)&y2) != 0;
    if (!marked) {
        x = super_get(cl, obj, MUIA_TextEditor_CursorX);
        y = super_get(cl, obj, MUIA_TextEditor_CursorY);
    }
    d->busy = TRUE;
    line = (STRPTR)DoSuperMethod(cl, obj, MUIM_TextEditor_ExportBlock,
        MUIF_TextEditor_ExportBlock_FullLines |
        MUIF_TextEditor_ExportBlock_TakeBlock, 0, y, 0, y);
    d->busy = busy;
    if (line)
        n = read_line(d, (const char *)line);
    FreeVec(line);
    from = (LONG)x < n ? (LONG)x : n;
    if (marked)
        while (from < n && !in_word(d->text[from]))
            from++;
    if (from && from <= n && d->text[from - 1] == '$' &&
        (from == n || !in_word(d->text[from])))
        from--;                                  /* the cursor behind LEFT$ */
    for (to = from; to < n && in_word(d->text[to]); to++)
        ;
    while (from && in_word(d->text[from - 1]))
        from--;
    if (to > from && to < n && d->text[to] == '$')
        to++;
    if (to > from && to - from < WORD_SIZE) {
        CopyMem(d->text + from, word, to - from);
        word[to - from] = '\0';
    }
    return word;
}

/* The column at so many pixels from the start of the line, or -1 */
static LONG column_at(struct IClass *cl, Object *obj, const char *s, LONG n, LONG x)
{
    struct TextFont *font = (struct TextFont *)super_get(cl, obj, MUIA_Font);
    LONG wide = font ? font->tf_XSize : 0, tab, i, at = 0;

    if (wide < 1 || (font->tf_Flags & FPF_PROPORTIONAL))
        return -1;
    tab = super_get(cl, obj, MUIA_TextEditor_TabSize) * wide;
    for (i = 0; i < n; i++) {
        at += s[i] == '\t' && tab > 0 ? tab - at % tab : wide;
        if (x < at)
            return i;
    }
    return -1;
}

static void look(struct IClass *cl, Object *obj)
{
    struct Data *d = INST_DATA(cl, obj);
    struct Window *w = _window(obj);
    LONG x, y, height, n, column;
    Object *slider;
    IPTR first = 0;
    struct mb5_lexer lx;
    struct mb5_token t;
    STRPTR line;
    BOOL busy = d->busy;

    if (!w)
        return;
    x = w->MouseX;
    y = w->MouseY;
    height = super_get(cl, obj, MUIA_TextEditor_Prop_DeltaFactor);
    if (!(w->Flags & WFLG_WINDOWACTIVE) || height < 1 || x < _mleft(obj) ||
        x > _mright(obj) || y < _mtop(obj) || y > _mbottom(obj)) {
        d->look_y = -1;
        tell_word(obj, d, "", 0);
        return;
    }
    if ((slider = d->wide))
        get(slider, MUIA_Prop_First, &first);
    x += (LONG)first - _mleft(obj);
    y = (super_get(cl, obj, MUIA_TextEditor_Prop_First) + y - _mtop(obj)) / height;
    if (x == d->look_x && y == d->look_y && d->edits == d->look_edits)
        return;
    d->look_x = x;
    d->look_y = y;
    d->look_edits = d->edits;
    if (y >= d->lines) {
        tell_word(obj, d, "", 0);
        return;
    }
    d->busy = TRUE;
    line = (STRPTR)DoSuperMethod(cl, obj, MUIM_TextEditor_ExportBlock,
        MUIF_TextEditor_ExportBlock_FullLines |
        MUIF_TextEditor_ExportBlock_TakeBlock, 0, y, 0, y);
    d->busy = busy;
    if (!line)
        return;
    n = read_line(d, (const char *)line);
    FreeVec(line);
    column = column_at(cl, obj, d->text, n, x);
    mb5_lex_init(&lx, d->text, n);
    lx.dialect = (enum mb5_dialect)d->dialect;
    while (column >= 0 && mb5_lex_next(&lx, &t) != MB5_T_END)
        if (column < t.start + t.length) {
            if (column >= t.start && t.cls == MB5_T_KEYWORD) {
                tell_word(obj, d, d->text + t.start, t.length);
                return;
            }
            break;
        }
    tell_word(obj, d, "", 0);
}

static void look_stop(Object *obj, struct Data *d)
{
    if (d->looking)
        DoMethod(_app(obj), MUIM_Application_RemInputHandler, (IPTR)&d->look);
    d->looking = FALSE;
    d->look_y = -1;
    tell_word(obj, d, "", 0);
}

static void look_start(Object *obj, struct Data *d)
{
    if (d->looking || !d->hover || !d->shown)
        return;
    d->look.ihn_Object = obj;
    d->look.ihn_Millis = LOOK_MS;
    d->look.ihn_Flags  = MUIIHNF_TIMER;
    d->look.ihn_Method = MUIM_MB5Editor_Look;
    d->look_y = -1;
    DoMethod(_app(obj), MUIM_Application_AddInputHandler, (IPTR)&d->look);
    d->looking = TRUE;
}

static IPTR editor_new(struct IClass *cl, Object *obj, struct opSet *msg)
{
    struct TagItem tags[] = {
        { MUIA_TextEditor_FixedFont,  TRUE },
        { MUIA_TextEditor_RGBMode,    FALSE },
        { MUIA_TextEditor_WrapMode,   MUIV_TextEditor_WrapMode_NoWrap },
        { MUIA_TextEditor_ImportHook, MUIV_TextEditor_ImportHook_Plain },
        { MUIA_TextEditor_ExportHook, MUIV_TextEditor_ExportHook_Plain },
        { TAG_MORE, 0 }
    };
    struct opSet mine = *msg;
    struct Data *d;

    tags[5].ti_Data = (IPTR)msg->ops_AttrList;
    mine.ops_AttrList = tags;
    obj = (Object *)DoSuperMethodA(cl, obj, (Msg)&mine);
    if (!obj)
        return 0;
    d = INST_DATA(cl, obj);
    d->highlight = GetTagData(MUIA_MB5Editor_Highlight, TRUE, msg->ops_AttrList);
    d->dialect = GetTagData(MUIA_MB5Editor_Dialect, MB5_AMIGABASIC, msg->ops_AttrList);
    d->wide = (Object *)GetTagData(MUIA_TextEditor_HorizontalSlider, 0, msg->ops_AttrList);
    d->lines = 1;
    d->ended_last = -1;
    dirty_none(d);
    super_set(cl, obj, MUIA_TextEditor_ColorMap, (IPTR)d->pens);
    return (IPTR)obj;
}

static IPTR editor_dispatcher(struct IClass *cl __asm__("a0"),
                              Object *obj __asm__("a2"), Msg msg __asm__("a1"))
{
    struct Data *d;
    IPTR result;

    switch (msg->MethodID) {
        case OM_NEW:
            return editor_new(cl, obj, (struct opSet *)msg);

        case OM_DISPOSE:
            d = INST_DATA(cl, obj);
            FreeVec(d->stop);
            d->stop = NULL;
            d->stops = 0;
            break;

        case OM_SET: {
            struct TagItem *list = ((struct opSet *)msg)->ops_AttrList, *t;
            d = INST_DATA(cl, obj);
            if ((t = FindTagItem(MUIA_MB5Editor_Highlight, list))) {
                BOOL on = t->ti_Data != 0;
                if (on && !d->highlight) {
                    dirty_add(d, 0, d->lines - 1);
                    tick_start(obj, d);
                } else if (!on) {
                    dirty_none(d);
                    tick_stop(obj, d);
                }
                d->highlight = on;
            }
            if ((t = FindTagItem(MUIA_MB5Editor_Colours, list)) && t->ti_Data)
                set_colours(obj, d, (const struct MUI_PenSpec *)t->ti_Data);
            if ((t = FindTagItem(MUIA_MB5Editor_Hover, list))) {
                d->hover = t->ti_Data != 0;
                if (d->hover)
                    look_start(obj, d);
                else
                    look_stop(obj, d);
            }
            if ((t = FindTagItem(MUIA_MB5Editor_Capitals, list)))
                d->capitals = t->ti_Data;
            if ((t = FindTagItem(MUIA_MB5Editor_Modified, list)))
                d->modified = t->ti_Data != 0;
            if ((t = FindTagItem(MUIA_MB5Editor_Current, list)) &&
                d->current != (LONG)t->ti_Data) {
                d->current = t->ti_Data;
                marks_changed(obj, d);
            }
            if ((t = FindTagItem(MUIA_MB5Editor_Dialect, list)) &&
                d->dialect != (LONG)t->ti_Data) {
                d->dialect = t->ti_Data;
                if (d->highlight) {
                    dirty_add(d, 0, d->lines - 1);
                    tick_start(obj, d);
                }
            }
            result = DoSuperMethodA(cl, obj, msg);
            /* Undoing the first change sets ContentsChanged to FALSE, which it
               already is here, so nobody would tell. */
            if (!d->busy &&
                (GetTagData(MUIA_TextEditor_ContentsChanged, FALSE, list) ||
                 (d->setup && d->edits &&
                  !GetTagData(MUIA_TextEditor_UndoAvailable, TRUE, list))))
                text_changed(cl, obj);
            return result;
        }

        case OM_GET: {
            struct opGet *g = (struct opGet *)msg;
            d = INST_DATA(cl, obj);
            switch (g->opg_AttrID) {
                case MUIA_MB5Editor_Highlight: *g->opg_Storage = d->highlight; return TRUE;
                case MUIA_MB5Editor_Modified:  *g->opg_Storage = d->modified;  return TRUE;
                case MUIA_MB5Editor_Dialect:   *g->opg_Storage = d->dialect;   return TRUE;
                case MUIA_MB5Editor_Current:   *g->opg_Storage = d->current;   return TRUE;
                case MUIA_MB5Editor_Marks:     *g->opg_Storage = d->marks;     return TRUE;
                case MUIA_MB5Editor_StopPen:   *g->opg_Storage = d->pens[C_STRING - 1]; return TRUE;
                case MUIA_MB5Editor_CurrentPen: *g->opg_Storage = d->pens[C_KEYWORD - 1]; return TRUE;
                case MUIA_MB5Editor_WordHere:  *g->opg_Storage = (IPTR)word_here(cl, obj, d); return TRUE;
                case MUIA_MB5Editor_Word:      *g->opg_Storage = (IPTR)d->word; return TRUE;
                case MUIA_MB5Editor_Edits:     *g->opg_Storage = d->edits;     return TRUE;
                case MUIA_MB5Editor_Blocks:    *g->opg_Storage = d->blocks;    return TRUE;
                case MUIA_MB5Editor_Lines:     *g->opg_Storage = d->lines;     return TRUE;
                case MUIA_MB5Editor_Pending:
                    *g->opg_Storage = d->dirty_first <= d->dirty_last;
                    return TRUE;
            }
            break;
        }

        case MUIM_Setup:
            if (!DoSuperMethodA(cl, obj, msg))
                return FALSE;
            d = INST_DATA(cl, obj);
            get_pens(obj, d);
            d->setup = TRUE;
            return TRUE;

        case MUIM_Show:
            /* TextEditor.mcc counts the lines here; before, it reports 0. */
            result = DoSuperMethodA(cl, obj, msg);
            d = INST_DATA(cl, obj);
            d->lines = super_get(cl, obj, MUIA_TextEditor_Prop_Entries);
            tick_start(obj, d);
            d->shown = TRUE;
            look_start(obj, d);
            return result;

        case MUIM_Hide:
            d = INST_DATA(cl, obj);
            tick_stop(obj, d);
            look_stop(obj, d);
            d->shown = FALSE;
            break;

        case MUIM_MB5Editor_Look:
            look(cl, obj);
            return 0;

        case MUIM_MB5Editor_Tick:
            tick(cl, obj);
            return 0;

        case MUIM_Cleanup:
            d = INST_DATA(cl, obj);
            tick_stop(obj, d);
            d->setup = FALSE;
            free_pens(obj, d);
            break;

        case MUIM_MB5Editor_SetText:
            return set_text(cl, obj, ((struct MUIP_MB5Editor_SetText *)msg)->text);

        case MUIM_MB5Editor_ToggleStop:
            toggle_stop(obj, INST_DATA(cl, obj),
                        ((struct MUIP_MB5Editor_ToggleStop *)msg)->line);
            return 0;

        case MUIM_MB5Editor_NextStop:
            return next_stop(INST_DATA(cl, obj), ((struct MUIP_MB5Editor_NextStop *)msg)->line);

        case MUIM_MB5Editor_GetText:
            return get_text(cl, obj);

        case MUIM_MB5Editor_ColourLines: {
            struct MUIP_MB5Editor_ColourLines *m = (APTR)msg;
            return colour_lines(cl, obj, m->first, m->last);
        }
    }
    return DoSuperMethodA(cl, obj, msg);
}

static BOOL init_editor(void)
{
    MB5EditorClass = MUI_CreateCustomClass(NULL, (CONST_STRPTR)MUIC_TextEditor,
        NULL, sizeof(struct Data), (APTR)editor_dispatcher);
    return MB5EditorClass != NULL;
}

/* ---- MB5LineNumbers ---------------------------------------------------- */

#define DIGITS 5

struct LnData {
    Object *editor, *slider;
    LONG first;       /* first visible pixel row of the text */
    LONG lines;
    ULONG marks;
    struct MUI_EventHandlerNode events;
    BOOL drawn;       /* before the first full redraw updates are useless */
};

struct MUI_CustomClass *MB5LineNumbersClass;

static void numbers_read(struct LnData *d)
{
    IPTR v = 0;
    /* The slider knows the position to the pixel, the editor only the line. */
    get(d->slider, MUIA_Prop_First, &v);
    d->first = (LONG)v;
    get(d->editor, MUIA_TextEditor_Prop_Entries, &v);
    d->lines = (LONG)v;
    get(d->editor, MUIA_MB5Editor_Marks, &v);
    d->marks = v;
}

/* A click into a line: breakpoint. */
static void numbers_click(Object *obj, struct LnData *d, LONG my)
{
    IPTR v = 0;
    LONG height, line;

    get(d->editor, MUIA_TextEditor_Prop_DeltaFactor, &v);
    height = (LONG)v > 0 ? (LONG)v : _font(obj)->tf_YSize;
    line = (d->first + my - _mtop(d->editor)) / height + 1;
    if (my >= _mtop(d->editor) && line <= d->lines)
        DoMethod(d->editor, MUIM_MB5Editor_ToggleStop, line);
}

/* The background the user has chosen: a colour, a pattern or a picture */
static void background(Object *obj, LONG top, LONG bottom)
{
    DoMethod(obj, MUIM_DrawBackground, _mleft(obj), top, _mwidth(obj), bottom - top + 1,
             _mleft(obj), top, 0);
}

static void numbers_draw(Object *obj, struct LnData *d)
{
    struct RastPort *rp = _rp(obj);
    struct TextFont *font = _font(obj);
    IPTR v = 0;
    LONG height, line, y, x = _mleft(obj) + 2, stop, current, pen;
    /* The rows of the text count: the distance between the frame and the text
       depends on the version and settings of TextEditor.mcc. */
    LONG top = _mtop(d->editor), bottom = _mbottom(d->editor);
    APTR clip;

    get(d->editor, MUIA_TextEditor_Prop_DeltaFactor, &v);
    height = (LONG)v > 0 ? (LONG)v : font->tf_YSize;
    if (top < _mtop(obj))
        top = _mtop(obj);
    if (bottom > _mbottom(obj))
        bottom = _mbottom(obj);
    line = d->first / height;
    y = _mtop(d->editor) - d->first % height;

    clip = MUI_AddClipping(muiRenderInfo(obj), _mleft(obj), top,
                           _mwidth(obj), bottom - top + 1);
    SetFont(rp, font);
    get(d->editor, MUIA_MB5Editor_Current, &v);
    current = (LONG)v;
    stop = DoMethod(d->editor, MUIM_MB5Editor_NextStop, line);
    for (; y <= bottom && line < d->lines; y += height) {
        char buf[DIGITS];
        LONG n = ++line, i;
        for (i = DIGITS - 1; i >= 0; i--, n /= 10)
            buf[i] = n ? '0' + n % 10 : ' ';
        pen = -1;
        if (line == stop) {
            buf[0] = '*';                        /* without colours, too */
            get(d->editor, MUIA_MB5Editor_StopPen, &v);
            pen = (LONG)v;
            stop = DoMethod(d->editor, MUIM_MB5Editor_NextStop, line);
        }
        if (line == current) {
            buf[buf[0] == '*'] = '>';
            get(d->editor, MUIA_MB5Editor_CurrentPen, &v);
            pen = (LONG)v;
        }
        background(obj, y, y + height - 1);
        if (pen >= 0)
            SetABPenDrMd(rp, MUIPEN(_pens(obj)[MPEN_SHINE]), MUIPEN(pen), JAM2);
        else
            SetABPenDrMd(rp, MUIPEN(_pens(obj)[MPEN_TEXT]), 0, JAM1);
        Move(rp, x, y + font->tf_Baseline);
        Text(rp, (CONST_STRPTR)buf, DIGITS);
    }
    if (y <= bottom)
        background(obj, y < top ? top : y, bottom);
    SetDrMd(rp, JAM1);                           /* texts of MUI count on it */
    MUI_RemoveClipping(muiRenderInfo(obj), clip);
}

static IPTR numbers_dispatcher(struct IClass *cl __asm__("a0"),
                               Object *obj __asm__("a2"), Msg msg __asm__("a1"))
{
    struct LnData *d;

    switch (msg->MethodID) {
        case OM_NEW: {
            struct TagItem *list = ((struct opSet *)msg)->ops_AttrList;
            static const ULONG attr[] = { MUIA_TextEditor_Prop_First,
                                          MUIA_TextEditor_Prop_Entries,
                                          MUIA_MB5Editor_Marks };
            static const struct TagItem inner[] = {
                { MUIA_InnerTop, 0 }, { MUIA_InnerBottom, 0 },
                { TAG_MORE, 0 }
            };
            struct TagItem tags[3];
            struct opSet mine = *(struct opSet *)msg;
            int i;
            CopyMem((APTR)inner, tags, sizeof tags);
            tags[2].ti_Data = (IPTR)list;
            mine.ops_AttrList = tags;
            obj = (Object *)DoSuperMethodA(cl, obj, (Msg)&mine);
            if (!obj)
                return 0;
            d = INST_DATA(cl, obj);
            d->editor = (Object *)GetTagData(MUIA_MB5LineNumbers_Editor, 0, list);
            d->slider = (Object *)GetTagData(MUIA_MB5LineNumbers_Slider, 0, list);
            if (!d->editor || !d->slider) {
                CoerceMethod(cl, obj, OM_DISPOSE);
                return 0;
            }
            /* The editor and its slider inform each other without
               notification, so both have to be watched. */
            for (i = 0; i < 3; i++)
                DoMethod(d->editor, MUIM_Notify, attr[i], MUIV_EveryTime,
                         (IPTR)obj, 1, MUIM_MB5LineNumbers_Update);
            DoMethod(d->slider, MUIM_Notify, MUIA_Prop_First, MUIV_EveryTime,
                     (IPTR)obj, 1, MUIM_MB5LineNumbers_Update);
            return (IPTR)obj;
        }

        case MUIM_AskMinMax: {
            struct MUI_MinMax *mm;
            LONG w = DIGITS * _font(obj)->tf_XSize + 6;
            DoSuperMethodA(cl, obj, msg);
            /* Not earlier: MUI 5 passes NULL, the superclass fills it in. */
            mm = ((struct MUIP_AskMinMax *)msg)->MinMaxInfo;
            mm->MinWidth += w;
            mm->DefWidth += w;
            mm->MaxWidth += w;
            mm->DefHeight += 100;
            mm->MaxHeight += MUI_MAXMAX;
            return 0;
        }

        case MUIM_Draw:
            d = INST_DATA(cl, obj);
            DoSuperMethodA(cl, obj, msg);
            if (((struct MUIP_Draw *)msg)->flags & MADF_DRAWOBJECT) {
                numbers_read(d);
                d->drawn = TRUE;
            }
            if (((struct MUIP_Draw *)msg)->flags & (MADF_DRAWOBJECT | MADF_DRAWUPDATE))
                numbers_draw(obj, d);
            return 0;

        /* Not in MUIM_Setup: pages that are hidden must not get clicks. */
        case MUIM_Show:
            if (!DoSuperMethodA(cl, obj, msg))
                return FALSE;
            d = INST_DATA(cl, obj);
            d->events.ehn_Object = obj;
            d->events.ehn_Class = cl;
            d->events.ehn_Events = IDCMP_MOUSEBUTTONS;
            DoMethod(_win(obj), MUIM_Window_AddEventHandler, (IPTR)&d->events);
            return TRUE;

        case MUIM_Hide:
            d = INST_DATA(cl, obj);
            d->drawn = FALSE;
            DoMethod(_win(obj), MUIM_Window_RemEventHandler, (IPTR)&d->events);
            break;

        case MUIM_HandleEvent: {
            struct IntuiMessage *im = ((struct MUIP_HandleEvent *)msg)->imsg;
            if (im && im->Class == IDCMP_MOUSEBUTTONS && im->Code == SELECTDOWN &&
                im->MouseX >= _left(obj) && im->MouseX <= _right(obj) &&
                im->MouseY >= _mtop(obj) && im->MouseY <= _mbottom(obj)) {
                numbers_click(obj, INST_DATA(cl, obj), im->MouseY);
                return MUI_EventHandlerRC_Eat;
            }
            return 0;
        }

        case MUIM_MB5LineNumbers_Update: {
            LONG first, lines;
            ULONG marks;
            d = INST_DATA(cl, obj);
            first = d->first;
            lines = d->lines;
            marks = d->marks;
            numbers_read(d);
            if (d->drawn && (first != d->first || lines != d->lines || marks != d->marks))
                MUI_Redraw(obj, MADF_DRAWUPDATE);
            return 0;
        }
    }
    return DoSuperMethodA(cl, obj, msg);
}

BOOL mb5editor_init(void)
{
    if (init_editor()) {
        MB5LineNumbersClass = MUI_CreateCustomClass(NULL, (CONST_STRPTR)MUIC_Area,
            NULL, sizeof(struct LnData), (APTR)numbers_dispatcher);
        if (MB5LineNumbersClass)
            return TRUE;
        mb5editor_exit();
    }
    return FALSE;
}

void mb5editor_exit(void)
{
    if (MB5LineNumbersClass)
        MUI_DeleteCustomClass(MB5LineNumbersClass);
    if (MB5EditorClass)
        MUI_DeleteCustomClass(MB5EditorClass);
    MB5LineNumbersClass = MB5EditorClass = NULL;
}
