/*
 * MUIBasic5 - DOUBLE without FPU: + - * / and comparisons for usual numbers.
 * Everything else goes to soft.c, which says why this is here. Names and way
 * of calling are those of the compiler: arguments on the stack, result in
 * d0/d1, d2-d7/a2-a6 are kept.
 *
 * Inside, a number is 53 bits in two registers, the first one at bit 20 of the
 * upper half. d6 has 32 bits more behind them, d4 the exponent, a1 the sign.
 */
	.text
	.even
	.globl	___adddf3, ___subdf3, ___muldf3, ___divdf3
	.globl	___cmpdf2, ___eqdf2, ___nedf2, ___ltdf2, ___ledf2, ___gtdf2
	.globl	___gedf2

/* Rounds, halves to the even number, and puts the parts together. Jumps to
   slow if the exponent is at the ends of its range. */
	.macro	ROUND slow
	add.l	d6,d6
	bcc.s	3f
	bne.s	2f
	btst	#0,d1
	beq.s	3f
2:	addq.l	#1,d1
	bcc.s	3f
	addq.l	#1,d0
3:	subq.w	#1,d4			/* the first bit adds 1 */
	cmp.w	#2045,d4
	bcc	\slow
	lsl.w	#4,d4
	swap	d4
	clr.w	d4
	add.l	d4,d0
	move.l	a1,d4
	and.l	#0x80000000,d4
	or.l	d4,d0
	.endm

	.macro	EXPONENT reg		/* from twice the upper half */
	clr.w	\reg
	swap	\reg
	lsr.w	#5,\reg
	.endm

	.macro	MANTISSA reg
	and.l	#0x000FFFFF,\reg
	bset	#20,\reg
	.endm

/* ------------------------------------------------------------- + and - --- */

___subdf3:
	move.l	#0x80000000,a0
	bra.s	1f
___adddf3:
	sub.l	a0,a0
1:	movem.l	d2-d7,-(sp)
	movem.l	28(sp),d0-d3
	move.l	a0,d4
	eor.l	d4,d2
	move.l	d0,d4
	add.l	d4,d4
	move.l	d2,d5
	add.l	d5,d5
	cmp.l	d5,d4			/* the larger one to d0/d1 */
	bhi.s	2f
	bcs.s	1f
	cmp.l	d3,d1
	bcc.s	2f
1:	exg	d0,d2
	exg	d1,d3
	exg	d4,d5
2:	cmp.l	#0xFFE00000,d4
	bcc	add_slow
	cmp.l	#0x00200000,d5
	bcs	add_little
	move.l	d0,a1
	eor.l	d2,d0
	EXPONENT d4
	EXPONENT d5
	sub.w	d4,d5
	neg.w	d5
	tst.l	d0
	bpl.s	1f
	bset	#31,d4			/* subtract; the exponent is a word */
1:	MANTISSA d2
	moveq	#0,d6
	cmp.w	#32,d5
	bcs.s	3f
	cmp.w	#55,d5
	bcc	add_done
	move.l	d3,d6
	move.l	d2,d3
	moveq	#0,d2
	sub.w	#32,d5
	beq.s	5f
	moveq	#32,d7
	sub.w	d5,d7
	move.l	d6,d0
	lsr.l	d5,d6
	lsl.l	d7,d0
	beq.s	2f
	bset	#0,d6
2:	move.l	d3,d0
	lsl.l	d7,d0
	or.l	d0,d6
	lsr.l	d5,d3
	bra.s	5f
3:	tst.w	d5
	beq.s	5f
	moveq	#32,d7
	sub.w	d5,d7
	move.l	d3,d6
	lsl.l	d7,d6
	lsr.l	d5,d3
	move.l	d2,d0
	lsl.l	d7,d0
	or.l	d0,d3
	lsr.l	d5,d2
5:	move.l	a1,d0
	MANTISSA d0
	tst.l	d4
	bmi.s	subtract
	add.l	d3,d1
	addx.l	d2,d0
	btst	#21,d0
	beq.s	add_round
	lsr.l	#1,d0
	roxr.l	#1,d1
	roxr.l	#1,d6
	bcc.s	6f
	bset	#0,d6
6:	addq.w	#1,d4
add_round:
	ROUND	add_slow
	movem.l	(sp)+,d2-d7
	rts

subtract:
	neg.l	d6
	subx.l	d3,d1
	subx.l	d2,d0
	btst	#20,d0
	bne.s	add_round
	move.l	d0,d7
	or.l	d1,d7
	or.l	d6,d7
	beq.s	8f
1:	tst.l	d0
	bne.s	2f
	swap	d1			/* by 16 bits */
	move.w	d1,d0
	swap	d6
	move.w	d6,d1
	clr.w	d6
	sub.w	#16,d4
	bra.s	1b
2:	add.l	d6,d6
	addx.l	d1,d1
	addx.l	d0,d0
	subq.w	#1,d4
	btst	#20,d0
	beq.s	2b
	bra	add_round
8:	moveq	#0,d0
	moveq	#0,d1
	movem.l	(sp)+,d2-d7
	rts

add_little:				/* the smaller one: 0? */
	or.l	d3,d5
	bne.s	add_slow
	cmp.l	#0x00200000,d4
	bcs.s	add_slow
	movem.l	(sp)+,d2-d7
	rts
add_done:				/* the smaller one is too small */
	move.l	a1,d0
	movem.l	(sp)+,d2-d7
	rts
add_slow:
	movem.l	28(sp),d0-d3
	move.l	a0,d4
	eor.l	d4,d2
	movem.l	d0-d3,-(sp)
	jsr	_mb5_soft_add
	lea	16(sp),sp
	movem.l	(sp)+,d2-d7
	rts

/* ------------------------------------------------------------------- * --- */

/* d2/d3 = d0 * d1; changes d4 and d5, on the 68000 */
	.macro	TIMES
#ifdef __mc68020__
	move.l	d0,d3
	mulu.l	d1,d2:d3
#else
	move.l	d0,d4
	swap	d4
	move.l	d1,d5
	swap	d5
	move.w	d1,d3
	mulu	d0,d3
	move.w	d4,d2
	mulu	d5,d2
	mulu	d1,d4
	mulu	d0,d5
	add.l	d4,d5
	bcc.s	1f
	add.l	#0x10000,d2
1:	move.l	d5,d4
	clr.w	d4
	swap	d4
	swap	d5
	clr.w	d5
	add.l	d5,d3
	addx.l	d4,d2
#endif
	.endm

___muldf3:
	movem.l	d2-d7/a2-a5,-(sp)
	movem.l	44(sp),d0-d3
	move.l	d0,d4
	add.l	d4,d4
	move.l	d4,d6
	sub.l	#0x00200000,d6
	cmp.l	#0xFFC00000,d6
	bcc	mul_slow
	move.l	d2,d5
	add.l	d5,d5
	move.l	d5,d6
	sub.l	#0x00200000,d6
	cmp.l	#0xFFC00000,d6
	bcc	mul_slow
	move.l	d0,d6
	eor.l	d2,d6
	move.l	d6,a1
	EXPONENT d4
	EXPONENT d5
	add.w	d5,d4
	sub.w	#1022,d4
	move.w	d4,-(sp)
	MANTISSA d2
	move.l	d2,a2
	move.l	d3,a3
	moveq	#11,d7			/* the first number: first bit to 63 */
	lsl.l	d7,d0
	bset	#31,d0
	move.l	d1,d6
	clr.w	d6
	swap	d6
	lsr.w	#5,d6
	or.l	d6,d0
	lsl.l	d7,d1
	move.l	d0,a0
	move.l	d1,d0			/* low * low */
	move.l	d0,a4
	move.l	a3,d1
	TIMES
	move.l	d2,d6
	exg	d3,a4			/* what is lost; low half */
	move.l	d3,a5
	move.l	a0,d0			/* high * high */
	move.l	a2,d1
	TIMES
	move.l	d3,d7
	exg	d2,a5			/* d2: low half */
	move.l	d2,d0			/* low * high */
	move.l	a2,d1
	TIMES
	add.l	d3,d6
	addx.l	d2,d7
	bcc.s	1f
	addq.l	#1,a5
1:	move.l	a0,d0			/* high * low */
	move.l	a3,d1
	TIMES
	add.l	d3,d6
	addx.l	d2,d7
	bcc.s	1f
	addq.l	#1,a5
1:	move.l	a4,d2
	beq.s	1f
	bset	#0,d6
1:	move.l	a5,d0
	move.l	d7,d1
	move.w	(sp)+,d4
	btst	#20,d0
	bne.s	1f
	subq.w	#1,d4
	add.l	d6,d6
	addx.l	d1,d1
	addx.l	d0,d0
1:	ROUND	mul_slow
	movem.l	(sp)+,d2-d7/a2-a5
	rts
mul_slow:
	movem.l	(sp)+,d2-d7/a2-a5
	jmp	_mb5_soft_mul

/* ------------------------------------------------------------------- / --- */

/* One bit more: X is set if it is 0. d0/d1 rest, d2/d3 divisor. */
	.macro	BIT
	add.l	d1,d1
	addx.l	d0,d0
	sub.l	d3,d1
	subx.l	d2,d0
	bcc.s	1f
	add.l	d3,d1
	addx.l	d2,d0
1:
	.endm

___divdf3:
	movem.l	d2-d7,-(sp)
	movem.l	28(sp),d0-d3
	move.l	d0,d4
	add.l	d4,d4
	move.l	d4,d6
	sub.l	#0x00200000,d6
	cmp.l	#0xFFC00000,d6
	bcc	div_slow
	move.l	d2,d5
	add.l	d5,d5
	move.l	d5,d6
	sub.l	#0x00200000,d6
	cmp.l	#0xFFC00000,d6
	bcc	div_slow
	move.l	d0,d6
	eor.l	d2,d6
	move.l	d6,a1
	EXPONENT d4
	EXPONENT d5
	sub.w	d5,d4
	add.w	#1023,d4
	move.w	d4,a0
	MANTISSA d0
	MANTISSA d2
	sub.l	d3,d1			/* the first bit is always 1 */
	subx.l	d2,d0
	bcc.s	2f
	subq.w	#1,a0
	add.l	d3,d1			/* 2a - b */
	addx.l	d2,d0
	add.l	d1,d1
	addx.l	d0,d0
	sub.l	d3,d1
	subx.l	d2,d0
2:	moveq	#0,d4
	moveq	#19,d6
3:	BIT
	addx.l	d4,d4
	dbra	d6,3b
	moveq	#31,d6
4:	BIT
	addx.l	d5,d5
	dbra	d6,4b
	moveq	#0,d6
	BIT
	subx.l	d6,d6			/* -1 if the bit is 0; X stays */
	not.l	d6
	and.l	#0x80000000,d6
	or.l	d0,d1
	beq.s	5f
	bset	#0,d6
5:	move.l	d4,d0
	not.l	d0
	MANTISSA d0
	move.l	d5,d1
	not.l	d1
	move.w	a0,d4
	ROUND	div_slow
	movem.l	(sp)+,d2-d7
	rts
div_slow:
	movem.l	(sp)+,d2-d7
	jmp	_mb5_soft_div

/* -------------------------------------------------------- comparisons --- */

___cmpdf2:
___eqdf2:
___nedf2:
___ltdf2:
___ledf2:
	move.w	#1,a1			/* for NaN */
	bra.s	compare
___gtdf2:
___gedf2:
	move.w	#-1,a1
compare:
	move.l	12(sp),d1
	move.l	d1,d0
	add.l	d0,d0
	cmp.l	#0xFFE00000,d0
	bcc.s	cmp_slow
	move.l	4(sp),d0
	move.l	d0,a0
	add.l	d0,d0
	cmp.l	#0xFFE00000,d0
	bcc.s	cmp_slow
	move.l	a0,d0
	bmi.s	2f
	tst.l	d1
	bmi.s	3f
	cmp.l	d1,d0			/* neither is negative */
	bne.s	1f
	move.l	8(sp),d0
	cmp.l	16(sp),d0
	beq.s	equal
1:	bcs.s	less
greater:
	moveq	#1,d0
	rts
2:	tst.l	d1
	bpl.s	4f
	cmp.l	d1,d0			/* both */
	bne.s	1f
	move.l	8(sp),d0
	cmp.l	16(sp),d0
	beq.s	equal
1:	bcs.s	greater
less:
	moveq	#-1,d0
	rts
3:	add.l	d1,d1			/* the second one; -0 is a special case */
	bne.s	greater
	bra.s	cmp_slow
4:	add.l	d0,d0
	bne.s	less
cmp_slow:
	move.l	a1,-(sp)
	movem.l	8(sp),d0/d1/a0/a1
	movem.l	d0/d1/a0/a1,-(sp)
	jsr	_mb5_soft_cmp
	lea	20(sp),sp
	rts
equal:
	moveq	#0,d0
	rts
