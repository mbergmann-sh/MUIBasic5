/*
 * MUIBasic5 - try and measure the source editor.
 *
 *   editbench [FILE name] [LINES n] [GOTO line] [BENCH] [VERBOSE]
 *             [PLAIN] [NOCOLUMN] [CLOSE] [WIDE]
 *
 * Without BENCH the window stays open until it is closed or Ctrl-C arrives.
 * VERBOSE prints each step of the start. PLAIN uses TextEditor.mcc itself,
 * NOCOLUMN leaves the line numbers out. CLOSE ends at once.
 * WIDE inserts a long line and scrolls 80 pixels to the right.
 * With BENCH real key events go through input.device, so the window has to
 * stay active. A time runs from sending the key until MUI has finished with it.
 */
#include <stdio.h>
#include <string.h>
#include <proto/exec.h>
#include <proto/dos.h>
#include <proto/intuition.h>
#include <proto/graphics.h>
#include <proto/keymap.h>
#include <proto/timer.h>
#include <proto/muimaster.h>
#include <clib/alib_protos.h>
#include <exec/execbase.h>
#include <dos/dosextens.h>
#include <devices/input.h>
#include <devices/inputevent.h>
#include <libraries/iffparse.h>
#include "mb5editor.h"
#include "mb5_lex.h"

struct Library *MUIMasterBase, *KeymapBase;
struct Device *TimerBase;
unsigned long __stack = 65536;

static Object *app, *win, *editor, *slider, *column;
static struct MsgPort *port;
static struct timerequest *timer;
static struct IOStdReq *input;
static ULONG efreq;
static ULONG sigs;
static LONG failures;

static const char *const sample[] = {
    "REM Line with a comment about the program",
    "FOR i%=1 TO 100 STEP 2",
    "  PRINT \"Value: \";i%;TAB(20);SQR(i%)*1.5",
    "  IF a$=\"yes\" AND total!>=&HFF THEN GOSUB drawbox",
    "NEXT i%",
    "WINDOW 2,\"Graphics\",(10,10)-(300,120),31",
    "drawbox:",
    "  LINE (x%,y%)-(x%+50,y%+20),3,bf ' filled box",
    "  DATA 10,20,red,\"green, blue\",3.5E+2",
    "  total!=total!+VAL(MID$(a$,3,2))/2",
    ""
};

static ULONG now(void)
{
    struct EClockVal v;
    efreq = ReadEClock(&v);
    return v.ev_lo;
}

static ULONG micros(ULONG ticks)
{
    return (ULONG)((unsigned long long)ticks * 1000000 / efreq);
}

static void print_ms(const char *what, ULONG us)
{
    printf("%-34s %6lu.%01lu ms\n", what, us / 1000, us % 1000 / 100);
}

static char *make_text(LONG lines)
{
    char *text = AllocVec(lines * 64 + 1, MEMF_ANY), *p = text;
    LONG i;
    if (text) {
        for (i = 0; i < lines; i++)
            p += sprintf(p, "%s\n", sample[i % (sizeof sample / sizeof *sample)]);
        if (p > text)
            p[-1] = '\0';
    }
    return text;
}

static char *read_file(CONST_STRPTR name)
{
    BPTR f = Open(name, MODE_OLDFILE);
    char *text = NULL;
    if (f) {
        LONG size;
        Seek(f, 0, OFFSET_END);
        size = Seek(f, 0, OFFSET_BEGINNING);
        if (size >= 0 && (text = AllocVec(size + 1, MEMF_ANY | MEMF_CLEAR)) &&
            Read(f, text, size) != size) {
            FreeVec(text);
            text = NULL;
        }
        Close(f);
    }
    return text;
}

static IPTR value(Object *o, ULONG attr)
{
    IPTR v = 0;
    get(o, attr, &v);
    return v;
}

/* Lets MUI work until it has nothing left to do. */
static void settle(void)
{
    LONG i;
    for (i = 0; i < 10; i++) {
        DoMethod(app, MUIM_Application_NewInput, (IPTR)&sigs);
        if (sigs && !(SetSignal(0, 0) & sigs))
            Delay(1);
    }
}

/* Waits until the colours have followed. Prints the time if name is given. */
static void colours(const char *name)
{
    ULONG t = now(), worst = 0;

    while (value(editor, MUIA_MB5Editor_Pending)) {
        ULONG one = now();
        DoMethod(app, MUIM_Application_NewInput, (IPTR)&sigs);
        one = now() - one;
        if (one > worst)
            worst = one;
        if (now() - t > 60 * efreq) {
            printf("FAIL: lines still wait for their colours after 60 s\n");
            failures++;
            return;
        }
        if (sigs && !(SetSignal(0, 0) & sigs))
            Wait(sigs);
    }
    if (name) {
        print_ms(name, micros(now() - t));
        print_ms("  longest piece of work", micros(worst));
    }
}

/* Private to TextEditor.mcc (private.h): width of the longest line. */
#define MUIA_TextEditor_HSlider_Ent 0xad000049UL

static const char extra[] =
    "0123456789012345678901234567890123456789012345678901234567890123456789"
    "0123456789012345678901234567890123456789012345678901234567890123456789";

static void widths(void)
{
    LONG before, longer, undone, fresh;

    set(editor, MUIA_TextEditor_CursorY, 1000);
    set(editor, MUIA_TextEditor_CursorX, 0);
    settle();
    before = value(editor, MUIA_TextEditor_HSlider_Ent);
    DoMethod(editor, MUIM_TextEditor_InsertText, (IPTR)extra,
             MUIV_TextEditor_InsertText_Cursor);
    settle();
    longer = value(editor, MUIA_TextEditor_HSlider_Ent);
    DoMethod(editor, MUIM_TextEditor_ARexxCmd, (IPTR)"UNDO");
    settle();
    undone = value(editor, MUIA_TextEditor_HSlider_Ent);
    /* Another tab size makes the class measure everything again. */
    set(editor, MUIA_TextEditor_TabSize, 7);
    set(editor, MUIA_TextEditor_TabSize, 4);
    settle();
    fresh = value(editor, MUIA_TextEditor_HSlider_Ent);
    printf("longest line: %ld, with a longer line %ld, after undo %ld, measured again %ld\n",
           before, longer, undone, fresh);
    if (longer <= before || undone != before || fresh != before) {
        printf("FAIL: the width of the longest line is wrong\n");
        failures++;
    }
}

/* First row with something drawn on the background, counted from y. */
static LONG first_ink(LONG x, LONG width, LONG y, LONG height)
{
    struct RastPort *rp = _window(editor)->RPort;
    LONG i, row, back = ReadPixel(rp, x + width, y);

    for (row = 0; row < height; row++)
        for (i = 0; i < width; i++)
            if ((LONG)ReadPixel(rp, x + i, y + row) != back)
                return row;
    return -1;
}

/* A line number has to be as high as its line, also between two lines. */
static void alignment(void)
{
    LONG height = value(editor, MUIA_TextEditor_Prop_DeltaFactor), i;
    LONG top = _mtop(editor), line = 991;      /* "FOR": as high as digits */

    for (i = 0; i < 2; i++) {
        LONG text, number;
        set(slider, MUIA_Prop_First, line * height - (i ? 3 : 0));
        settle();
        /* The line above is a comment; skip what is left of it. */
        text = first_ink(_mleft(editor), 24, top + (i ? 3 : 0), 2 * height);
        number = first_ink(_mright(column) - 24, 22, top + (i ? 3 : 0), 2 * height);
        printf("alignment: text in row %ld, number in row %ld\n", text, number);
        if (text < 0 || text != number) {
            printf("FAIL: the line numbers are not beside their lines\n");
            failures++;
        }
    }
}

static void send_key(UWORD code, UWORD qualifier)
{
    struct InputEvent ev;
    memset(&ev, 0, sizeof ev);
    ev.ie_Class = IECLASS_RAWKEY;
    ev.ie_Code = code;
    ev.ie_Qualifier = qualifier;
    input->io_Command = IND_WRITEEVENT;
    input->io_Flags = 0;
    input->io_Data = &ev;
    input->io_Length = sizeof ev;
    DoIO((struct IORequest *)input);
}

/* Presses a key that changes the text. Time in ticks, 0 if nothing happened. */
static ULONG press(UWORD code, UWORD qualifier)
{
    ULONG edits = value(editor, MUIA_MB5Editor_Edits);
    ULONG start = now(), t;

    send_key(code, qualifier);
    for (;;) {
        DoMethod(app, MUIM_Application_NewInput, (IPTR)&sigs);
        t = now() - start;
        if (value(editor, MUIA_MB5Editor_Edits) != edits)
            break;
        while (!(SetSignal(0, 0) & sigs) && now() - start < 5 * efreq)
            ;
        if (now() - start >= 5 * efreq) {
            t = 0;
            break;
        }
    }
    send_key(code | IECODE_UP_PREFIX, qualifier);
    settle();
    return t ? t : 0;
}

static void type(const char *name, LONG line, const char *text)
{
    ULONG sum = 0, worst = 0, count = 0, blocks, edits;
    char label[80];
    LONG wrong;

    set(editor, MUIA_TextEditor_CursorY, line - 1);
    set(editor, MUIA_TextEditor_CursorX, 0);
    settle();
    blocks = value(editor, MUIA_MB5Editor_Blocks);
    edits = value(editor, MUIA_MB5Editor_Edits);
    for (; *text; text++) {
        UBYTE key[8];
        ULONG t;
        UWORD code = 0x44, qualifier = 0;           /* Return */
        if (*text != '\n') {
            if (MapANSI((CONST_STRPTR)text, 1, (STRPTR)key, 4, NULL) != 1) {
                printf("FAIL: no key for '%c'\n", *text);
                failures++;
                return;
            }
            code = key[0];
            qualifier = key[1];
        }
        t = micros(press(code, qualifier));
        if (!t) {
            printf("FAIL: key '%c' did not change the text\n", *text);
            failures++;
            return;
        }
        sum += t;
        count++;
        if (t > worst)
            worst = t;
    }
    sprintf(label, "%s, line %ld, average", name, line);
    print_ms(label, sum / count);
    sprintf(label, "%s, line %ld, slowest", name, line);
    print_ms(label, worst);
    printf("  %lu keys, %lu SetBlock calls\n", count,
           value(editor, MUIA_MB5Editor_Blocks) - blocks);
    if (value(editor, MUIA_MB5Editor_Edits) - edits != count) {
        LONG y = value(editor, MUIA_TextEditor_CursorY);
        STRPTR got = (STRPTR)DoMethod(editor, MUIM_TextEditor_ExportBlock,
            MUIF_TextEditor_ExportBlock_FullLines |
            MUIF_TextEditor_ExportBlock_TakeBlock, 0, y, 0, y);
        printf("FAIL: %lu changes for %lu keys; line %ld is now: %s\n",
               value(editor, MUIA_MB5Editor_Edits) - edits, count, y + 1,
               got ? (char *)got : "?");
        FreeVec(got);
        failures++;
    }
    if (value(editor, MUIA_MB5Editor_Highlight)) {
        colours("  colours complete after");
        wrong = DoMethod(editor, MUIM_MB5Editor_ColourLines, line - 3, line + 3);
        if (wrong) {
            printf("FAIL: %ld columns had the wrong colour\n", wrong);
            failures++;
        }
    }
}

/* Where does the time go? Everything in the middle of the text. */
static void parts(void)
{
    LONG y = value(editor, MUIA_MB5Editor_Lines) / 2, i, n = 20;
    ULONG t, sum = 0;
    APTR line;

    set(editor, MUIA_TextEditor_CursorY, y);
    set(editor, MUIA_TextEditor_CursorX, 0);
    settle();
    t = now();
    for (i = 0; i < n; i++)
        value(editor, MUIA_TextEditor_CursorY);
    print_ms("part: get CursorY", micros(now() - t) / n);
    t = now();
    for (i = 0; i < n; i++) {
        line = (APTR)DoMethod(editor, MUIM_TextEditor_ExportBlock,
            MUIF_TextEditor_ExportBlock_FullLines |
            MUIF_TextEditor_ExportBlock_TakeBlock, 0, y, 0, y);
        FreeVec(line);
    }
    print_ms("part: ExportBlock", micros(now() - t) / n);
    t = now();
    for (i = 0; i < n; i++)
        DoMethod(editor, MUIM_MB5Editor_ColourLines, y, y);
    print_ms("part: export, lex and compare", micros(now() - t) / n);
    t = now();
    for (i = 0; i < n; i++)
        DoMethod(editor, MUIM_TextEditor_SetBlock, 0, y, 1, y,
                 MUIF_TextEditor_SetBlock_Color, i & 1 ? 1 : 2);
    print_ms("part: SetBlock", micros(now() - t) / n);
    DoMethod(editor, MUIM_MB5Editor_ColourLines, y, y);
    /* A letter handed to the class directly, without input.device and MUI. */
    for (i = 0; i < n; i++) {
        t = now();
        DoMethod(editor, MUIM_TextEditor_InsertText, (IPTR)"a",
                 MUIV_TextEditor_InsertText_Cursor);
        sum += now() - t;
        settle();
    }
    print_ms("part: InsertText one letter", micros(sum) / n);
    /* A key that changes nothing: what input.device, Intuition and MUI need. */
    for (sum = 0, i = 0; i < n; i++) {
        t = now();
        send_key(0x60, IEQUALIFIER_LSHIFT);
        while (!(SetSignal(0, 0) & sigs) && now() - t < efreq)
            ;
        DoMethod(app, MUIM_Application_NewInput, (IPTR)&sigs);
        sum += now() - t;
        send_key(0x60 | IECODE_UP_PREFIX, 0);
        settle();
    }
    print_ms("part: key without effect", micros(sum) / n);
    fflush(stdout);
}

static void scroll(const char *name, LONG step, LONG count)
{
    LONG height = value(editor, MUIA_TextEditor_Prop_DeltaFactor), i;
    ULONG sum = 0, worst = 0;
    char label[80];

    set(slider, MUIA_Prop_First, 1000 * height);
    settle();
    for (i = 1; i <= count; i++) {
        ULONG t = now();
        set(slider, MUIA_Prop_First, (1000 + i * step) * height);
        t = micros(now() - t);
        sum += t;
        if (t > worst)
            worst = t;
        settle();
    }
    sprintf(label, "scroll %s, average", name);
    print_ms(label, sum / count);
    sprintf(label, "scroll %s, slowest", name);
    print_ms(label, worst);
}

/* Two loops with known cycle counts tell how fast the CPU really is. */
static void cpu(void)
{
    ULONG t, n = 2000000;
    UWORD a = SysBase->AttnFlags;

    now();
    Forbid();
    t = now();
    __asm__ volatile ("1: subq.l #1,%0\n\tbne.s 1b" : "+d"(n) : : "cc");
    t = now() - t;
    Permit();
    printf("CPU: 680%s, Exec %d.%d, %lu ns per loop (68030/50 with cache: 160)\n",
           a & 0x80 ? "60" : a & AFF_68040 ? "40" : a & AFF_68030 ? "30" :
           a & AFF_68020 ? "20" : "00", SysBase->LibNode.lib_Version,
           SysBase->LibNode.lib_Revision, micros(t) / 2000);
}

static void measure_all(const char *title)
{
    LONG lines = value(editor, MUIA_MB5Editor_Lines);
    printf("\n--- %s\n", title);
    parts();
    colours(NULL);
    type("type", 1, "\nFOR i%=1 TO 9:PRINT \"abc\";i%:NEXT ' x");
    type("type", lines / 2, "\nFOR i%=1 TO 9:PRINT \"abc\";i%:NEXT ' x");
    type("type", lines - 4, "\nFOR i%=1 TO 9:PRINT \"abc\";i%:NEXT ' x");
    type("quote before the line", lines / 2 + 1, "\"");
    fflush(stdout);
}

static void bench(void)
{
    ULONG t, lines, blocks;
    char *block;

    cpu();
    if (value(editor, MUIA_MB5Editor_Lines) < 2000) {
        printf("FAIL: BENCH needs 2000 lines, the editor reports %lu\n",
               value(editor, MUIA_MB5Editor_Lines));
        failures++;
        return;
    }
    printf("TextEditor.mcc %lu.%lu, MUI %d.%d, %lu lines, %lu visible\n",
           value(editor, MUIA_Version), value(editor, MUIA_Revision),
           MUIMasterBase->lib_Version, MUIMasterBase->lib_Revision,
           value(editor, MUIA_MB5Editor_Lines),
           value(editor, MUIA_TextEditor_Prop_Visible));

    alignment();
    measure_all("colours on, NoWrap");
    scroll("1 line", 1, 20);
    scroll("20 lines", 20, 20);

    /* Inserting 100 lines at once, like a paste. */
    if ((block = make_text(100))) {
        set(editor, MUIA_TextEditor_CursorY, 1500);
        set(editor, MUIA_TextEditor_CursorX, 0);
        settle();
        blocks = value(editor, MUIA_MB5Editor_Blocks);
        t = now();
        DoMethod(editor, MUIM_TextEditor_InsertText, (IPTR)block,
                 MUIV_TextEditor_InsertText_Cursor);
        print_ms("insert 100 lines", micros(now() - t));
        colours("  colours complete after");
        printf("  %lu SetBlock calls\n", value(editor, MUIA_MB5Editor_Blocks) - blocks);
        lines = DoMethod(editor, MUIM_MB5Editor_ColourLines, 1495, 1605);
        if (lines) {
            printf("FAIL: %lu columns had the wrong colour after inserting\n", lines);
            failures++;
        }
        FreeVec(block);
        settle();
    }

    widths();
    colours(NULL);

    set(editor, MUIA_MB5Editor_Highlight, FALSE);
    measure_all("colours off, NoWrap");
    set(editor, MUIA_MB5Editor_Highlight, TRUE);

    printf("\n%s: %ld problems\n", failures ? "FAIL" : "OK", failures);
}

/*
 * A crash in the GUI would only show a guru. Instead, print where it happened:
 * the program counter and all addresses on the stack that lie in this program,
 * as offsets for "m68k-amigaos-objdump -d". Then the program hangs on purpose.
 */
ULONG trap_number, trap_pc, trap_sp;

static void trap_report(void)
{
    struct Process *me = (struct Process *)FindTask(NULL);
    struct CommandLineInterface *cli = BADDR(me->pr_CLI);
    ULONG *seg = BADDR(cli->cli_Module);
    ULONG code = (ULONG)(seg + 1), size = seg[-1];
    ULONG *sp = (ULONG *)(trap_sp & ~1UL), i, shown = 0;

    printf("FAIL: trap %lu, PC %08lx = code+%lx, code at %08lx, size %lx\n",
           trap_number, trap_pc, trap_pc - code, code, size);
    for (i = 0; i < 2000 && shown < 40 && (ULONG)sp < (ULONG)me->pr_Task.tc_SPUpper; i++) {
        ULONG v = *sp;
        sp = (ULONG *)((ULONG)sp + 2);
        if (v > code && v < code + size) {
            printf("  sp+%lx: code+%lx\n", (ULONG)sp - 2 - trap_sp, v - code);
            shown++;
        }
    }
    fflush(stdout);
    for (;;)
        Wait(0);
}
void (*trap_target)(void) = trap_report;

void trap_entry(void);
__asm__(
    "\t.text\n\t.even\n_trap_entry:\n"
    "\tmove.l (%sp)+,_trap_number\n"
    "\tmove.l 2(%sp),_trap_pc\n"
    "\tmove.l %a0,-(%sp)\n"
    "\tmove.l %usp,%a0\n"
    "\tmove.l %a0,_trap_sp\n"
    "\tmove.l (%sp)+,%a0\n"
    "\tmove.l _trap_target,2(%sp)\n"
    "\trte\n");

static LONG verbose;

static void step(const char *what)
{
    if (verbose) {
        printf("step: %s\n", what);
        Delay(10);              /* time for other tasks to fail */
    }
}

static ULONG stack_size(void)
{
    struct Task *me = FindTask(NULL);
    return (ULONG)me->tc_SPUpper - (ULONG)me->tc_SPLower;
}

/* Bytes left between here and the lower end of the stack. */
static ULONG stack_left(void)
{
    UBYTE here;
    return (ULONG)&here - (ULONG)FindTask(NULL)->tc_SPLower;
}

static BOOL open_devices(void)
{
    if (!(port = CreateMsgPort()))
        return FALSE;
    timer = (struct timerequest *)CreateIORequest(port, sizeof *timer);
    input = (struct IOStdReq *)CreateIORequest(port, sizeof *input);
    if (!timer || !input)
        return FALSE;
    if (OpenDevice((CONST_STRPTR)TIMERNAME, UNIT_ECLOCK, (struct IORequest *)timer, 0)) {
        timer->tr_node.io_Device = NULL;
        return FALSE;
    }
    TimerBase = timer->tr_node.io_Device;
    if (OpenDevice((CONST_STRPTR)"input.device", 0, (struct IORequest *)input, 0)) {
        input->io_Device = NULL;
        return FALSE;
    }
    return TRUE;
}

static void close_devices(void)
{
    if (input && input->io_Device)
        CloseDevice((struct IORequest *)input);
    if (timer && timer->tr_node.io_Device)
        CloseDevice((struct IORequest *)timer);
    DeleteIORequest((struct IORequest *)input);
    DeleteIORequest((struct IORequest *)timer);
    DeleteMsgPort(port);
}

int main(void)
{
    struct { STRPTR file; LONG *lines; LONG *line; LONG bench; LONG verbose; LONG plain; LONG nocolumn; LONG close; LONG wide; } args = { 0 };
    struct RDArgs *rd;
    char *text = NULL;
    Object *hslider;
    int rc = RETURN_FAIL;
    ULONG t;

    FindTask(NULL)->tc_TrapCode = (APTR)trap_entry;
    setvbuf(stdout, NULL, _IONBF, 0);
    rd = ReadArgs((CONST_STRPTR)"FILE,LINES/K/N,GOTO/K/N,BENCH/S,VERBOSE/S,PLAIN/S,NOCOLUMN/S,CLOSE/S,WIDE/S", (LONG *)&args, NULL);
    if (!rd) {
        PrintFault(IoErr(), (CONST_STRPTR)"editbench");
        return RETURN_FAIL;
    }
    verbose = args.verbose;
    step("arguments read");
    if (verbose)
        printf("stack: %lu bytes, %lu left\n", stack_size(), stack_left());
    MUIMasterBase = OpenLibrary((CONST_STRPTR)MUIMASTER_NAME, MUIMASTER_VMIN);
    KeymapBase = OpenLibrary((CONST_STRPTR)"keymap.library", 37);
    text = args.file ? read_file(args.file) : make_text(args.lines ? *args.lines : 3000);
    if (!MUIMasterBase || !KeymapBase || !text || !open_devices()) {
        printf("FAIL: library, device or text not available\n");
        goto end;
    }
    if (!mb5editor_init()) {
        printf("FAIL: TextEditor.mcc not available\n");
        goto end;
    }
    step("classes created");
    slider = ScrollbarObject, End;
    hslider = ScrollbarObject, MUIA_Group_Horiz, TRUE, End;
    step("sliders created");
    editor = args.plain ? TextEditorObject,
        InputListFrame,
        MUIA_TextEditor_Slider, (Tag)slider,
    End : MB5EditorObject,
        InputListFrame,
        MUIA_CycleChain, TRUE,
        MUIA_TextEditor_Slider, (Tag)slider,
        MUIA_TextEditor_HorizontalSlider, (Tag)hslider,
    End;
    step(editor ? "editor created" : "no editor object");
    column = !editor ? NULL : args.plain || args.nocolumn ? HSpace(8) : MB5LineNumbersObject,
        MUIA_Font, MUIV_Font_Fixed,
        MUIA_MB5LineNumbers_Editor, (Tag)editor,
        MUIA_MB5LineNumbers_Slider, (Tag)slider,
    End;
    step(column ? "line numbers created" : "no line numbers object");
    app = ApplicationObject,
        MUIA_Application_Title,   (Tag)"MB5 editbench",
        MUIA_Application_Version, (Tag)"$VER: editbench 0.1 (01.01.2027)",
        MUIA_Application_Base,    (Tag)"MB5EDITBENCH",
        SubWindow, win = WindowObject,
            MUIA_Window_Title, (Tag)"MB5Editor",
            MUIA_Window_ID,    MAKE_ID('B', 'N', 'C', 'H'),
            MUIA_Window_Width, MUIV_Window_Width_Visible(80),
            MUIA_Window_Height, MUIV_Window_Height_Visible(75),
            WindowContents, VGroup,
                MUIA_Group_Spacing, 0,
                Child, HGroup,
                    MUIA_Group_Spacing, 0,
                    Child, (Tag)column,
                    Child, (Tag)editor,
                    Child, (Tag)slider,
                End,
                Child, (Tag)hslider,
            End,
        End,
    End;
    if (!app) {
        printf("FAIL: no application object\n");
        goto end;
    }
    DoMethod(win, MUIM_Notify, MUIA_Window_CloseRequest, TRUE, (IPTR)app, 2,
             MUIM_Application_ReturnID, MUIV_Application_ReturnID_Quit);

    step("application created");
    t = now();
    if (args.plain)
        set(editor, MUIA_TextEditor_Contents, text);
    else
        DoMethod(editor, MUIM_MB5Editor_SetText, (IPTR)text);
    t = now() - t;
    print_ms("load with colours", micros(t));
    t = now();
    set(win, MUIA_Window_Open, TRUE);
    print_ms("open the window", micros(now() - t));
    if (value(win, MUIA_Window_Open)) {
        set(win, MUIA_Window_ActiveObject, editor);
        settle();
        if (args.line) {
            set(editor, MUIA_TextEditor_CursorY, *args.line - 1);
            settle();
        }
        if (args.wide) {
            DoMethod(editor, MUIM_TextEditor_InsertText, (IPTR)extra,
                     MUIV_TextEditor_InsertText_Cursor);
            settle();
            set(hslider, MUIA_Prop_First, 80);
            settle();
            printf("scrolled to pixel %ld\n", value(hslider, MUIA_Prop_First));
        }
        if (args.bench)
            bench();
        else if (!args.close)
            while (DoMethod(app, MUIM_Application_NewInput, (IPTR)&sigs)
                   != (ULONG)MUIV_Application_ReturnID_Quit)
                if (sigs && ((sigs = Wait(sigs | SIGBREAKF_CTRL_C)) & SIGBREAKF_CTRL_C))
                    break;
        rc = failures ? RETURN_FAIL : RETURN_OK;
    } else {
        printf("FAIL: the window did not open\n");
    }
    step("closing");
    set(win, MUIA_Window_Open, FALSE);
end:
    if (app)
        MUI_DisposeObject(app);
    mb5editor_exit();
    close_devices();
    FreeVec(text);
    if (KeymapBase)
        CloseLibrary(KeymapBase);
    if (MUIMasterBase)
        CloseLibrary(MUIMasterBase);
    FreeArgs(rd);
    return rc;
}
