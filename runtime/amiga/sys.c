/*
 * MUIBasic5 - keys, directories and memory on AmigaOS (V37 or newer).
 */
#include <dos/dos.h>
#include <dos/dosextens.h>
#include <exec/execbase.h>
#include <exec/memory.h>
#include <exec/tasks.h>
#include <graphics/gfxbase.h>
#include <resources/potgo.h>
#include <proto/dos.h>
#include <proto/exec.h>
#include <proto/graphics.h>
#include <proto/potgo.h>
#include "mb5_sys.h"

const char *const sys_printer = "PRT:";

static int raw;

/* The C library calculates with the mathieee libraries of the system. With an
 * FPU, opening mathieeesingbas.library leaves the FPU of this task rounding to
 * SINGLE, and then DOUBLE has only 7 digits, too. Seen on AmigaOS 3.2, 68040. */
void sys_start(void)
{
    if (SysBase->AttnFlags & (AFF_68881 | AFF_68882 | AFF_FPU40))
        __asm__ volatile (".word 0xf23c,0x9000,0,0x0080");  /* fmove.l #$80,fpcr */
}

int sys_break(void)
{
    return (SetSignal(0, SIGBREAKF_CTRL_C) & SIGBREAKF_CTRL_C) != 0;
}

int sys_key(int wait)
{
    BPTR in = Input();
    UBYTE c;

    if (!in || !IsInteractive(in))
        return -2;
    if (!raw && SetMode(in, 1))
        raw = 1;
    if (!wait && !WaitForChar(in, 1))
        return -1;
    return Read(in, &c, 1) == 1 ? c : -1;
}

void sys_cooked(void)
{
    if (raw)
        SetMode(Input(), 0);
    raw = 0;
}

int sys_files(const char *path, void (*show)(const char *name, int directory))
{
    struct FileInfoBlock *fib = AllocDosObject(DOS_FIB, NULL);
    BPTR lock = fib ? Lock((CONST_STRPTR)path, ACCESS_READ) : (BPTR)0;
    int good = lock && Examine(lock, fib);

    if (good && fib->fib_DirEntryType < 0) {
        show((const char *)fib->fib_FileName, 0);
    } else if (good) {
        while (ExNext(lock, fib))
            show((const char *)fib->fib_FileName, fib->fib_DirEntryType > 0);
    }
    if (lock)
        UnLock(lock);
    if (fib)
        FreeDosObject(DOS_FIB, fib);
    return good;
}

long sys_memory(long which)
{
    struct Task *me = FindTask(NULL);
    UBYTE *p;

    if (which == -2) {                  /* never used: still zero or not, the
                                           system does not say; what is left */
        p = (UBYTE *)&me;
        return p > (UBYTE *)me->tc_SPLower ? p - (UBYTE *)me->tc_SPLower : 0;
    }
    return (long)AvailMem(which == -1 ? MEMF_ANY : MEMF_ANY | MEMF_LARGEST);
}

void *sys_allocate(long size, int kind)
{
    static const ULONG flags[8] = {
        MEMF_CHIP, MEMF_FAST, MEMF_PUBLIC, MEMF_CHIP | MEMF_CLEAR,
        MEMF_FAST | MEMF_CLEAR, MEMF_PUBLIC | MEMF_CLEAR, MEMF_ANY, MEMF_ANY | MEMF_CLEAR
    };

    return AllocVec((ULONG)size, flags[kind & 7]);
}

void sys_release(void *memory) { FreeVec(memory); }

/* Not with localtime() of the C library: that one needs locale.library, which
 * is on disk and came with AmigaOS 2.1. */
double sys_clock(int *year, int *month, int *day)
{
    static const UBYTE days[] = {31, 28, 31, 30, 31, 30, 31, 31, 30, 31, 30, 31};
    struct DateStamp now;
    LONG left;
    int y = 1978, m = 0, length;

    DateStamp(&now);
    if (year) {
        left = now.ds_Days;
        while (left >= (length = 365 + !(y & 3)))        /* until 2099 */
            left -= length, y++;
        while (left >= (length = days[m] + (m == 1 && !(y & 3))))
            left -= length, m++;
        *year = y;
        *month = m + 1;
        *day = (int)left + 1;
    }
    return now.ds_Minute * 60.0 + now.ds_Tick / (double)TICKS_PER_SECOND;
}

int sys_assign(const char *name)
{
    struct DosList *list = LockDosList(LDF_ASSIGNS | LDF_VOLUMES | LDF_READ);
    int found = FindDosEntry(list, (CONST_STRPTR)name, LDF_ASSIGNS | LDF_VOLUMES) != NULL;

    UnLockDosList(LDF_ASSIGNS | LDF_VOLUMES | LDF_READ);
    return found;
}

long sys_handle(FILE *file)
{
    StdFileDes *d = _lx_fhfromfd(fileno(file));

    return d && (d->lx_flags & LX_FILE) ? d->lx_fh : 0;
}

/* An own base: that of screen.c is only there with windows. */
static struct GfxBase *gfx(void)
{
    static struct GfxBase *base;

    if (!base && (base = (struct GfxBase *)OpenLibrary((CONST_STRPTR)"graphics.library", 33)))
        CloseLibrary((struct Library *)base);    /* it is in ROM and stays */
    return base;
}

unsigned long sys_frames(void)
{
    const struct GfxBase *base = gfx();

    return base ? base->VBCounter : 0;
}

int sys_chipset(void)
{
    const struct GfxBase *base = gfx();
    int bits = base && base->LibNode.lib_Version >= 36 ? base->ChipRevBits0 : 0;

    return (bits & (GFXF_AA_ALICE | GFXF_AA_LISA)) == (GFXF_AA_ALICE | GFXF_AA_LISA) ? 2
         : bits & GFXF_HR_DENISE ? 1 : 0;
}

/* The hardware counts for one picture after START. The last result counts until the
 * next one is ready, so a program only waits the first time. */
#define POT_START  0x0001
#define POT_RIGHT  0x5000                        /* DATRX, DATRY */
#define POT1DAT    (*(volatile UWORD *)0xDFF014)
struct Library *PotgoBase;
static UWORD pot_bits;

int sys_pot(int y)
{
    static UWORD last;
    static ULONG since;
    const struct GfxBase *base = gfx();

    if (!base)
        return 0;
    if (!PotgoBase) {
        PotgoBase = OpenResource((CONST_STRPTR)POTGONAME);
        if (PotgoBase)
            pot_bits = AllocPotBits(POT_START | POT_RIGHT);
        if (pot_bits == (POT_START | POT_RIGHT)) {
            WritePotgo(POT_START, pot_bits);
            Delay(3);
            since = base->VBCounter - 2;
        }
    }
    if (pot_bits != (POT_START | POT_RIGHT))
        return 0;                                /* somebody else has them */
    if (base->VBCounter - since >= 2) {
        last = POT1DAT;
        WritePotgo(POT_START, pot_bits);
        since = base->VBCounter;
    }
    return y ? last >> 8 : last & 255;
}

void sys_done(void)
{
    if (PotgoBase && pot_bits)
        FreePotBits(pot_bits);
    pot_bits = 0;
    PotgoBase = NULL;
}
