REM #using calls.o
REM #using inc.o
' ASSEM, EXTERNAL and the names machine code knows; see tests/run/machine.py
EXTERNAL SHORTINT word
EXTERNAL LONGINT total
EXTERNAL STRING text
EXTERNAL LONGINT limit
DECLARE FUNCTION Less%(a%,b%) EXTERNAL
DECLARE FUNCTION LONGINT digits(a&,b%,c&) EXTERNAL
DECLARE FUNCTION half!(x!) EXTERNAL
DECLARE FUNCTION STRING greet(a$) EXTERNAL
EXTERNAL FUNCTION LONGINT pick, _in_c
EXTERNAL FUNCTION inc_total, spoil
DECLARE SUB LONGINT join(LONGINT a, SHORTINT b) EXTERNAL
COMMON LONGINT Tally
GLOBAL SHORTINT gi
GLOBAL STRING gs$
GLOBAL SINGLE gf
GLOBAL LONGINT row(4)
LONGINT a, i
SHORTINT b
SINGLE x
STRING s$
DIM SHORTINT vals(3)
OPEN "O",#1,"machine.out"
PRINT #1,"functions";Less%(10,3);digits(100000,-7,5);half!(3);pick(@a)
PRINT #1,greet("Hello");" ";text;word;total;limit
text="new" : word=word-1 : total=5
inc_total
inc_total
PRINT #1,text;word;total;Tally;join(100,1);join(-5,-3)
a=21 : i=pick(@a) : PRINT #1,a;i
FOR i=1 TO 3 : spoil : NEXT : PRINT #1,i;a
FOR i=1 TO 5 : PRINT #1,_in_c(i,"BASIC"); : NEXT : PRINT #1,limit
' variables in the frame: a at -4, i at -8, b at -10, x at -14, s$ at -18, vals at -22
a=5 : b=-3 : x=1.5 : s$="text" : vals(1)=11 : vals(2)=22
ASSEM
	move.l	-4(a4),d0	; a
	move.w	-10(a4),d1	* b
	ext.l	d1
	sub.l	d1,d0
	move.l	d0,-4(a4)	; 8
	neg.w	-10(a4)		; 3
	add.l	#$800000,-14(a4) ; twice
	move.l	-18(a4),a0
	move.b	#'T',(a0)
	move.l	-22(a4),a0
	move.w	2(a0),d0
	add.w	4(a0),d0
	move.w	d0,6(a0)
	moveq	#0,d2
	move.l	d2,a5
	move.l	d2,a6
END ASSEM
PRINT #1,a;b;x;s$;vals(3)
gi=7 : gs$="abc" : gf=2.5 : row(2)=40000 : ++gi : big=1
FOR gi=1 TO 4
  ASSEM
	tst.w	_gi
	beq.s	skip
	add.w	#1,_gi		; the loop counts with it
skip:
  END ASSEM
  PRINT #1,gi;
NEXT
PRINT #1,gi
ASSEM
	move.l	_gs,a0
	addq.l	#1,a0
	lea	more(pc),a1
	jsr	_strcpy
	add.l	#$800000,_gf
	move.l	_row,a0
	addq.l	#1,8(a0)
	move.l	_DOSBase,a6
	cmp.w	#33,20(a6)
	bcs.s	old
	move.w	#1,_gi
old:	bra.s	over
more:	dc.b	"xyz",0
	even
over:
END ASSEM
PRINT #1,gs$;LEN(gs$);gf;row(2);gi
add_up(1000,x)
PRINT #1,a;x
SWAP gs$,s$ : PRINT #1,gs$;s$
CLOSE #1

SUB add_up(LONGINT n, SINGLE y)
  SHARED a
  LONGINT own
  own=4
  ASSEM
	move.l	-4(a5),d0	; n
	move.l	-12(a5),a0	; a of the program
	add.l	d0,(a0)
	move.l	d0,-16(a5)	; own
	move.l	#60000,-(sp)
	move.l	#3,-(sp)
	jsr	lmulu
	addq.l	#8,sp
	add.l	d0,-16(a5)
  END ASSEM
  PRINT #1,n;y;own
END SUB
