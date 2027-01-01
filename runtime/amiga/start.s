| MUIBasic5 - first code of a compiled program: looks at the processor before
| anything runs that may not work on it. 68000 code only.

	.text
	.even
	.globl	_mb5_first
_mb5_first:
	movem.l	d0/a0,-(sp)
	bsr	_mb5_wrong_cpu
	tst.l	d0
	bne.s	wrong
	movem.l	(sp)+,d0/a0
	jmp	_start			| of the C library
wrong:
	addq.l	#8,sp
	moveq	#20,d0
	rts
