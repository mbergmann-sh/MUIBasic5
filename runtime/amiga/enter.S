/*
 * MUIBasic5 - way into compiled code and back; offsets in mb5_native.h.
 *
 * Registers in compiled code: a5 struct mb5_vm, a4 do_step, a3 do_jump, a2 the
 * variables, a6 the byte that tells about Ctrl-C. Compiled code may use all
 * others: the C code keeps d2-d7/a2-a6, and mb5_enter() saves them.
 */
	.text
	.even
	.globl	_mb5_enter
_mb5_enter:				/* (struct mb5_vm *, const void *place) */
	movem.l	d2-d7/a2-a6,-(sp)
	move.l	48(sp),a5
	move.l	52(sp),a0
	move.l	sp,36(a5)
	lea	do_step(pc),a4
	lea	do_jump(pc),a3
	move.l	20(a5),a2
	move.l	32(a5),a6
	jmp	(a0)

/* The routines of mb5_calls.def, 6 bytes for each, in front of do_step.
 * They have to be in other files: then the assembler makes no shorter jumps. */
#define CALL(name, routine) jmp routine ;
#include "mb5_calls.def"
#undef CALL

/* The operation d0 that goes on behind itself. */
do_step:
	move.l	d0,(a5)
	move.l	a5,-(sp)
	jsr	_mb5_vm_step
	addq.l	#4,sp
	tst.l	8(a5)
	bne.s	leave
	tst.l	12(a5)
	bpl.s	leave
	rts

/* The operation d0 that may go on somewhere else. Jump here. */
do_jump:
	move.l	d0,(a5)
	move.l	a5,-(sp)
	jsr	_mb5_vm_step
	addq.l	#4,sp
	tst.l	8(a5)
	bne.s	leave
	tst.l	12(a5)
	bpl.s	leave
	move.l	(a5),d0
	lsl.l	#2,d0
	move.l	24(a5),a0
	move.l	0(a0,d0.l),d0
	lsr.l	#8,d0
	move.l	28(a5),a0
	add.l	d0,a0
	jmp	(a0)

leave:
	move.l	36(a5),sp
	movem.l	(sp)+,d2-d7/a2-a6
	rts
