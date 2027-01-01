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
 */
#include <string.h>
#include <proto/exec.h>
#include <proto/graphics.h>
#include <proto/intuition.h>
#include <proto/utility.h>
#include <proto/muimaster.h>
#include <clib/alib_protos.h>
#include "mb5editor.h"
#include "mb5_lex.h"

#define MAX_COLUMNS 1024   /* longer lines stay uncoloured behind this */
#define ANY_COLOUR  0xff   /* blanks: the colour does not show */

enum { C_NORMAL, C_KEYWORD, C_STRING, C_NUMBER, C_COMMENT, COLOURS };

/* RGB for pens 1.. of the colour map. Later this becomes a setting. */
static const ULONG rgb[COLOURS] = {
    0, 0x0000a0, 0x900000, 0x006000, 0x606060
};

struct Data {
    LONG  pens[COLOURS];      /* pens[0] belongs to colour 1 */
    BOOL  have_pens;
    BOOL  highlight;
    BOOL  busy;               /* ignore changes made by this class */
    LONG  lines;              /* line count after the last change */
    ULONG edits, blocks;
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

static ULONG colour_line(struct IClass *cl, Object *obj, struct Data *d, LONG y)
{
    struct mb5_lexer lx;
    struct mb5_token t;
    ULONG wrong = 0;
    LONG n, i, j, end;
    STRPTR line = (STRPTR)DoSuperMethod(cl, obj, MUIM_TextEditor_ExportBlock,
        MUIF_TextEditor_ExportBlock_FullLines |
        MUIF_TextEditor_ExportBlock_TakeBlock, 0, y, 0, y);

    if (!line)
        return 0;
    n = read_line(d, (const char *)line);
    FreeVec(line);

    memset(d->want, ANY_COLOUR, n);
    mb5_lex_init(&lx, d->text, n);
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
    BOOL busy = d->busy;
    ULONG wrong = 0;

    if (first < 0)
        first = 0;
    if (last >= d->lines)
        last = d->lines - 1;
    d->busy = TRUE;
    for (; first <= last; first++)
        wrong += colour_line(cl, obj, d, first);
    d->busy = busy;
    return wrong;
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
    d->lines = lines;
    d->edits++;
    if (d->highlight) {
        if (added < 0)
            added = 0;
        /* After undo the cursor may be in front of the lines that came back. */
        colour_lines(cl, obj, y - added, added > 1 ? y + added : y);
    }
    d->busy = FALSE;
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
    return TRUE;
}

static void free_pens(Object *obj, struct Data *d)
{
    LONG i;
    if (d->have_pens)
        for (i = 0; i < COLOURS - 1; i++)
            ReleasePen(_screen(obj)->ViewPort.ColorMap, d->pens[i]);
    d->have_pens = FALSE;
}

static void get_pens(Object *obj, struct Data *d)
{
    LONG i;
    for (i = 0; i < COLOURS - 1; i++) {
        ULONG c = rgb[i + 1];
        d->pens[i] = ObtainBestPen(_screen(obj)->ViewPort.ColorMap,
            ((c >> 16) & 255) * 0x01010101UL, ((c >> 8) & 255) * 0x01010101UL,
            (c & 255) * 0x01010101UL,
            OBP_Precision, PRECISION_GUI, OBP_FailIfBad, FALSE, TAG_DONE);
    }
    d->have_pens = TRUE;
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
    d->lines = 1;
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

        case OM_SET: {
            struct TagItem *list = ((struct opSet *)msg)->ops_AttrList, *t;
            d = INST_DATA(cl, obj);
            if ((t = FindTagItem(MUIA_MB5Editor_Highlight, list)))
                d->highlight = t->ti_Data != 0;
            result = DoSuperMethodA(cl, obj, msg);
            if (!d->busy &&
                GetTagData(MUIA_TextEditor_ContentsChanged, FALSE, list))
                text_changed(cl, obj);
            return result;
        }

        case OM_GET: {
            struct opGet *g = (struct opGet *)msg;
            d = INST_DATA(cl, obj);
            switch (g->opg_AttrID) {
                case MUIA_MB5Editor_Highlight: *g->opg_Storage = d->highlight; return TRUE;
                case MUIA_MB5Editor_Edits:     *g->opg_Storage = d->edits;     return TRUE;
                case MUIA_MB5Editor_Blocks:    *g->opg_Storage = d->blocks;    return TRUE;
                case MUIA_MB5Editor_Lines:     *g->opg_Storage = d->lines;     return TRUE;
            }
            break;
        }

        case MUIM_Setup:
            if (!DoSuperMethodA(cl, obj, msg))
                return FALSE;
            get_pens(obj, INST_DATA(cl, obj));
            return TRUE;

        case MUIM_Show:
            /* TextEditor.mcc counts the lines here; before, it reports 0. */
            result = DoSuperMethodA(cl, obj, msg);
            d = INST_DATA(cl, obj);
            d->lines = super_get(cl, obj, MUIA_TextEditor_Prop_Entries);
            return result;

        case MUIM_Cleanup:
            free_pens(obj, INST_DATA(cl, obj));
            break;

        case MUIM_MB5Editor_SetText:
            return set_text(cl, obj, ((struct MUIP_MB5Editor_SetText *)msg)->text);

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
}

static void numbers_draw(Object *obj, struct LnData *d)
{
    struct RastPort *rp = _rp(obj);
    struct TextFont *font = _font(obj);
    IPTR v = 0;
    LONG height, line, y, x = _mleft(obj) + 2, bottom = _mbottom(obj);
    APTR clip;

    get(d->editor, MUIA_TextEditor_Prop_DeltaFactor, &v);
    height = (LONG)v > 0 ? (LONG)v : font->tf_YSize;
    line = d->first / height;
    y = _mtop(obj) - d->first % height;

    clip = MUI_AddClipping(muiRenderInfo(obj), _mleft(obj), _mtop(obj),
                           _mwidth(obj), _mheight(obj));
    SetFont(rp, font);
    SetABPenDrMd(rp, MUIPEN(_pens(obj)[MPEN_SHADOW]),
                 MUIPEN(_pens(obj)[MPEN_BACKGROUND]), JAM2);
    for (; y <= bottom && line < d->lines; y += height) {
        char buf[DIGITS];
        LONG n = ++line, i;
        for (i = DIGITS - 1; i >= 0; i--, n /= 10)
            buf[i] = n ? '0' + n % 10 : ' ';
        Move(rp, x, y + font->tf_Baseline);
        Text(rp, (CONST_STRPTR)buf, DIGITS);
    }
    if (y <= bottom) {
        SetAPen(rp, MUIPEN(_pens(obj)[MPEN_BACKGROUND]));
        RectFill(rp, _mleft(obj), y < _mtop(obj) ? _mtop(obj) : y,
                 _mright(obj), bottom);
    }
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
                                          MUIA_TextEditor_Prop_Entries };
            int i;
            obj = (Object *)DoSuperMethodA(cl, obj, msg);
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
            for (i = 0; i < 2; i++)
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

        case MUIM_Hide:
            d = INST_DATA(cl, obj);
            d->drawn = FALSE;
            break;

        case MUIM_MB5LineNumbers_Update: {
            LONG first, lines;
            d = INST_DATA(cl, obj);
            first = d->first;
            lines = d->lines;
            numbers_read(d);
            if (d->drawn && (first != d->first || lines != d->lines))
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
