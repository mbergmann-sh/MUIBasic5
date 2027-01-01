/*
 * MUIBasic5 - SINGLE and DOUBLE for compiled code, with and without FPU.
 *
 * SINGLE: d0, the second operand in d1. DOUBLE: d0/d1, the second operand in
 * a0/a1. The result is in d0 or d0/d1; only d0, d1, a0 and a1 are changed.
 * Carry set: the result is too large or too small, or there is an error. Then
 * the compiled code starts again with the general operations, which know what
 * to do. So these routines need not care for infinity and the like.
 *
 * There is no -0: a result of zero is always +0, as in the interpreter.
 *
 * The comparisons set the condition codes as for whole numbers with a sign.
 */
	.text
	.even
	.globl	_mb5_s_add, _mb5_s_sub, _mb5_s_mul, _mb5_s_div, _mb5_s_cmp
	.globl	_mb5_s_loop, _mb5_s_int, _mb5_s_fix
	.globl	_mb5_d_add, _mb5_d_sub, _mb5_d_mul, _mb5_d_div, _mb5_d_cmp
	.globl	_mb5_d_loop, _mb5_l_to_s, _mb5_l_to_d, _mb5_s_to_l, _mb5_s_to_d
	.globl	_mb5_d_to_l, _mb5_d_to_s, _mb5_math, _mb5_power
	.globl	_mb5_random, _mb5_not_random

/* ---------------------------------------------- with and without FPU --- */

/* End of a loop if "greater": d0 (/d1) the variable, d1 (a0/a1) the limit,
   d2 the step or its upper half */
_mb5_s_loop:
	tst.l	d2
	bpl.s	_mb5_s_cmp
	cmp.l	#0x80000000,d2
	beq.s	_mb5_s_cmp
	exg	d0,d1
_mb5_s_cmp:
	tst.l	d1
	bpl.s	1f
	neg.l	d1
	bchg	#31,d1
1:	tst.l	d0
	bpl.s	2f
	neg.l	d0
	bchg	#31,d0
2:	cmp.l	d1,d0
	rts

_mb5_d_loop:
	tst.l	d2
	bpl.s	_mb5_d_cmp
	cmp.l	#0x80000000,d2
	beq.s	_mb5_d_cmp
	exg	d0,a0
	exg	d1,a1
_mb5_d_cmp:
	movem.l	d2/d3,-(sp)
	move.l	a0,d2
	bpl.s	1f
	move.l	a1,d3			/* to a whole number of 64 bits */
	neg.l	d3
	negx.l	d2
	bchg	#31,d2
	move.l	d3,a1
1:	tst.l	d0
	bpl.s	2f
	neg.l	d1
	negx.l	d0
	bchg	#31,d0
2:	cmp.l	d2,d0
	bne.s	3f
	moveq	#0,d0
	cmp.l	a1,d1
	beq.s	3f
	bhi.s	4f
	moveq	#-1,d0
	bra.s	3f
4:	moveq	#1,d0
3:	movem.l	(sp)+,d2/d3		/* keeps the condition codes */
	rts

/* INT and FIX of a SINGLE */
_mb5_s_fix:
	moveq	#0,d1
	bra.s	1f
_mb5_s_int:
	move.l	d0,d1			/* bit 31: to the smaller number */
1:	movem.l	d2/d3,-(sp)
	move.l	d0,d2
	add.l	d2,d2
	beq.s	8f
	clr.w	d2
	swap	d2
	lsr.w	#8,d2			/* exponent */
	sub.w	#127,d2
	blt.s	5f
	neg.w	d2
	add.w	#23,d2			/* bits behind the point */
	ble.s	8f
	moveq	#-1,d3
	lsl.l	d2,d3
	not.l	d3
	and.l	d0,d3
	beq.s	8f
	sub.l	d3,d0
	tst.l	d1
	bpl.s	9f
	moveq	#1,d3
	lsl.l	d2,d3
	add.l	d3,d0
	bra.s	8f
5:	moveq	#0,d0			/* less than 1 */
	tst.l	d1
	bpl.s	9f
	move.l	#0xBF800000,d0
8:	tst.l	d0
9:	movem.l	(sp)+,d2/d3
	and.b	#0xFE,ccr
	rts

/* a0: keyword, bit 16 for DOUBLE */
_mb5_math:
	movem.l	d0/d1,-(sp)
	move.l	sp,a1
	move.l	a1,-(sp)
	move.l	a0,-(sp)
	jsr	_mb5_vm_math
	addq.l	#8,sp
	neg.l	d0
	movem.l	(sp)+,d0/d1
	rts

_mb5_power:
	movem.l	d0/d1/a0/a1,-(sp)
	move.l	sp,-(sp)
	jsr	_mb5_vm_power
	addq.l	#4,sp
	neg.l	d0
	movem.l	(sp)+,d0/d1
	addq.l	#8,sp
	rts

/* RND; what it was before is kept, in case the code has to start again. */
_mb5_random:
	subq.l	#8,sp
	move.l	sp,-(sp)
	move.l	a5,-(sp)
	jsr	_mb5_vm_random
	addq.l	#8,sp
	movem.l	(sp)+,d0/d1
	rts
_mb5_not_random:
	move.l	a5,-(sp)
	jsr	_mb5_vm_not_random
	addq.l	#4,sp
	rts

/* Is the DOUBLE in d0/d1 a normal number and not next to the smallest one? */
check_double:
	move.l	d0,a0
	add.l	d0,d0
	beq.s	1f
	cmp.l	#0x00400000,d0
	bcs.s	2f
	add.l	#0x00200000,d0
	bra.s	2f
1:	sub.l	a0,a0
	move.l	d1,d0
	neg.l	d0			/* carry unless it is 0 */
2:	exg	d0,a0			/* keeps carry */
	rts

#if MB5_FPU
/* --------------------------------------------------------------- FPU --- */

single:					/* fp0 is the result */
	fmove.s	fp0,d0
	move.l	d0,d1
	add.l	d1,d1
	beq.s	1f
	cmp.l	#0x02000000,d1
	bcs.s	2f
	add.l	#0x01000000,d1
	rts
1:	moveq	#0,d0
2:	rts

_mb5_s_add:
	fmove.s	d0,fp0
	fadd.s	d1,fp0
	bra.s	single
_mb5_s_sub:
	fmove.s	d0,fp0
	fsub.s	d1,fp0
	bra.s	single
_mb5_s_mul:
	fmove.s	d0,fp0
	fmul.s	d1,fp0
	bra.s	single
_mb5_s_div:
	fmove.s	d0,fp0
	add.l	d1,d1
	beq.s	wrong
	roxr.l	#1,d1
	fdiv.s	d1,fp0
	bra.s	single
_mb5_l_to_s:
	fmove.l	d0,fp0
	bra.s	single
_mb5_d_to_s:
	movem.l	d0/d1,-(sp)
	fmove.d	(sp)+,fp0
	bra.s	single
wrong:
	or.b	#1,ccr
	rts

double:
	fmove.d	fp0,-(sp)
	movem.l	(sp)+,d0/d1
	bra	check_double

_mb5_d_add:
	movem.l	d0/d1/a0/a1,-(sp)
	fmove.d	(sp)+,fp0
	fadd.d	(sp)+,fp0
	bra.s	double
_mb5_d_sub:
	movem.l	d0/d1/a0/a1,-(sp)
	fmove.d	(sp)+,fp0
	fsub.d	(sp)+,fp0
	bra.s	double
_mb5_d_mul:
	movem.l	d0/d1/a0/a1,-(sp)
	fmove.d	(sp)+,fp0
	fmul.d	(sp)+,fp0
	bra.s	double
_mb5_d_div:
	movem.l	d0/d1/a0/a1,-(sp)
	fmove.d	(sp)+,fp0
	move.l	a0,d0
	add.l	d0,d0
	beq.s	1f
	fdiv.d	(sp)+,fp0
	bra.s	double
1:	addq.l	#8,sp
	bra.s	wrong
_mb5_l_to_d:
	fmove.l	d0,fp0
	fmove.d	fp0,-(sp)
	movem.l	(sp)+,d0/d1
	rts
_mb5_s_to_d:
	fmove.s	d0,fp0
	fmove.d	fp0,-(sp)
	movem.l	(sp)+,d0/d1
	tst.l	d0
	rts
_mb5_s_to_l:
	move.l	d0,d1
	add.l	d1,d1
	add.l	#0x62000000,d1		/* 2^31 and more */
	bcs.s	1f
	fmove.s	d0,fp0
	fmove.l	fp0,d0
	tst.l	d0
1:	rts
_mb5_d_to_l:
	move.l	d0,a0
	add.l	d0,d0
	add.l	#0x7C600000,d0		/* 2^30 and more */
	bcs.s	1f
	move.l	d1,-(sp)
	move.l	a0,-(sp)
	fmove.d	(sp)+,fp0
	fmove.l	fp0,d0
	tst.l	d0
1:	rts

#else
/* -------------------------------------------------------- SINGLE, own --- */

/* The routines meet at "round": d2 has the number with its first bit at 30
   and the last bit set if anything is lost, d4 the exponent, d0 the sign. */

s_slow:
	movem.l	(sp)+,d2-d7
	or.b	#1,ccr
	rts
s_good:
	movem.l	(sp)+,d2-d7
	and.b	#0xFE,ccr
	rts

_mb5_s_sub:
	bchg	#31,d1
_mb5_s_add:
	movem.l	d2-d7,-(sp)
	move.l	d0,d2
	add.l	d2,d2
	move.l	d1,d3
	add.l	d3,d3
	cmp.l	d3,d2
	bcc.s	1f
	exg	d0,d1
	exg	d2,d3
1:	cmp.l	#0xFF000000,d2
	bcc.s	s_slow
	tst.l	d3
	beq	nothing_to_add
	cmp.l	#0x01000000,d3
	bcs.s	s_slow
	eor.l	d0,d1			/* bit 31: subtract */
	move.l	d2,d4
	clr.w	d4
	swap	d4
	lsr.w	#8,d4
	move.l	d3,d5
	clr.w	d5
	swap	d5
	lsr.w	#8,d5
	sub.w	d4,d5
	neg.w	d5
	cmp.w	#26,d5
	bcc.s	s_good
	lsl.l	#8,d2
	lsr.l	#2,d2
	bset	#30,d2
	lsl.l	#8,d3
	lsr.l	#2,d3
	bset	#30,d3
	tst.w	d5
	beq.s	2f
	move.l	d3,d6
	lsr.l	d5,d3
	neg.w	d5
	add.w	#32,d5
	lsl.l	d5,d6
	beq.s	2f
	bset	#0,d3
2:	tst.l	d1
	bmi.s	3f
	add.l	d3,d2
	bpl.s	round
	lsr.l	#1,d2
	bcc.s	4f
	bset	#0,d2
4:	addq.w	#1,d4
	bra.s	round
3:	sub.l	d3,d2
	bne.s	normal
	moveq	#0,d0
	bra	s_good
normal:					/* first bit to 30 */
	add.l	d2,d2
	dbmi	d4,normal
	lsr.l	#1,d2
round:
	moveq	#0x40,d3
	add.l	d3,d2
	move.w	d2,d3
	and.w	#0x7F,d3
	bne.s	1f
	bclr	#7,d2			/* halves to the even one */
1:	tst.l	d2
	bpl.s	2f
	lsr.l	#1,d2
	addq.w	#1,d4
2:	cmp.w	#2,d4
	blt	s_slow
	cmp.w	#255,d4
	bge	s_slow
	lsr.l	#7,d2
	subq.w	#1,d4
	lsl.w	#7,d4
	swap	d4
	clr.w	d4
	add.l	d4,d2
	and.l	#0x80000000,d0
	or.l	d2,d0
	movem.l	(sp)+,d2-d7
	rts

nothing_to_add:
	tst.l	d2
	beq.s	1f
	cmp.l	#0x01000000,d2
	bcs	s_slow
	bra	s_good
1:	moveq	#0,d0
	bra	s_good

_mb5_s_mul:
	movem.l	d2-d7,-(sp)
	bsr	exponents
	bcs	s_slow
	beq	s_zero
	add.w	d5,d4
	sub.w	#127,d4
	lsr.l	#1,d2			/* 15 and 16 bits */
	lsr.l	#1,d3
	move.l	d2,d5
	swap	d5
	move.l	d3,d6
	swap	d6
	move.w	d2,d1
	mulu	d3,d1			/* low * low */
	mulu	d5,d3			/* high * low */
	mulu	d6,d2
	mulu	d5,d6			/* high * high */
	add.l	d3,d2
	moveq	#0,d3
	move.w	d1,d3			/* what gets lost */
	clr.w	d1
	swap	d1
	add.l	d1,d2
	or.w	d2,d3
	clr.w	d2
	swap	d2
	add.l	d6,d2
	tst.w	d3
	beq.s	1f
	bset	#0,d2
1:	add.l	d2,d2
	addq.w	#1,d4
	btst	#30,d2
	bne	round
	add.l	d2,d2
	subq.w	#1,d4
	bra	round

_mb5_s_div:
	movem.l	d2-d7,-(sp)
	tst.l	d1
	bsr	exponents
	bcs	s_slow
	bne.s	1f
	add.l	d1,d1			/* 0 / x, or x / 0 */
	beq	s_slow
	bra	s_zero
1:	sub.w	d5,d4
	add.w	#127,d4
	lsr.l	#1,d2
	bsr.s	digit
	move.w	d5,d1
	swap	d1
	bsr.s	digit
	move.w	d5,d1
	exg	d1,d2
	tst.l	d1
	beq.s	2f
	bset	#0,d2
2:	tst.l	d2
	bmi.s	3f
	subq.w	#1,d4
	bra	round
3:	lsr.l	#1,d2
	bcc	round
	bset	#0,d2
	bra	round

/* d5 = d2 * 65536 / d3, d2 = rest. d2 < d3, d3 has its first bit at 31. */
digit:
	move.l	d3,d6
	swap	d6
	move.l	d2,d5
	divu	d6,d5
	bvs.s	3f
	move.w	d5,d7
	mulu	d3,d7
	move.l	d5,d2
	clr.w	d2
1:	sub.l	d7,d2
	bcc.s	4f
2:	subq.w	#1,d5
	add.l	d3,d2
	bcc.s	2b
4:	rts
3:	moveq	#0,d5
	move.w	d2,d5
	moveq	#0,d7
	move.w	d6,d7
	add.l	d7,d5
	move.l	d5,d2
	swap	d2
	clr.w	d2
	move.w	d3,d7
	mulu	#0xFFFF,d7
	swap	d5
	tst.w	d5
	beq.s	5f
	sub.l	d7,d2			/* more than 16 bits: it fits */
	move.w	#0xFFFF,d5
	rts
5:	move.w	#0xFFFF,d5
	bra.s	1b

/* d4 and d5: exponents of d0 and d1; d2 and d3: the numbers, first bit at 31;
   bit 31 of d0: sign of the result. Carry: no normal number. Zero: one of them
   is 0. d1 is kept. */
exponents:
	move.l	d0,d2
	add.l	d2,d2
	move.l	d1,d3
	add.l	d3,d3
	cmp.l	#0xFF000000,d2
	bcc.s	8f
	cmp.l	#0xFF000000,d3
	bcc.s	8f
	eor.l	d1,d0
	tst.l	d2
	beq.s	9f
	cmp.l	#0x01000000,d2
	bcs.s	9f
	tst.l	d3
	beq.s	9f
	cmp.l	#0x01000000,d3
	bcs.s	9f
	moveq	#0,d4
	rol.l	#8,d2
	move.b	d2,d4
	moveq	#0,d5
	rol.l	#8,d3
	move.b	d3,d5
	clr.b	d2
	clr.b	d3
	lsr.l	#1,d2
	lsr.l	#1,d3
	bset	#31,d2
	bset	#31,d3			/* Z: bit was 0 before */
	moveq	#1,d6			/* neither zero nor carry */
9:	rts
8:	or.b	#1,ccr
	rts

s_zero:
	moveq	#0,d0
	bra	s_good

/* ------------------------------------------------- conversions, own --- */

_mb5_l_to_s:
	movem.l	d2-d7,-(sp)
	move.l	d0,d2
	beq	s_good
	bpl.s	1f
	neg.l	d2
1:	move.w	#157,d4
	swap	d4
	clr.w	d4
	swap	d4
	tst.l	d2
	bpl.s	2f
	lsr.l	#1,d2			/* only -2147483648 */
	addq.w	#1,d4
	bra	round
2:	cmp.l	#0x7FFF,d2
	bhi	normal
	swap	d2			/* d2 had 15 bits */
	sub.w	#16,d4
	bra	normal

_mb5_d_to_s:
	movem.l	d2-d7,-(sp)
	move.l	d0,d2
	add.l	d2,d2
	bne.s	1f
	moveq	#0,d0
	tst.l	d1
	beq	s_good
	bra	s_slow
1:	moveq	#0,d4
	move.l	d2,d4
	clr.w	d4
	swap	d4
	lsr.w	#5,d4
	sub.w	#1023-127,d4
	cmp.w	#1,d4
	blt	s_slow
	cmp.w	#255,d4
	bge	s_slow
	move.l	d0,d2			/* 20 bits here, 32 in d1 */
	and.l	#0x000FFFFF,d2
	bset	#20,d2
	moveq	#10,d5
	lsl.l	d5,d2
	move.l	d1,d3
	moveq	#22,d5
	lsr.l	d5,d3
	or.w	d3,d2
	lsl.l	#8,d1
	lsl.l	#2,d1
	beq	round
	bset	#0,d2
	bra	round

_mb5_s_to_d:
	move.l	d0,d1
	add.l	d1,d1
	beq.s	1f
	cmp.l	#0x01000000,d1
	bcs.s	2f
	moveq	#29,d1
	move.l	d2,-(sp)
	move.l	d0,d2
	lsl.l	d1,d2
	exg	d2,d1			/* d1 is the low half now */
	asr.l	#3,d0
	and.l	#0x8FFFFFFF,d0
	add.l	#0x38000000,d0
	move.l	(sp)+,d2
	and.b	#0xFE,ccr
	rts
1:	moveq	#0,d1
2:	rts

_mb5_l_to_d:
	moveq	#0,d1
	tst.l	d0
	beq.s	9f
	movem.l	d2-d4,-(sp)
	move.l	d0,d3
	bpl.s	1f
	neg.l	d0
1:	move.w	#1023+31,d2
	cmp.l	#0xFFFF,d0
	bhi.s	2f
	swap	d0
	sub.w	#16,d2
2:	tst.l	d0
	bmi.s	4f
3:	subq.w	#1,d2
	add.l	d0,d0
	bpl.s	3b
4:	move.l	d0,d1			/* first bit at 31 */
	moveq	#21,d4
	lsl.l	d4,d1
	moveq	#11,d4
	lsr.l	d4,d0
	bclr	#20,d0
	lsl.w	#4,d2
	swap	d2
	clr.w	d2
	or.l	d2,d0
	and.l	#0x80000000,d3
	or.l	d3,d0
	movem.l	(sp)+,d2-d4
9:	rts

_mb5_d_to_l:
	movem.l	d2-d7,-(sp)
	move.l	d0,d2
	add.l	d2,d2
	moveq	#0,d4
	move.l	d2,d4
	clr.w	d4
	swap	d4
	lsr.w	#5,d4
	sub.w	#1023,d4
	move.l	d0,d2			/* first bit to 31 */
	bset	#20,d2
	moveq	#11,d5
	lsl.l	d5,d2
	move.l	d1,d3
	moveq	#21,d5
	lsr.l	d5,d3
	or.w	d3,d2
	moveq	#0,d3
	moveq	#11,d5
	lsl.l	d5,d1
	beq.s	to_whole
	moveq	#1,d3
	bra.s	to_whole

_mb5_s_to_l:
	movem.l	d2-d7,-(sp)
	move.l	d0,d2
	add.l	d2,d2
	moveq	#0,d4
	rol.l	#8,d2
	move.b	d2,d4
	sub.w	#127,d4
	clr.b	d2
	lsr.l	#1,d2
	bset	#31,d2
	moveq	#0,d3
/* d2: number with the first bit at 31, d3: more behind it, d4: exponent, d0:
   sign. Halves go to the even number. */
to_whole:
	cmp.w	#30,d4
	bgt	s_slow
	cmp.w	#-1,d4
	blt.s	3f
	move.l	d2,d5
	moveq	#31,d6
	sub.w	d4,d6
	lsr.l	d6,d5			/* by 32 for -1: 0 */
	addq.w	#1,d4
	lsl.l	d4,d2
	or.l	d3,d2			/* behind the point */
	cmp.l	#0x80000000,d2
	bcs.s	1f
	bhi.s	2f
	btst	#0,d5
	beq.s	1f
2:	addq.l	#1,d5
	bmi	s_slow
1:	tst.l	d0
	bpl.s	4f
	neg.l	d5
4:	move.l	d5,d0
	bra	s_good
3:	moveq	#0,d0
	bra	s_good

/* ------------------------------------ DOUBLE with the C library --- */

_mb5_d_add:
	movem.l	d0/d1/a0/a1,-(sp)
	jsr	___adddf3
	bra.s	double
_mb5_d_sub:
	movem.l	d0/d1/a0/a1,-(sp)
	jsr	___subdf3
	bra.s	double
_mb5_d_mul:
	movem.l	d0/d1/a0/a1,-(sp)
	jsr	___muldf3
	bra.s	double
_mb5_d_div:
	movem.l	d0/d1/a0/a1,-(sp)
	move.l	a0,d0
	add.l	d0,d0
	beq.s	1f
	jsr	___divdf3
double:
	lea	16(sp),sp
	bra	check_double
1:	lea	16(sp),sp
	or.b	#1,ccr
	rts
#endif
