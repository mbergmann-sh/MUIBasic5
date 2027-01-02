' Events that need nobody: the results are 1 if all is well.
' For the interpreter on a PC and compiled programs on the Amiga.
OPEN "events.out" FOR OUTPUT AS #1
DEFINT a-y
ON TIMER(.5) GOSUB tick
TIMER ON:z=TIMER:WHILE TIMER<z+2.3:WEND:TIMER OFF
PRINT #1,"while";-(n>=3 AND n<=5)
n=0:ON TIMER(.3) GOSUB tick:TIMER ON:z=TIMER
loop: IF TIMER<z+1 THEN loop
PRINT #1,"goto";-(n>=2 AND n<=4)
TIMER STOP:n=0:z=TIMER:WHILE TIMER<z+1:WEND:k=n:TIMER ON
FOR i=1 TO 10:NEXT:TIMER OFF
PRINT #1,"stop";k;n
TIMER ON:TIMER STOP:n=0:z=TIMER:WHILE TIMER<z+1:WEND:TIMER OFF:TIMER ON
FOR i=1 TO 10:NEXT:TIMER OFF
PRINT #1,"off";n
n=0:ON TIMER(.3) GOSUB tick:TIMER ON:CALL inside
FOR i=1 TO 10:NEXT:TIMER OFF
PRINT #1,"behind a sub";n
n=0:ON TIMER(.3) GOSUB slow:TIMER ON:z=TIMER
WHILE TIMER<z+2:WEND:TIMER OFF
PRINT #1,"slow";-(n>=3 AND n<=8)
n=0:ON TIMER(.2) GOSUB jump:TIMER ON
there: WHILE n<3:WEND:TIMER OFF
PRINT #1,"return to a label";n
n=0:ON TIMER(.3) GOSUB tick:TIMER ON:ON TIMER(1) GOSUB 0
z=TIMER:WHILE TIMER<z+1:WEND:TIMER OFF
PRINT #1,"gosub 0";n
ON ERROR GOTO fail
ON TIMER(-1) GOSUB tick
ON TIMER(86401!) GOSUB tick
n=0:ON TIMER(.2) GOSUB tick:TIMER ON:ERROR 200
FOR i=1 TO 10:NEXT:TIMER OFF
PRINT #1,"after an error";-(n>0)
CLOSE #1
SYSTEM
tick: n=n+1:RETURN
slow: n=n+1:zz=TIMER:WHILE TIMER<zz+.5:WEND:RETURN
jump: n=n+1:RETURN there
fail: PRINT #1,"error";ERR;n
zz=TIMER:WHILE TIMER<zz+.5:WEND:k=n:RESUME NEXT
SUB inside STATIC
SHARED n
z!=TIMER:WHILE TIMER<z!+1:WEND
PRINT #1,"in a sub";n
END SUB
