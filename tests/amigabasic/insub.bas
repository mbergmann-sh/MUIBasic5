' Made by tests/amigabasic/mkprobe2.py.
ON ERROR GOTO fail
OPEN "insub.out" FOR OUTPUT AS #1
ON TIMER(1) GOSUB tick:TIMER ON:d!=TIMER:CALL wait2(d!):PRINT #1,"in a sub";n%
a=1:a=2:PRINT #1,"behind it";n%:TIMER OFF
CLOSE #1
SYSTEM
tick:n%=n%+1:RETURN
SUB wait2(s!) STATIC
WHILE TIMER<s!+2.3:WEND
END SUB
fail:e%=ERR:RESUME NEXT
