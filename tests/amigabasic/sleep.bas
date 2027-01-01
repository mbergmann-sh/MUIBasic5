' Made by tests/amigabasic/mkprobe2.py.
ON ERROR GOTO fail
OPEN "sleep.out" FOR OUTPUT AS #1
ON TIMER(1) GOSUB tick:TIMER ON:z=TIMER:PRINT #1,"before"
CLOSE #1:OPEN "sleep.out" FOR APPEND AS #1
SLEEP:PRINT #1,"sleep";n%;INT((TIMER-z)*10)/10
CLOSE #1
SYSTEM
tick:n%=n%+1:RETURN
fail:e%=ERR:RESUME NEXT
