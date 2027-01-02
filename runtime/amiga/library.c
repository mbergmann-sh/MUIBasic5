/*
 * MUIBasic5 - LIBRARY and CALL on AmigaOS: opens libraries and jumps.
 */
#include <dos/dosextens.h>
#include <exec/execbase.h>
#include <proto/dos.h>
#include <proto/exec.h>
#include <proto/graphics.h>
#include <proto/intuition.h>
#include "mb5_hook.h"
#include "mb5_library.h"

void *nat_open(const char *name) { return OpenLibrary((CONST_STRPTR)name, 0); }
void nat_close(void *base) { CloseLibrary(base); }

void nat_quiet(int on)
{
    struct Process *me = (struct Process *)FindTask(NULL);
    static APTR window;

    if (on) {
        window = me->pr_WindowPtr;
        me->pr_WindowPtr = (APTR)-1;
    } else {
        me->pr_WindowPtr = window;
    }
}

/* to_library(reg, entry, base, result): all registers from reg, a6 is the base.
 * to_code(entry, arg, count): C order on the stack, and the code may change every
 * register. */
void to_library(const long *reg, long entry, void *base, long *result);
void to_code(long entry, const long *arg, long count);
__asm(
"	.text\n"
"	.even\n"
"_to_library:\n"
"	movem.l	d2-d7/a2-a6,-(sp)\n"
"	move.l	48(sp),a5\n"
"	move.l	56(sp),a6\n"
"	pea	1f(pc)\n"
"	move.l	56(sp),-(sp)\n"
"	movem.l	(a5),d0-d7/a0-a4\n"
"	rts\n"
"1:	move.l	60(sp),a0\n"
"	move.l	d0,(a0)+\n"
"	move.l	d1,(a0)\n"
"	movem.l	(sp)+,d2-d7/a2-a6\n"
"	rts\n"
"_to_code:\n"
"	link	a6,#0\n"
"	movem.l	d2-d7/a2-a5,-(sp)\n"
"	move.l	_to_code_sp,-(sp)\n"             /* a CALLBACK may get here again */
"	move.l	sp,_to_code_sp\n"
"	move.l	12(a6),a0\n"
"	move.l	16(a6),d0\n"
"	move.l	d0,d1\n"
"	add.l	d1,d1\n"
"	add.l	d1,d1\n"
"	add.l	d1,a0\n"
"	bra.s	3f\n"
"2:	move.l	-(a0),-(sp)\n"
"3:	subq.l	#1,d0\n"
"	bpl.s	2b\n"
"	move.l	8(a6),a0\n"
"	jsr	(a0)\n"
"	move.l	_to_code_sp,sp\n"
"	move.l	(sp)+,_to_code_sp\n"
"	movem.l	(sp)+,d2-d7/a2-a5\n"
"	move.l	(sp)+,a6\n"
"	rts\n"
"	.comm	_to_code_sp,4\n"
);

/* to_machine(jump): a word, an address and so on are on the stack, or below it. */
void to_machine(struct mb5_jump *j);
__asm(
"	.text\n"
"	.even\n"
"_to_machine:\n"
"	link	a6,#0\n"
"	movem.l	d2-d7/a2-a5,-(sp)\n"
"	move.l	_to_code_sp,-(sp)\n"
"	move.l	sp,_to_code_sp\n"
"	move.l	8(a6),a2\n"
"	tst.l	(a2)\n"
"	beq.s	1f\n"
"	move.l	4.w,a6\n"                       /* the SUB calls Permit() */
"	jsr	-132(a6)\n"
"1:	move.l	8(a2),a0\n"
"	move.l	12(a2),d0\n"
"	tst.l	(a2)\n"
"	beq.s	2f\n"
"	lea	-8(sp),a1\n"
"	sub.l	d0,a1\n"
"	bra.s	4f\n"
"2:	sub.l	d0,sp\n"
"	move.l	sp,a1\n"
"	bra.s	4f\n"
"3:	move.w	(a0)+,(a1)+\n"
"4:	subq.l	#2,d0\n"
"	bpl.s	3b\n"
"	move.l	16(a2),a4\n"
"	move.l	20(a2),a5\n"
"	move.l	4(a2),a0\n"
"	jsr	(a0)\n"
"	move.l	_to_code_sp,sp\n"
"	move.l	(sp)+,_to_code_sp\n"
"	movem.l	(sp)+,d2-d7/a2-a5\n"
"	move.l	(sp)+,a6\n"
"	move.l	4(sp),a0\n"
"	move.l	d0,24(a0)\n"
"	move.l	d1,28(a0)\n"
"	rts\n"
);

int nat_machine(void *ctx, struct mb5_jump *j)
{
#ifdef __HAVE_68881__
    long fp[6 * 3];                              /* 12 bytes each in this form */
#endif

    (void)ctx;
    switch (j->kind) {
    case MB5_J_BASE:
        j->result[0] = j->bytes == 0 ? (long)DOSBase : j->bytes == 1 ? (long)GfxBase
                     : j->bytes == 2 ? (long)IntuitionBase : (long)Output();
        break;
    case MB5_J_WRITTEN:
        if (SysBase->LibNode.lib_Version >= 37)
            CacheClearU();
        break;
    default:
#ifdef __HAVE_68881__
        __asm volatile ("fmovem.x fp2-fp7,%0" : "=m" (fp));
#endif
        to_machine(j);
#ifdef __HAVE_68881__
        __asm volatile ("fmovem.x %0,fp2-fp7" : : "m" (fp));
#endif
    }
    return 0;
}

void nat_library(void *base, int offset, const long *reg, long *result)
{
    int out = hook_out(base, offset, reg[9]);

    to_library(reg, (long)base + offset, base, result);
    hook_in(out);
}

/* The code may just have been written by the program. */
void nat_code(long address, const long *arg, int count)
{
    if (SysBase->LibNode.lib_Version >= 37)
        CacheClearU();
    to_code(address, arg, count);
}
