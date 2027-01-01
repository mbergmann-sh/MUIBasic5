| MUIBasic5 - way into compiled code and back; offsets in mb5_native.h.
|
| Registers in compiled code: a5 struct mb5_vm, a4 do_step, a3 do_jump.
| d0/d1/a0/a1 are free, compiled code may use all others, too: the C code
| keeps them, and mb5_enter() saves them.

	.text
	.even
	.globl	_mb5_enter
_mb5_enter:				| (struct mb5_vm *, const void *place)
	movem.l	d2-d7/a2-a6,-(sp)
	move.l	48(sp),a5
	move.l	52(sp),a0
	move.l	sp,36(a5)
	lea	do_step(pc),a4
	lea	do_jump(pc),a3
	jmp	(a0)

| The operation d0 that goes on behind itself.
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

| The operation d0 that may go on somewhere else. Jump here.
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
