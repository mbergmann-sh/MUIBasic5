ON ERROR GOTO fail
GOTO main
fail:e=ERR:RESUME NEXT
SUB note(t$) STATIC
OPEN "say1.out" FOR APPEND AS #9:PRINT #9,t$:CLOSE #9
END SUB
main:
OPEN "say1.out" FOR OUTPUT AS #9:CLOSE #9
DIM m%(8),short%(7),s(8),l&(8),big%(20)
FOR i=0 TO 8:READ u(i),lo(i),hi(i):m%(i)=u(i):big%(i)=u(i):NEXT
DATA 110,65,320,0,0,1,150,40,400,0,0,1,22200,5000,28000,64,0,64,10,0,11,0,0,1,0,0,2
e=0:a$="":a$=TRANSLATE$("one"):note "translate one"+STR$(e)+" "+a$
e=0:a$="":a$=TRANSLATE$("hello world"):note "translate hello world"+STR$(e)+" "+a$
e=0:a$="":a$=TRANSLATE$(""):note "translate "+STR$(e)+" "+a$
e=0:a$="":a$=TRANSLATE$("123"):note "translate 123"+STR$(e)+" "+a$
e=0:a$="":a$=TRANSLATE$("What is 3.5?"):note "translate What is 3.5?"+STR$(e)+" "+a$
e=0:a$="":a$=TRANSLATE$("AmigaBASIC"):note "translate AmigaBASIC"+STR$(e)+" "+a$
t=TIMER
e=0:SAY "AA1":note "text"+STR$(e)
note "time"+STR$(INT(TIMER-t))
e=0:SAY "":note "empty"+STR$(e)
e=0:SAY "12":note "no phonemes"+STR$(e)
e=0:SAY "QQ#X":note "wrong"+STR$(e)
e=0:SAY "AA1",m%:note "array"+STR$(e)
e=0:SAY "AA1",big%:note "longer"+STR$(e)
e=0:SAY "AA1",short%:note "short"+STR$(e)
e=0:SAY "AA1",s:note "single"+STR$(e)
e=0:SAY "AA1",l&:note "long"+STR$(e)
FOR i=0 TO 8
e=0:m%(i)=lo(i):SAY "AA1",m%:note STR$(i)+" lo(i)"+STR$(e)
e=0:m%(i)=hi(i):SAY "AA1",m%:note STR$(i)+" hi(i)"+STR$(e)
e=0:m%(i)=lo(i)-1:SAY "AA1",m%:note STR$(i)+" lo(i)-1"+STR$(e)
e=0:m%(i)=hi(i)+1:SAY "AA1",m%:note STR$(i)+" hi(i)+1"+STR$(e)
m%(i)=u(i):NEXT
m%(7)=1
a$=TRANSLATE$("this is a long sentence, it takes some time")
m%(8)=0:t=TIMER
e=0:SAY a$,m%:SAY a$,m%:note "alongside 0"+STR$(e)
note "time"+STR$(INT(TIMER-t))
t=TIMER:WHILE TIMER<t+9:WEND
m%(8)=1:t=TIMER
e=0:SAY a$,m%:SAY a$,m%:note "alongside 1"+STR$(e)
note "time"+STR$(INT(TIMER-t))
t=TIMER:WHILE TIMER<t+9:WEND
m%(8)=2:t=TIMER
e=0:SAY a$,m%:SAY a$,m%:note "alongside 2"+STR$(e)
note "time"+STR$(INT(TIMER-t))
t=TIMER:WHILE TIMER<t+9:WEND
SAY a$,m%:SOUND 440,5:note "sound meanwhile"+STR$(e)
SYSTEM
