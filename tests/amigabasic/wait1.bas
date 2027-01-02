f0=FRE(0):f1=FRE(-1)
OPEN "wait1.out" FOR OUTPUT AS #9:CLOSE #9
ON ERROR GOTO fail
GOTO main
fail:e=ERR:RESUME NEXT
SUB note(t$) STATIC
OPEN "wait1.out" FOR APPEND AS #9:PRINT #9,t$:CLOSE #9
END SUB
main:
note "fre"+STR$(f0)+STR$(f1)
DIM big(1000):note "fre with 1000 SINGLE"+STR$(FRE(0))
DIM t(3,30)
FOR v=1 TO 4 STEP 3:FOR k=1 TO 9 STEP 4
t0=TIMER:FOR i=0 TO 11
SOUND WAIT:t(0,i)=TIMER-t0
FOR j=1 TO k:FOR w=0 TO v-1:SOUND 440,3,0,w:NEXT:NEXT:t(1,i)=TIMER-t0
SOUND RESUME:t(2,i)=TIMER-t0:NEXT
FOR i=0 TO 11:note "voices"+STR$(v)+" tones"+STR$(k)+" round"+STR$(i)+" wait"+STR$(t(0,i))+" sound"+STR$(t(1,i))+" resume"+STR$(t(2,i)):NEXT
t0=TIMER:WHILE TIMER<t0+3:WEND
NEXT:NEXT
SYSTEM
