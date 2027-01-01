REM loops, jumps, errors
ON ERROR GOTO fail
OPEN "control.out" FOR OUTPUT AS #1
FOR i=1 TO 3:PRINT #1,i;:NEXT:PRINT #1,"after";i
FOR i=3 TO 1:PRINT #1,i;:NEXT:PRINT #1,"after";i
FOR i=3 TO 1 STEP -1:PRINT #1,i;:NEXT i:PRINT #1,"after";i
FOR i=0 TO 1 STEP .25:PRINT #1,i;:NEXT:PRINT #1,"after";i
FOR i%=1 TO 2.5:PRINT #1,i%;:NEXT:PRINT #1,"after";i%
FOR i%=1 TO 3 STEP .5
n=n+1:IF n>5 THEN GOTO out1
PRINT #1,i%;
NEXT
out1:
PRINT #1,"after";i%
e=3
FOR i=1 TO e:e=1:PRINT #1,i;:NEXT:PRINT #1,"limit"
i=5
FOR i=i TO i+2:PRINT #1,i;:NEXT:PRINT #1,"own"
FOR i=1 TO 2:FOR j=1 TO 2:PRINT #1,i;j;:NEXT j,i:PRINT #1,"two"
FOR i%=32766 TO 32767:PRINT #1,i%;:NEXT
PRINT #1,"end";i%
FOR i=1 TO 3 STEP 0
n=n+1:IF n>10 THEN GOTO out2
NEXT
out2:
PRINT #1,"step 0";i;n
w=0
WHILE w<3:w=w+1:PRINT #1,w;:WEND:PRINT #1,"wend"
WHILE 0:PRINT #1,"never":WEND
IF .1 THEN PRINT #1,"true" ELSE PRINT #1,"false"
IF 0 THEN PRINT #1,"a":PRINT #1,"b" ELSE PRINT #1,"c":PRINT #1,"d"
IF 1 THEN IF 0 THEN PRINT #1,"x" ELSE PRINT #1,"inner"
IF "a" THEN PRINT #1,"text"
FOR i=0 TO 4
ON i GOSUB s1,s2,s3
NEXT
PRINT #1,"gosub"
ON -1 GOTO s1
ON 256 GOTO s1
ON 255 GOTO s1
ON 1.5 GOSUB s1,s2,s3
ON 2.5 GOSUB s1,s2,s3
PRINT #1,"."
RETURN
GOSUB r1
PRINT #1,"not here"
r2:
PRINT #1,"return to label"
ERROR 77
ERROR 0
ERROR 256
ERROR -1
RESUME
RESUME NEXT
GOSUB deep
PRINT #1,"deep"
PRINT #1,"err";ERR;ERL
100 x=1/0
110 PRINT #1,"erl"
x=1/0
PRINT #1,"values";1/0;"behind"
PRINT #1,"fn";
PRINT #1,FNa(3)
DEF FNa(x)=x*2+y
y=1:x=50
PRINT #1,FNa(3);x
DEF FNa(x)=x*3
PRINT #1,FNa(3)
DEF FNb$(a$,n%)=LEFT$(a$,n%)+"!"
PRINT #1,FNb$("hello",2.5)
PRINT #1,FNb$("hello")
PRINT #1,FNb$(1,2)
DEF FNc%(x)=x
PRINT #1,FNc%(2.5)
PRINT #1,FNc%(40000)
DEF FNd(x)=FNa(x)+1
PRINT #1,FNd(2)
DATA 1,2.5,"a,b", plain text ,,-7,&HFF,1E3
DATA 40000,abc,5
READ a%,b,c$,d$,e$,f,g,h
PRINT #1,a%;b;c$;"|";d$;"|";e$;"|";f;g;h
READ a%
PRINT #1,a%
READ a
PRINT #1,a
READ a$
PRINT #1,a$
READ a
PRINT #1,a
READ a
PRINT #1,a
RESTORE
READ a
PRINT #1,a
RESTORE more
READ a,b$
PRINT #1,a;b$
more:
DATA 11,12
DATA 13
READ a,b
PRINT #1,a;b
RESTORE more
READ a$,b$
PRINT #1,a$;b$
ON ERROR GOTO 0
ON ERROR GOTO second
x=1/0
PRINT #1,"last"
CLOSE #1
SYSTEM
s1: PRINT #1,"s1";:RETURN
s2: PRINT #1,"s2";:RETURN
s3: PRINT #1,"s3";:RETURN
r1: RETURN r2
deep:
GOSUB s1
GOSUB s2
RETURN
second:
PRINT #1," second";ERR
RESUME NEXT
fail:
PRINT #1," error";ERR;ERL
RESUME NEXT
