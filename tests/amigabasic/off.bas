' Made by tests/amigabasic/mkprobe2.py.
ON ERROR GOTO fail
OPEN "off.out" FOR OUTPUT AS #1
ON TIMER(1) GOSUB tick:TIMER OFF:z=TIMER:WHILE TIMER<z+2.2:WEND:TIMER ON:a=1:a=2
PRINT #1,"off forgets";n%
a$="":FOR i%=1 TO 5:z=TIMER:WHILE TIMER=z:WEND:a$=a$+STR$(TIMER-z):NEXT
PRINT #1,"steps of TIMER";a$
CLOSE #1
SYSTEM
tick:n%=n%+1:RETURN
fail:e%=ERR:RESUME NEXT
