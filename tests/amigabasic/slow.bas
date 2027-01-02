' Made by tests/amigabasic/mkprobe2.py.
ON ERROR GOTO fail
OPEN "slow.out" FOR OUTPUT AS #1
ON TIMER(1) GOSUB slow:TIMER ON:z=TIMER:WHILE TIMER<z+4.6:WEND:TIMER OFF
PRINT #1,"slow routine";n%;INT((TIMER-z)*10)/10
CLOSE #1
SYSTEM
slow:n%=n%+1:q=TIMER:WHILE TIMER<q+1.4:WEND:RETURN
fail:e%=ERR:RESUME NEXT
