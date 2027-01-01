/*
 * MUIBasic5 - is this the right processor? Called before the C library has
 * started, compiled for the 68000: no global variables, no library functions.
 * The Makefile sets MB5_CPU to 68000 ... 68060 and MB5_FPU to 1 or 0.
 */
#include <dos/dosextens.h>
#include <exec/execbase.h>
#include <workbench/startup.h>
#include <intuition/intuition.h>

/* the local variables below take the place of the global ones */
#define __NOLIBBASE__
#include <proto/dos.h>
#include <proto/exec.h>
#include <proto/intuition.h>

#if MB5_CPU == 68000
#define MB5_NEEDED 0
#elif MB5_CPU == 68020 && !MB5_FPU
#define MB5_NEEDED AFF_68020
#define MB5_NEEDED_TEXT "68020 processor or better"
#elif MB5_CPU == 68020
#define MB5_NEEDED (AFF_68020 | AFF_68881)
#define MB5_NEEDED_TEXT "68020 processor or better with FPU"
#elif MB5_CPU == 68040
#define MB5_NEEDED (AFF_68040 | AFF_FPU40)
#define MB5_NEEDED_TEXT "68040 or 68060 processor with FPU"
#elif MB5_CPU == 68060
#define MB5_NEEDED (AFF_68060 | AFF_FPU40)
#define MB5_NEEDED_TEXT "68060 processor with FPU"
#endif

int mb5_wrong_cpu(void)
{
#if MB5_NEEDED
    struct ExecBase *SysBase = *(struct ExecBase **)4;
    struct Process *me;
    struct Message *message;

    if ((SysBase->AttnFlags & (MB5_NEEDED)) == (MB5_NEEDED))
        return 0;
    me = (struct Process *)FindTask(NULL);
    if (me->pr_CLI) {
        struct DosLibrary *DOSBase =
            (struct DosLibrary *)OpenLibrary((CONST_STRPTR)"dos.library", 0);
        if (DOSBase) {
            Write(Output(), (APTR)"This program needs a " MB5_NEEDED_TEXT ".\n",
                  sizeof "This program needs a " MB5_NEEDED_TEXT ".\n" - 1);
            CloseLibrary((struct Library *)DOSBase);
        }
    } else {
        struct IntuitionBase *IntuitionBase = (struct IntuitionBase *)
            OpenLibrary((CONST_STRPTR)"intuition.library", 36);
        WaitPort(&me->pr_MsgPort);
        message = GetMsg(&me->pr_MsgPort);
        if (IntuitionBase) {
            struct EasyStruct es;
            es.es_StructSize = sizeof es;
            es.es_Flags = 0;
            es.es_Title = (UBYTE *)"MUIBasic5";
            es.es_TextFormat = (UBYTE *)"This program needs a " MB5_NEEDED_TEXT ".";
            es.es_GadgetFormat = (UBYTE *)"OK";
            EasyRequestArgs(NULL, &es, NULL, NULL);
            CloseLibrary((struct Library *)IntuitionBase);
        }
        Forbid();
        ReplyMsg(message);
    }
    return 1;
#else
    return 0;
#endif
}
