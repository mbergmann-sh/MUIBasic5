/*
 * MUIBasic5 - windows on the Workbench with colours of their own.
 *
 * On a screen with more than 256 colours a dot has no colour number any more, so
 * POINT, GET, PUT and PAINT cannot work there. And PALETTE must not change the
 * colours of other programs. In both cases the program draws into memory with
 * two planes. What has changed is copied into the window with pens that look like
 * the colours of the program.
 */
#include <exec/memory.h>
#include <graphics/gfxbase.h>
#include <graphics/gfxmacros.h>
#include <graphics/layers.h>
#include <graphics/rastport.h>
#include <graphics/view.h>
#include <proto/exec.h>
#include <proto/graphics.h>
#include <proto/layers.h>
#include <string.h>
#include "shadow.h"

extern struct GfxBase *GfxBase;
struct Library *LayersBase;

static struct Screen *screen;
static UWORD rgb[SHADOW_COLOURS];
static UBYTE pen[SHADOW_COLOURS];
static UBYTE got[SHADOW_COLOURS];       /* the pen has to be given back */
static UWORD *mixed;                    /* planes made for the window */
static ULONG  mixed_size;

/* ------------------------------------------------------------ colours --- */

static int nearest_pen(unsigned want)
{
    struct ColorMap *map = screen->ViewPort.ColorMap;
    int i, n = map->Count, best = 0, found = 1000, r, g, b, far;
    ULONG is;

    if (screen->RastPort.BitMap->Depth < 8 && n > 1 << screen->RastPort.BitMap->Depth)
        n = 1 << screen->RastPort.BitMap->Depth;
    for (i = 0; i < n && i < 256; i++) {
        is = GetRGB4(map, i);
        r = (int)(is >> 8 & 15) - (int)(want >> 8 & 15);
        g = (int)(is >> 4 & 15) - (int)(want >> 4 & 15);
        b = (int)(is & 15) - (int)(want & 15);
        far = r * r + g * g + b * b;
        if (far < found) {
            found = far;
            best = i;
        }
    }
    return best;
}

static void give_back(int n)
{
    if (got[n])
        ReleasePen(screen->ViewPort.ColorMap, pen[n]);
    got[n] = 0;
}

void sh_colour(int n, unsigned to)
{
    LONG p = -1;

    give_back(n);
    rgb[n] = (UWORD)to;
    if (GfxBase->LibNode.lib_Version >= 39)
        p = ObtainBestPen(screen->ViewPort.ColorMap, (to >> 8 & 15) * 0x11111111UL,
                          (to >> 4 & 15) * 0x11111111UL, (to & 15) * 0x11111111UL,
                          OBP_Precision, PRECISION_EXACT, TAG_DONE);
    got[n] = p >= 0;
    pen[n] = (UBYTE)(p >= 0 ? p : nearest_pen(to));
}

unsigned sh_rgb(int n) { return rgb[n]; }

int sh_nearest(unsigned c)
{
    int i, k, d, sum, best = 0, least = 1000;

    for (i = 0; i < SHADOW_COLOURS; i++) {
        for (k = sum = 0; k < 12; k += 4) {
            d = (int)(rgb[i] >> k & 15) - (int)(c >> k & 15);
            sum += d * d;
        }
        if (sum < least) {
            least = sum;
            best = i;
        }
    }
    return best;
}

void sh_begin(struct Screen *s, int classic)
{
    static const UWORD old[] = {0x05A, 0xFFF, 0x002, 0xF80};
    int i;

    if (screen)
        return;
    screen = s;
    for (i = 0; i < SHADOW_COLOURS; i++) {
        pen[i] = (UBYTE)i;
        rgb[i] = (UWORD)GetRGB4(s->ViewPort.ColorMap, i);
        if (classic)
            sh_colour(i, old[i]);
    }
}

void sh_end(void)
{
    int i;

    for (i = 0; screen && i < SHADOW_COLOURS; i++)
        give_back(i);
    screen = NULL;
    if (mixed) {
        WaitBlit();
        FreeMem(mixed, mixed_size);
    }
    mixed = NULL;
}

/* ------------------------------------------------------------- memory --- */

static void nothing_drawn(struct shadow *s)
{
    s->left = s->top = 32767;
    s->right = s->bottom = -1;
}

int sh_open(struct shadow *s, struct Window *w, long width, long height)
{
    ULONG row;
    int i;

    if (width < w->GZZWidth)
        width = w->GZZWidth;
    if (height < w->GZZHeight)
        height = w->GZZHeight;
    row = ((ULONG)width + 15) >> 4 << 1;
    memset(s, 0, sizeof *s);
    s->size = row * (ULONG)height * SHADOW_PLANES;
    s->memory = AllocMem(s->size, MEMF_CHIP | MEMF_CLEAR);
    s->info = s->memory ? NewLayerInfo() : NULL;
    if (!s->info) {
        sh_close(s);
        return 0;
    }
    InitBitMap(&s->bits, SHADOW_PLANES, (LONG)row * 8, height);
    for (i = 0; i < SHADOW_PLANES; i++)
        s->bits.Planes[i] = s->memory + row * (ULONG)height * (ULONG)i;
    s->width = (WORD)width;
    s->height = (WORD)height;
    s->layer = CreateUpfrontLayer(s->info, &s->bits, 0, 0, w->GZZWidth - 1,
                                  w->GZZHeight - 1, LAYERSIMPLE, NULL);
    if (!s->layer) {
        sh_close(s);
        return 0;
    }
    sh_all(s);
    return 1;
}

void sh_close(struct shadow *s)
{
    WaitBlit();
    if (s->layer)
        DeleteLayer(0, s->layer);
    if (s->info)
        DisposeLayerInfo(s->info);
    if (s->memory)
        FreeMem(s->memory, s->size);
    memset(s, 0, sizeof *s);
}

void sh_fit(struct shadow *s, struct Window *w)
{
    long width = w->GZZWidth, height = w->GZZHeight, is, high;

    if (!s->layer)
        return;
    if (width > s->width)
        width = s->width;
    if (height > s->height)
        height = s->height;
    is = s->layer->bounds.MaxX + 1;
    high = s->layer->bounds.MaxY + 1;
    if (width == is && height == high)
        return;
    SizeLayer(0, s->layer, width - is, height - high);
    /* nobody is going to ask what is missing */
    EndUpdate(s->layer, BeginUpdate(s->layer));
    s->layer->Flags &= ~LAYERREFRESH;
    sh_all(s);
}

/* --------------------------------------------------------------- show --- */

void sh_touch(struct shadow *s, long x1, long y1, long x2, long y2)
{
    long c;

    if (x1 > x2) {
        c = x1;
        x1 = x2;
        x2 = c;
    }
    if (y1 > y2) {
        c = y1;
        y1 = y2;
        y2 = c;
    }
    if (x1 < 0)
        x1 = 0;
    if (y1 < 0)
        y1 = 0;
    if (x2 >= s->width)
        x2 = s->width - 1;
    if (y2 >= s->height)
        y2 = s->height - 1;
    if (x1 > x2 || y1 > y2)
        return;
    if (x1 < s->left)
        s->left = (WORD)x1;
    if (y1 < s->top)
        s->top = (WORD)y1;
    if (x2 > s->right)
        s->right = (WORD)x2;
    if (y2 > s->bottom)
        s->bottom = (WORD)y2;
}

void sh_all(struct shadow *s)
{
    nothing_drawn(s);
    sh_touch(s, 0, 0, s->width - 1, s->height - 1);
}

int sh_waits(const struct shadow *s) { return s->layer && s->right >= 0; }

/* A plane for the window. Bit n of table says what it has where the dot of the
 * program has colour n. */
static void mix(UWORD *to, const UWORD *a, const UWORD *b, long words, int table)
{
    UWORD c0 = table & 1 ? 0xFFFF : 0, c1 = table & 2 ? 0xFFFF : 0;
    UWORD c2 = table & 4 ? 0xFFFF : 0, c3 = table & 8 ? 0xFFFF : 0, p, q;

    while (words-- > 0) {
        p = *a++;
        q = *b++;
        *to++ = (UWORD)((~q & ((p & c1) | (~p & c0))) | (q & ((p & c3) | (~p & c2))));
    }
}

void sh_show(struct shadow *s, struct Window *w, struct Region *clip)
{
    long right = s->right, bottom = s->bottom, row = s->bits.BytesPerRow;
    long words = row / 2, plane = words * s->height, y;
    const UWORD *a = (const UWORD *)s->bits.Planes[0], *b = (const UWORD *)s->bits.Planes[1];
    int k, i, table[8], made = 0;
    const struct RegionRectangle *r;
    long x1, y1, x2, y2;
    struct BitMap to;
    PLANEPTR p;

    if (right >= w->GZZWidth)
        right = w->GZZWidth - 1;
    if (bottom >= w->GZZHeight)
        bottom = w->GZZHeight - 1;
    if (s->left > right || s->top > bottom) {
        nothing_drawn(s);
        return;
    }
    InitBitMap(&to, 8, row * 8, s->height);
    for (k = 0; k < 8; k++) {
        for (table[k] = i = 0; i < SHADOW_COLOURS; i++)
            table[k] |= (pen[i] >> k & 1) << i;
        for (i = 0; i < k && table[i] != table[k]; i++)
            ;
        made += i == k && table[k] && table[k] != 15 && table[k] != 10 && table[k] != 12;
    }
    WaitBlit();
    if (made && mixed_size < (ULONG)(plane * 2 * made)) {
        if (mixed)
            FreeMem(mixed, mixed_size);
        mixed_size = (ULONG)(plane * 2 * made);
        mixed = AllocMem(mixed_size, MEMF_CHIP);
        if (!mixed) {                            /* later perhaps */
            mixed_size = 0;
            return;
        }
    }
    for (made = k = 0; k < 8; k++) {
        for (i = 0; i < k && table[i] != table[k]; i++)
            ;
        if (i < k) {
            p = to.Planes[i];
        } else if (!table[k] || table[k] == 15) {
            p = table[k] ? (PLANEPTR)-1 : NULL;
        } else if (table[k] == 10 || table[k] == 12) {
            p = s->bits.Planes[table[k] == 12];
        } else {
            p = (PLANEPTR)(mixed + plane * made++);
            for (y = s->top; y <= bottom; y++)
                mix((UWORD *)p + y * words + (s->left >> 4), a + y * words + (s->left >> 4),
                    b + y * words + (s->left >> 4), (right >> 4) - (s->left >> 4) + 1,
                    table[k]);
        }
        to.Planes[k] = p;
    }
    if (!clip)
        BltBitMapRastPort(&to, s->left, s->top, w->RPort, s->left, s->top,
                          right - s->left + 1, bottom - s->top + 1, 0xC0);
    for (r = clip ? clip->RegionRectangle : NULL; r; r = r->Next) {
        x1 = clip->bounds.MinX + r->bounds.MinX;     /* they count from the corner */
        y1 = clip->bounds.MinY + r->bounds.MinY;
        x2 = clip->bounds.MinX + r->bounds.MaxX;
        y2 = clip->bounds.MinY + r->bounds.MaxY;
        if (x1 < s->left)
            x1 = s->left;
        if (y1 < s->top)
            y1 = s->top;
        if (x2 > right)
            x2 = right;
        if (y2 > bottom)
            y2 = bottom;
        if (x1 <= x2 && y1 <= y2)
            BltBitMapRastPort(&to, x1, y1, w->RPort, x1, y1, x2 - x1 + 1, y2 - y1 + 1, 0xC0);
    }
    WaitBlit();
    nothing_drawn(s);
}
