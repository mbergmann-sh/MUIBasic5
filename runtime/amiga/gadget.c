/*
 * MUIBasic5 - GADGET of ACE: the five old kinds as gadgets of Intuition, those with
 * ..._KIND from gadtools.library. All windows are GimmeZeroZero; without GTYP_GZZGADGET,
 * which is for gadgets in the border, the place counts from the inner edge. The window may show a
 * picture of another bitmap (shadow.c); gad_outside() keeps that away from the gadgets.
 */
#include <exec/memory.h>
#include <intuition/gadgetclass.h>
#include <intuition/sghooks.h>
#include <libraries/gadtools.h>
#include <proto/diskfont.h>
#include <proto/exec.h>
#include <proto/gadtools.h>
#include <proto/graphics.h>
#include <proto/intuition.h>
#include <stdlib.h>
#include <string.h>
#include "mb5_code.h"
#include "mb5_gadget.h"

#define TAGS 14
#define ROOM 1024                       /* letters in an old string gadget */
#define TAG(t) ((t) - GT_TagBase)
#define CLOSED 256                      /* GADGET(1) after a click on the close gadget */

enum {PUSH = 1, TEXT_FIELD, NUMBER_FIELD, ACROSS, UPRIGHT};    /* the old kinds */

struct tag {
    short number;
    LONG  value;
    void *memory;                       /* text or labels at value, or NULL */
};

struct gadget {
    struct gadget   *next;
    struct Window   *w;
    struct Gadget   *list;              /* what the window has got */
    struct Gadget   *main;              /* the one of the program */
    int              id, kind, old;
    struct Rectangle area;              /* with the label */
    struct Rectangle box;
    struct TextFont *font;
    struct TextAttr  face;
    char             name[64];
    APTR             visual;
    char            *label;
    struct tag       tag[TAGS + 1];     /* one more for the value of an event */
    int              tags;
    int              count;             /* of gadgets in list */
    long             max;               /* sliders */
    /* only the old ones */
    struct Gadget       gadget;
    struct IntuiText    text;
    struct Border       border[4];
    WORD                line[4][6];
    struct PropInfo     prop;
    struct Image        knob;
    struct StringInfo   string;
    struct StringExtend extend;
};

extern struct Library *DiskfontBase;
struct Library        *GadToolsBase;

static struct gadget *all;
/* Out of their windows, but GadTools may still know them, as the gadget used last. They
 * are freed when the window has no other ones left. */
static struct gadget *gone;
static struct gadget *last;             /* the one GADGET(n) is about */
static long           number;
static int            waiting, happened;
static struct tag     next_tag[TAGS];
static int            next_tags;
static struct Region *region;
static struct TextFont *chosen;         /* GADGET FONT */
static struct TextAttr  chosen_face;
static char             chosen_name[64];
static long             chosen_size;

static struct gadget *find(long id)
{
    struct gadget *g = all;

    while (g && g->id != id)
        g = g->next;
    return g;
}

/* -------------------------------------------------------------- tags --- */

static struct tag *tag_of(struct tag *t, int count, int wanted)
{
    while (count-- > 0) {
        if (t->number == wanted)
            return t;
        t++;
    }
    return NULL;
}

static LONG value_of(struct gadget *g, ULONG name, LONG otherwise)
{
    struct tag *t = tag_of(g->tag, g->tags, TAG(name));

    return t ? t->value : otherwise;
}

static void drop_tags(struct tag *t, int *count)
{
    while (*count > 0)
        free(t[--*count].memory);
}

/* The labels of an array for CYCLE_KIND and MX_KIND, or a list for LISTVIEW_KIND */
static void *labels(const struct mb5_arg *a, int list)
{
    long i, n = 0;
    char *to;
    STRPTR *pointer;
    struct List *l;
    struct Node *node;

    for (i = 0; i < a->n; i++)
        n += !a->s[i];
    if (list) {
        l = malloc(sizeof *l + n * sizeof *node + a->n);
        if (!l)
            return NULL;
        node = (struct Node *)(l + 1);
        to = (char *)(node + n);
        memcpy(to, a->s, a->n);
        l->lh_Head = (struct Node *)&l->lh_Tail;
        l->lh_Tail = NULL;
        l->lh_TailPred = (struct Node *)&l->lh_Head;
        l->lh_Type = l->l_pad = 0;
        for (; n > 0; n--, node++) {
            node->ln_Type = node->ln_Pri = 0;
            node->ln_Name = to;
            AddTail(l, node);
            to += strlen(to) + 1;
        }
        return l;
    }
    pointer = malloc((n + 1) * sizeof *pointer + a->n);
    if (!pointer)
        return NULL;
    to = (char *)(pointer + n + 1);
    memcpy(to, a->s, a->n);
    for (i = 0; i < n; i++) {
        pointer[i] = (STRPTR)to;
        to += strlen(to) + 1;
    }
    pointer[n] = NULL;
    return pointer;
}

static int keep_tag(const struct mb5_arg *a)
{
    int n = (int)a[0].n;
    struct tag *t = tag_of(next_tag, next_tags, n);

    if (!t) {
        if (next_tags == TAGS)
            return 5;
        t = &next_tag[next_tags++];
        t->memory = NULL;
    }
    free(t->memory);
    t->memory = NULL;
    t->number = (short)n;
    t->value = a[1].n;
    if (a[1].type != '$')
        return 0;
    if (a[1].element == '$') {
        t->memory = labels(&a[1], n == TAG(GTLV_Labels));
    } else {
        t->memory = malloc(a[1].n + 1);
        if (t->memory)
            memcpy(t->memory, a[1].s, a[1].n + 1);
    }
    t->value = (LONG)t->memory;
    return t->memory ? 0 : 7;
}

/* The tags that wait, for gadtools.library. Returns how many there are. */
static int tag_list(struct TagItem *to, const struct tag *t, int count)
{
    int n = 0;

    for (; count-- > 0; t++) {
        if (t->number == TAG(GTBB_Recessed) || t->number == TAG(GTTX_CopyText))
            continue;                            /* ours, and we copy always */
        to[n].ti_Tag = GT_TagBase + t->number;
        to[n].ti_Data = (ULONG)t->value;
        if (t->number == TAG(GTLV_ShowSelected)) /* number of a string gadget, or only mark it */
            to[n].ti_Data = (ULONG)(t->value > 0 && find(t->value) ? find(t->value)->main : NULL);
        n++;
    }
    return n;
}

/* ------------------------------------------------------------- fonts --- */

static struct TextFont *open_font(const char *name, long size, int style, struct TextAttr *face,
                                  char *copy)
{
    long n = (long)strlen(name);

    if (!n || n > 57 || size < 1 || size > 255)
        return NULL;
    strcpy(copy, name);
    if (n < 5 || strcmp(copy + n - 5, ".font"))
        strcat(copy, ".font");
    face->ta_Name = (STRPTR)copy;
    face->ta_YSize = (UWORD)size;
    face->ta_Style = (UBYTE)style;
    face->ta_Flags = 0;
    if (!DiskfontBase)
        DiskfontBase = OpenLibrary((CONST_STRPTR)"diskfont.library", 36);
    return DiskfontBase ? OpenDiskFont(face) : OpenFont(face);
}

static long width_of(struct TextFont *f, const char *s)
{
    struct RastPort rp;

    InitRastPort(&rp);
    SetFont(&rp, f);
    return TextLength(&rp, (CONST_STRPTR)s, strlen(s));
}

/* ---------------------------------------------------------- old ones --- */

/* Two lines each: bright above and left, dark below and right, or the other way round */
static void frame(struct gadget *g, int i, int x, int y, int right, int bottom, int first,
                  int second)
{
    WORD *l = g->line[i];
    int k;

    l[0] = x;          l[1] = bottom;
    l[2] = x;          l[3] = y;
    l[4] = right;      l[5] = y;
    l = g->line[i + 1];
    l[0] = right;      l[1] = y + 1;
    l[2] = right;      l[3] = bottom;
    l[4] = x + 1;      l[5] = bottom;
    for (k = 0; k < 2; k++) {
        g->border[i + k].FrontPen = (UBYTE)(k ? second : first);
        g->border[i + k].DrawMode = JAM1;
        g->border[i + k].Count = 3;
        g->border[i + k].XY = g->line[i + k];
        g->border[i + k].NextBorder = i + k ? &g->border[i + k - 1] : NULL;
    }
    g->gadget.GadgetRender = &g->border[i + 1];
}

static UWORD pot_of(long position, long max)
{
    return (UWORD)(max < 1 || position < 1 ? 0 : position >= max ? 0xFFFF
                                               : (ULONG)position * 65535UL / (ULONG)max);
}

static long position_of(const struct gadget *g)
{
    ULONG pot = g->kind == ACROSS ? g->prop.HorizPot : g->prop.VertPot;

    return (long)((pot * (ULONG)g->max + 32767) / 65535);
}

static UWORD body_of(long max)
{
    return (UWORD)(max < 1 ? 0xFFFF : 65535L / (max + 1));
}

static int old_gadget(struct gadget *g, const struct mb5_arg *a, struct DrawInfo *info)
{
    struct Gadget *i = &g->gadget;
    int style = a[8].type ? (int)a[8].n : 0, wide, high, x, y;
    int bright = info->dri_Pens[SHINEPEN], dark = info->dri_Pens[SHADOWPEN];
    int pen = info->dri_Pens[TEXTPEN], back = info->dri_Pens[BACKGROUNDPEN];
    char *buffer;

    i->LeftEdge = g->box.MinX;
    i->TopEdge = g->box.MinY;
    wide = i->Width = g->box.MaxX - g->box.MinX + 1;
    high = i->Height = g->box.MaxY - g->box.MinY + 1;
    i->GadgetID = (UWORD)g->id;
    i->Activation = GACT_RELVERIFY;
    g->list = g->main = i;
    if (g->kind == PUSH) {
        i->GadgetType = GTYP_BOOLGADGET;
        i->Flags = style == 2 ? GFLG_GADGHBOX : GFLG_GADGHCOMP;
        g->label = malloc(a[2].n + 1);
        if (!g->label)
            return 7;
        memcpy(g->label, a[2].s, a[2].n + 1);
        g->text.FrontPen = (UBYTE)pen;
        g->text.DrawMode = JAM1;
        g->text.ITextFont = &g->face;
        g->text.IText = (UBYTE *)g->label;
        g->text.LeftEdge = (WORD)((wide - width_of(g->font, g->label)) / 2);
        g->text.TopEdge = (WORD)((high - g->font->tf_YSize + 1) / 2);
        i->GadgetText = &g->text;
        if (style != 3)
            frame(g, 0, 0, 0, wide - 1, high - 1, bright, dark);
        return 0;
    }
    if (g->kind == ACROSS || g->kind == UPRIGHT) {
        g->max = a[2].n > 65535 ? 65535 : a[2].n;
        i->GadgetType = GTYP_PROPGADGET;
        i->Flags = GFLG_GADGHCOMP;
        i->GadgetRender = &g->knob;
        i->SpecialInfo = &g->prop;
        g->prop.Flags = AUTOKNOB | PROPNEWLOOK | (style == 1 ? PROPBORDERLESS : 0) |
                        (g->kind == ACROSS ? FREEHORIZ : FREEVERT);
        g->prop.HorizBody = g->kind == ACROSS ? body_of(g->max) : 0xFFFF;
        g->prop.VertBody = g->kind == ACROSS ? 0xFFFF : body_of(g->max);
        return 0;
    }
    buffer = calloc(3, ROOM);
    if (!buffer)
        return 7;
    g->label = buffer;
    strncpy(buffer, a[2].s, ROOM - 1);
    i->GadgetType = GTYP_STRGADGET;
    i->Flags = GFLG_GADGHCOMP | GFLG_STRINGEXTEND | GFLG_TABCYCLE;
    i->Activation |= (style == 1 ? GACT_STRINGCENTER : style == 2 ? GACT_STRINGRIGHT : 0) |
                     (g->kind == NUMBER_FIELD ? GACT_LONGINT : 0);
    i->SpecialInfo = &g->string;
    g->string.Buffer = (UBYTE *)buffer;
    g->string.UndoBuffer = (UBYTE *)buffer + ROOM;
    g->string.MaxChars = ROOM;
    g->string.Extension = &g->extend;
    if (g->kind == NUMBER_FIELD)
        g->string.LongInt = atol(buffer);
    g->extend.Font = g->font;
    g->extend.Pens[0] = g->extend.ActivePens[0] = (UBYTE)pen;
    g->extend.Pens[1] = g->extend.ActivePens[1] = (UBYTE)back;
    g->extend.WorkBuffer = (STRPTR)buffer + 2 * ROOM;
    /* The text begins inside of the double frame. */
    i->LeftEdge += 4;
    i->Width = wide > 12 ? wide - 8 : 4;
    i->TopEdge += (high - g->font->tf_YSize) / 2;
    i->Height = g->font->tf_YSize;
    x = g->box.MinX - i->LeftEdge;
    y = g->box.MinY - i->TopEdge;
    frame(g, 0, x, y, x + wide - 1, y + high - 1, bright, dark);
    frame(g, 2, x + 1, y + 1, x + wide - 2, y + high - 2, dark, bright);
    return 0;
}

/* ---------------------------------------------------------- GadTools --- */

static int new_gadget(struct gadget *g, const struct mb5_arg *a, struct Screen *s, int off)
{
    struct TagItem list[TAGS + 6];
    struct NewGadget n;
    struct Gadget *i;
    int k, rows, number_of = 0;
    char *label;
    long wide, left = g->box.MinX;

    if (!GadToolsBase)
        GadToolsBase = OpenLibrary((CONST_STRPTR)"gadtools.library", 37);
    if (!GadToolsBase)
        return 5;
    g->visual = GetVisualInfo(s, GTVI_LeftBorder, 0, GTVI_TopBorder, 0, TAG_DONE);
    g->label = malloc(a[2].type == '$' ? a[2].n + 1 : 1);
    if (!g->visual || !g->label)
        return 7;
    memcpy(g->label, a[2].type == '$' ? a[2].s : "", a[2].type == '$' ? a[2].n + 1 : 1);
    memset(&n, 0, sizeof n);
    n.ng_TextAttr = &g->face;
    n.ng_VisualInfo = g->visual;
    n.ng_GadgetID = (UWORD)g->id;
    n.ng_GadgetText = (STRPTR)g->label;
    n.ng_Flags = g->kind == BUTTON_KIND ? PLACETEXT_IN : g->kind == LISTVIEW_KIND
               ? PLACETEXT_ABOVE : PLACETEXT_LEFT;
    /* The label is left of the place; without room there the gadget gets smaller. */
    wide = g->label[0] ? width_of(g->font, g->label) + 8 : 0;
    if (g->kind == SLIDER_KIND &&
        value_of(g, GTSL_LevelPlace, PLACETEXT_LEFT) == PLACETEXT_LEFT)
        wide += g->font->tf_XSize * value_of(g, GTSL_MaxLevelLen, 2) + 8;
    if (g->kind == BUTTON_KIND || g->kind == LISTVIEW_KIND)
        wide = 0;
    if (g->kind == SLIDER_KIND && g->label[0] && wide > width_of(g->font, g->label) + 8 &&
        g->label[strlen(g->label) - 1] != ' ') {
        /* GadTools writes the number over the label. Blanks at its end make room. */
        number_of = (int)value_of(g, GTSL_MaxLevelLen, 2) + 1;
        label = malloc(strlen(g->label) + number_of + 1);
        if (!label)
            return 7;
        strcpy(label, g->label);
        for (k = (int)strlen(label); number_of > 0; number_of--)
            label[k++] = ' ';
        label[k] = '\0';
        free(g->label);
        g->label = label;
        n.ng_GadgetText = (STRPTR)label;
    }
    if (wide > left && g->box.MaxX - wide > left)
        g->box.MinX = (WORD)(left + wide);
    g->area = g->box;
    g->area.MinX -= (WORD)wide;
    if (g->kind == LISTVIEW_KIND && g->label[0])
        g->area.MinY -= g->font->tf_YSize + 4;
    if (g->kind == MX_KIND) {
        n.ng_Flags = PLACETEXT_RIGHT;
        for (rows = 0; value_of(g, GTMX_Labels, 0) && ((STRPTR *)value_of(g, GTMX_Labels, 0))[rows];)
            rows++;
        k = g->box.MinY + rows * (g->font->tf_YSize + 1 + (int)value_of(g, GTMX_Spacing, 1));
        if (k > g->area.MaxY)
            g->area.MaxY = (WORD)k;
    }
    n.ng_LeftEdge = g->box.MinX;
    n.ng_TopEdge = g->box.MinY;
    n.ng_Width = g->box.MaxX - g->box.MinX + 1;
    n.ng_Height = g->box.MaxY - g->box.MinY + 1;
    if ((g->kind == CYCLE_KIND && !value_of(g, GTCY_Labels, 0)) ||
        (g->kind == MX_KIND && !value_of(g, GTMX_Labels, 0)))
        return 5;
    number_of = tag_list(list, g->tag, g->tags);
    list[number_of].ti_Tag = GA_Disabled;
    list[number_of++].ti_Data = off;
    if (g->kind == SLIDER_KIND || g->kind == SCROLLER_KIND) {
        list[number_of].ti_Tag = GA_RelVerify;
        list[number_of++].ti_Data = TRUE;
        if (n.ng_Height > n.ng_Width) {
            list[number_of].ti_Tag = PGA_Freedom;
            list[number_of++].ti_Data = LORIENT_VERT;
        }
    }
    if (g->kind == MX_KIND && g->label[0]) {
        list[number_of].ti_Tag = GTMX_TitlePlace;
        list[number_of++].ti_Data = PLACETEXT_LEFT;
    }
    list[number_of].ti_Tag = TAG_DONE;
    i = CreateContext(&g->list);
    if (i)
        i = g->main = CreateGadgetA(g->kind, i, &n, list);
    return i ? 0 : 7;
}

static ULONG idcmp_of(const struct gadget *g)
{
    static const ULONG wants[] = {
        0, BUTTONIDCMP, CHECKBOXIDCMP, INTEGERIDCMP, LISTVIEWIDCMP, MXIDCMP, NUMBERIDCMP,
        CYCLEIDCMP, PALETTEIDCMP, SCROLLERIDCMP | ARROWIDCMP, 0, SLIDERIDCMP, STRINGIDCMP,
        TEXTIDCMP
    };

    return g->old ? IDCMP_GADGETUP : wants[g->kind];
}

/* -------------------------------------------------------- statements --- */

static void free_gadget(struct gadget *g)
{
    if (!g->old) {
        FreeGadgets(g->list);
        if (g->visual)
            FreeVisualInfo(g->visual);
    }
    if (g->font)
        CloseFont(g->font);
    free(g->label);
    drop_tags(g->tag, &g->tags);
    FreeMem(g, sizeof *g);
}

/* Out of the window and out of the list. Messages about it must not come any more. */
static void remove_gadget(struct gadget *g)
{
    struct gadget **p = &all, *dead;
    struct Gadget *i;
    int n;
    struct Window *w;
    struct IntuiMessage *m;
    struct Node *next;

    while (*p != g)
        p = &(*p)->next;
    *p = g->next;
    if (last == g)
        last = NULL;
    RemoveGList(g->w, g->list, g->count);
    /* Its autodoc promises a 0 at the end of the list since V36. With 47 the last one
     * still leads to the gadgets behind it, and FreeGadgets() would take them, too. */
    for (i = g->list, n = 1; n < g->count; n++)
        i = i->NextGadget;
    i->NextGadget = NULL;
    Forbid();
    for (m = (struct IntuiMessage *)g->w->UserPort->mp_MsgList.lh_Head;
         (next = m->ExecMessage.mn_Node.ln_Succ) != NULL; m = (struct IntuiMessage *)next)
        if (m->IDCMPWindow == g->w && (m->Class & (IDCMP_GADGETUP | IDCMP_GADGETDOWN |
                                                   IDCMP_MOUSEMOVE | IDCMP_INTUITICKS))) {
            Remove(&m->ExecMessage.mn_Node);
            ReplyMsg(&m->ExecMessage);
        }
    Permit();
    if (g->old) {
        free_gadget(g);
    } else {
        g->next = gone;
        gone = g;
        w = g->w;
        for (g = all; g && (g->old || g->w != w); g = g->next)
            ;
        for (p = &gone; !g && *p;) {
            dead = *p;
            if (dead->w == w) {
                *p = dead->next;
                free_gadget(dead);
            } else {
                p = &dead->next;
            }
        }
    }
    if (!all)
        waiting = 0;
}

static void draw(struct gadget *g)
{
    RefreshGList(g->list, g->w, NULL, g->count);
    if (g->old)
        return;
    GT_RefreshWindow(g->w, NULL);
    if (value_of(g, GTBB_Recessed, 0))
        DrawBevelBox(g->w->RPort, g->box.MinX, g->box.MinY, g->box.MaxX - g->box.MinX + 1,
                     g->box.MaxY - g->box.MinY + 1, GT_VisualInfo, (ULONG)g->visual,
                     GTBB_Recessed, TRUE, TAG_DONE);
}

static int create(struct Window *w, int old, const struct mb5_arg *a)
{
    struct Screen *s = w->WScreen;
    struct DrawInfo *info;
    struct gadget *g;
    struct Gadget *i;
    int error = 7;

    if (!a[2].type || !a[3].type || a[7].n < 1 || a[7].n > (old ? (int)UPRIGHT : TEXT_KIND) ||
        (old && (a[7].n < ACROSS) != (a[2].type == '$')))
        return !a[3].type || !a[2].type || a[2].type == '$' || a[7].n >= ACROSS ? 5 : 13;
    g = find(a[0].n);
    if (g)
        remove_gadget(g);
    g = AllocMem(sizeof *g, MEMF_CHIP | MEMF_CLEAR);     /* for the image of the knob */
    if (!g)
        return 7;
    g->w = w;
    g->id = (int)a[0].n;
    g->kind = (int)a[7].n;
    g->old = old;
    memcpy(g->tag, next_tag, next_tags * sizeof *next_tag);
    g->tags = next_tags;
    next_tags = 0;
    g->box.MinX = (WORD)(a[3].n < a[5].n ? a[3].n : a[5].n);
    g->box.MaxX = (WORD)(a[3].n < a[5].n ? a[5].n : a[3].n);
    g->box.MinY = (WORD)(a[4].n < a[6].n ? a[4].n : a[6].n);
    g->box.MaxY = (WORD)(a[4].n < a[6].n ? a[6].n : a[4].n);
    g->area = g->box;
    if (old && a[9].type) {
        g->font = open_font(a[9].s, a[10].type ? a[10].n : 8, a[11].type ? (int)a[11].n & 7 : 0,
                            &g->face, g->name);
    } else if (!old && chosen_name[0]) {
        g->font = open_font(chosen_name, chosen_size, 0, &g->face, g->name);
    } else {
        g->face = *s->Font;
        g->font = OpenFont(s->Font);
    }
    info = GetScreenDrawInfo(s);
    if (!g->font)
        error = 53;
    else if (info)
        error = old ? old_gadget(g, a, info) : new_gadget(g, a, s, !a[1].n);
    if (info)
        FreeScreenDrawInfo(s, info);
    if (error) {
        free_gadget(g);
        return error;
    }
    if (old && !a[1].n)
        g->gadget.Flags |= GFLG_DISABLED;
    for (i = g->list; i; i = i->NextGadget)
        g->count++;
    scr_show_now(w);                             /* what is below it */
    g->next = all;
    all = g;
    if ((w->IDCMPFlags | idcmp_of(g)) != w->IDCMPFlags)
        ModifyIDCMP(w, w->IDCMPFlags | idcmp_of(g));
    AddGList(w, g->list, (UWORD)-1, g->count, NULL);
    if (old && (g->kind == ACROSS || g->kind == UPRIGHT))
        EraseRect(w->RPort, g->box.MinX, g->box.MinY, g->box.MaxX, g->box.MaxY);
    draw(g);
    return 0;
}

/* GADGET id,ON or OFF */
static void enable(struct gadget *g, int on)
{
    if (!g->old) {
        GT_SetGadgetAttrs(g->main, g->w, NULL, GA_Disabled, !on, TAG_DONE);
        return;
    }
    RemoveGList(g->w, g->list, g->count);
    g->gadget.Flags &= ~GFLG_DISABLED;
    if (!on)
        g->gadget.Flags |= GFLG_DISABLED;
    AddGList(g->w, g->list, (UWORD)-1, g->count, NULL);
    if (on)                                      /* the dots go away */
        EraseRect(g->w->RPort, g->box.MinX, g->box.MinY, g->box.MaxX, g->box.MaxY);
    draw(g);
}

/* The value of a tag, which the gadget can change, too. */
static void set_value(struct gadget *g, ULONG name, LONG value)
{
    struct tag *t = tag_of(g->tag, g->tags, TAG(name));

    if (!t && g->tags < TAGS + 1) {
        t = &g->tag[g->tags++];
        t->number = TAG(name);
        t->memory = NULL;
    }
    if (t && !t->memory)
        t->value = value;
}

static int set_attributes(struct gadget *g)
{
    struct TagItem list[TAGS + 1];
    struct tag *t;
    int i;

    list[tag_list(list, next_tag, next_tags)].ti_Tag = TAG_DONE;
    GT_SetGadgetAttrsA(g->main, g->w, NULL, list);
    for (i = 0; i < next_tags; i++) {
        t = tag_of(g->tag, g->tags, next_tag[i].number);
        if (!t) {
            if (g->tags == TAGS) {
                drop_tags(next_tag, &next_tags);
                return 5;
            }
            t = &g->tag[g->tags++];
            t->memory = NULL;
        }
        free(t->memory);
        *t = next_tag[i];
    }
    next_tags = 0;
    return 0;
}

int gad_command(struct Window *w, int word, const struct mb5_arg *a, int count)
{
    struct gadget *g;
    struct Rectangle area;
    struct TextFont *f;
    char name[64];
    int error;

    if (word == MB5_TAG)
        return keep_tag(a);
    if (word == MB5_K_FONT) {
        f = open_font(a[0].s, a[1].n, 0, &chosen_face, name);
        if (!f)
            return 53;
        if (chosen)
            CloseFont(chosen);
        chosen = f;
        chosen_size = a[1].n;
        strcpy(chosen_name, name);
        return 0;
    }
    g = find(a[0].n);
    if (word == MB5_K_CLOSE) {
        if (g) {
            w = g->w;
            area = g->area;
            remove_gadget(g);
            scr_uncover(w, &area);
            gad_refresh(w);                      /* if one was below it */
        }
        return 0;
    }
    if (a[0].n < 1 || a[0].n > 255) {
        error = 5;
    } else if ((word < 0 || word == MB5_GADTOOLS) && count > 2 && (a[2].type || a[7].type)) {
        error = create(w, word < 0, a);
    } else if (!g) {
        error = 5;
    } else if (word < 0) {
        enable(g, a[1].n != 0);
        error = 0;
    } else if (word == MB5_K_OUTPUT) {
        last = g;
        number = g->id;
        error = 0;
    } else if (word == MB5_K_SETATTR && !g->old) {
        error = set_attributes(g);
    } else if (word == MB5_K_MOD && g->old && g->kind >= ACROSS) {
        if (count > 2 && a[2].type)
            g->max = a[2].n > 65535 ? 65535 : a[2].n;
        NewModifyProp(g->main, g->w, NULL, g->prop.Flags,
                      g->kind == ACROSS ? pot_of(a[1].n, g->max) : 0,
                      g->kind == UPRIGHT ? pot_of(a[1].n, g->max) : 0,
                      g->kind == ACROSS ? body_of(g->max) : 0xFFFF,
                      g->kind == UPRIGHT ? body_of(g->max) : 0xFFFF, 1);
        error = 0;
    } else {
        error = 5;
    }
    drop_tags(next_tag, &next_tags);
    return error;
}

/* ------------------------------------------------------------ events --- */

static ULONG tag_of_kind(int kind)
{
    return kind == CHECKBOX_KIND ? GTCB_Checked : kind == MX_KIND ? GTMX_Active
         : kind == CYCLE_KIND ? GTCY_Active : kind == PALETTE_KIND ? GTPA_Color
         : kind == SCROLLER_KIND ? GTSC_Top : kind == SLIDER_KIND ? GTSL_Level
         : kind == LISTVIEW_KIND ? GTLV_Selected : 0;
}

struct IntuiMessage *gad_filter(struct IntuiMessage *m)
{
    return GadToolsBase ? GT_FilterIMsg(m) : m;
}

void gad_seen(struct IntuiMessage *filtered)
{
    if (GadToolsBase)
        GT_PostFilterIMsg(filtered);
}

int gad_message(const struct IntuiMessage *m)
{
    struct gadget *g;
    struct Gadget *i;
    int n;

    if (!(m->Class & (IDCMP_GADGETUP | IDCMP_GADGETDOWN | IDCMP_MOUSEMOVE)))
        return 0;
    for (g = all; g; g = g->next) {
        if (g->w != m->IDCMPWindow)
            continue;
        for (i = g->list, n = 0; i && n < g->count && i != (struct Gadget *)m->IAddress; n++)
            i = i->NextGadget;
        if (i && n < g->count)
            break;
    }
    if (!g)
        return 0;
    if (!g->old && tag_of_kind(g->kind) &&
        !(m->Class == IDCMP_GADGETDOWN && g->kind != MX_KIND))
        set_value(g, tag_of_kind(g->kind), g->kind == CHECKBOX_KIND
                  ? (g->main->Flags & GFLG_SELECTED) != 0 : (WORD)m->Code);
    if (m->Class != (!g->old && g->kind == MX_KIND ? IDCMP_GADGETDOWN : IDCMP_GADGETUP))
        return 0;                                /* only on its way */
    last = g;
    number = g->id;
    happened = 1;
    return 1;
}

int gad_used(long id)
{
    if (!happened || (id && number != id && number != CLOSED))
        return 0;
    if (id && number == CLOSED)                  /* only WAIT 0 knows that */
        return 0;
    happened = 0;
    return 1;
}

void gad_wait(void) { waiting = 1; }

int gad_close_click(void)
{
    if (!waiting)
        return 0;
    number = CLOSED;
    last = NULL;
    happened = 1;
    return 1;
}

int gad_function(struct mb5_arg *a, int count)
{
    struct gadget *g = count > 1 ? find(a[0].n) : last;
    const struct StringInfo *text = NULL;
    struct tag *t;
    ULONG value = 0;

    if (g && (g->old ? g->kind == TEXT_FIELD || g->kind == NUMBER_FIELD
                     : g->kind == STRING_KIND || g->kind == INTEGER_KIND))
        text = (const struct StringInfo *)g->main->SpecialInfo;
    if (count > 1) {
        if (!g || g->old)
            return 5;
        t = tag_of(g->tag, g->tags, (int)a[1].n);
        if (text && a[1].n == TAG(GTST_String))
            value = (ULONG)text->Buffer;
        else if (text && a[1].n == TAG(GTIN_Number))
            value = (ULONG)text->LongInt;
        else if (t)
            value = (ULONG)t->value;
        else if (GadToolsBase->lib_Version >= 39)
            GT_GetGadgetAttrs(g->main, g->w, NULL, GT_TagBase + a[1].n, (ULONG)&value, TAG_DONE);
        a[0].n = (long)value;
        return 0;
    }
    switch (a[0].n) {
    case 0:
        a[0].n = happened ? -1 : 0;
        happened = 0;
        break;
    case 1:
        a[0].n = number;
        break;
    case 2:
        a[0].n = !text ? 0 : g->kind == (g->old ? (int)NUMBER_FIELD : INTEGER_KIND)
               ? text->LongInt : (long)text->Buffer;
        break;
    case 3:
        a[0].n = !g || text ? 0 : !g->old ? (tag_of_kind(g->kind)
                                             ? value_of(g, tag_of_kind(g->kind), 0) : 0)
               : g->kind >= ACROSS ? position_of(g) : 0;
        break;
    case 4:
        a[0].n = g ? (long)g->main : 0;
        break;
    default:
        return 5;
    }
    return 0;
}

/* ----------------------------------------------------------- windows --- */

void gad_forget(struct Window *w)
{
    struct gadget *g = all, *next;

    for (; g; g = next) {
        next = g->next;
        if (g->w == w)
            remove_gadget(g);
    }
}

void gad_refresh(struct Window *w)
{
    struct gadget *g;

    for (g = all; g; g = g->next)
        if (g->w == w)
            draw(g);
}

struct Region *gad_outside(struct Window *w)
{
    struct Rectangle everything = {0, 0, 0, 0};
    struct gadget *g;
    int any = 0;

    for (g = all; g; g = g->next)
        any |= g->w == w;
    if (!any)
        return NULL;
    if (!region)
        region = NewRegion();
    if (!region)
        return NULL;
    everything.MaxX = w->GZZWidth - 1;
    everything.MaxY = w->GZZHeight - 1;
    ClearRegion(region);
    OrRectRegion(region, &everything);
    for (g = all; g; g = g->next)
        if (g->w == w)
            ClearRectRegion(region, &g->area);
    return region;
}

void gad_end(void)
{
    drop_tags(next_tag, &next_tags);
    if (region)
        DisposeRegion(region);
    region = NULL;
    if (chosen)
        CloseFont(chosen);
    chosen = NULL;
    chosen_name[0] = '\0';
    if (GadToolsBase)
        CloseLibrary(GadToolsBase);
    GadToolsBase = NULL;
    last = NULL;
    number = waiting = happened = 0;
}
