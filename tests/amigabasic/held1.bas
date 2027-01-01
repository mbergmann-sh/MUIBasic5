OPEN "held1.out" FOR OUTPUT AS #9:CLOSE #9
ON ERROR GOTO fail
GOTO main
fail:e=ERR:RESUME NEXT
SUB note(t$) STATIC
OPEN "held1.out" FOR APPEND AS #9:PRINT #9,t$:CLOSE #9
END SUB
main:
FOR v=1 TO 4 STEP 3:e=0:n=0:SOUND WAIT
WHILE e=0 AND n<400:SOUND 440,.1,0,n MOD v:n=n+1:WEND
note "held, voices"+STR$(v)+" count"+STR$(n)+" error"+STR$(e)
e=0:SOUND RESUME:note "resume"+STR$(e):t0=TIMER:WHILE TIMER<t0+2:WEND:NEXT
SYSTEM
