REM Words the other programs leave out; the compiled program has to do the same
OPEN "rest.out" FOR OUTPUT AS #1
DEF FNdouble(x)=x*2
DEF FNjoin$(a$,b$)=a$+"-"+b$
LET a%=3:LET a$="let"
PRINT #1,a%;a$;FNdouble(a%);FNjoin$(a$,"x")
FOR i%=1 TO 4
IF i%=1 THEN
PRINT #1,"one";
ELSEIF i%=2 THEN
PRINT #1,"two";
ELSEIF i%=3 THEN
PRINT #1,"three";
ELSE
PRINT #1,"more"
END IF
NEXT
PRINT #1,LPOS(0)
BEEP
COLOR 2,1
PRINT "coloured"
COLOR 1,0
CLOSE #1
STOP
PRINT "not here"
