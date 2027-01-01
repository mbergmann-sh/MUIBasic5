SAVE "forms.tok":SAVE "forms.asc",A:SYSTEM
x=1+2-3*4/5\6^7
x=(a=b)+(a<b)+(a>b)+(a<=b)+(a>=b)+(a<>b)
x=(a=<b)+(a=>b)+(a><b)
x=a AND b OR c XOR d EQV e IMP f MOD g
x=NOT a
? "short";TAB(3);SPC(4);
PRINT USING "##.#";x
PRINT #1,USING "##.#";x
IF a THEN b=1 ELSE b=2
IF a THEN
  b=1
ELSEIF c THEN
  b=2
ELSE
  b=3
END IF
IF a THEN 100
IF a GOTO 100
GO TO 100
GO SUB 100
ON x GOTO 100,here,200
ON x GOSUB here
ON ERROR GOTO 0
ON BREAK GOSUB here
ON TIMER(5) GOSUB here
ON MENU GOSUB here
ON MOUSE GOSUB here
ON COLLISION GOSUB here
RESUME NEXT
RESUME here
RESTORE here
DATA 1,2,three,"four",&HFF, x y
DATA  GOTO:PRINT 1
REM GOTO PRINT
PRINT 1 ' GOTO PRINT
PRINT 1:REM rest
PRINT 1 'no colon before
here: PRINT 2
100 PRINT 3
200
65529 PRINT 4
DEF FNa(x)=x*2
y=FNa(3)
DEFINT a-z
DIM SHARED q(10),r$(2,3)
LINE INPUT "text";a$
LINE INPUT #1,a$
LINE (1,2)-(3,4),1,bf
LINE -STEP(3,4)
OPEN "f" FOR INPUT AS #1 LEN=10
OPEN "f" FOR APPEND AS 1
OPEN "R",#1,"f",10
NAME "a" AS "b"
FIELD #1,10 AS a$
MID$(a$,1,2)="x"
CALL here(1,2)
here 1,2
long.name=1
OPTION BASE 1
LIBRARY "x.library"
POKE 1,2:POKEW 1,2:POKEL 1,2
x=SADD("a")+VARPTR(x)
x=12345.678:x=.5:x=1E-10:x=123456789:x=1234567890123:x=0.1#:x=3!:x=4%:x=5&
x=&HFFFF:x=&O177777:x=-32768:x=65535:x=1.0:x=007
MENU ON:MENU OFF:MENU STOP:MENU RESET
OBJECT.X 1,2:OBJECT.ON:x=OBJECT.VX(1)
WHILE a:WEND
FOR i=1 TO 10 STEP 2:NEXT i
          PRINT "ten blanks"
	PRINT "tab"
PRINT   "three"   ;   1
print"lower":goto here

x=1

REM umlaut הצü ©
PRINT "הצü"
