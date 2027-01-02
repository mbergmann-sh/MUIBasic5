' Made by tests/amigabasic/mkprobe2.py.
ON ERROR GOTO fail
OPEN "zero.out" FOR OUTPUT AS #1
ON TIMER(1) GOSUB tick:TIMER ON:ON TIMER(1) GOSUB 0
z=TIMER:WHILE TIMER<z+1.5:WEND
PRINT #1,"gosub 0";n%;e%:TIMER OFF
CLOSE #1
SYSTEM
tick:n%=n%+1:RETURN
fail:e%=ERR:RESUME NEXT
