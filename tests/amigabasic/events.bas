' Made by tests/amigabasic/mkprobe.py.
ON ERROR GOTO fail
OPEN "events.out" FOR OUTPUT AS #1
PRINT #1,"start";MOUSE(0);MOUSE(1);MENU(0);MENU(1);STICK(0);STICK(1);STICK(2);STICK(3);STRIG(0);STRIG(1);STRIG(2);STRIG(3)
e%=0:ON TIMER(0) GOSUB tick
PRINT #1,"ON TIMER(0) GOSUB tick =>";e%
e%=0:ON TIMER(86400) GOSUB tick
PRINT #1,"ON TIMER(86400) GOSUB tick =>";e%
e%=0:ON TIMER(.5) GOSUB tick
PRINT #1,"ON TIMER(.5) GOSUB tick =>";e%
e%=0:a%=MOUSE(7)
PRINT #1,"a%=MOUSE(7) =>";e%
e%=0:a%=MENU(2)
PRINT #1,"a%=MENU(2) =>";e%
e%=0:a%=STICK(4)
PRINT #1,"a%=STICK(4) =>";e%
e%=0:a%=STRIG(4)
PRINT #1,"a%=STRIG(4) =>";e%
e%=0:MENU 0,0,1,"a"
PRINT #1,"MENU 0,0,1,'a' =>";e%
e%=0:MENU 11,0,1,"a"
PRINT #1,"MENU 11,0,1,'a' =>";e%
e%=0:MENU 1,20,1,"a"
PRINT #1,"MENU 1,20,1,'a' =>";e%
CLOSE #1:OPEN "events.out" FOR APPEND AS #1
e%=0:MENU 1,0,3,"a"
PRINT #1,"MENU 1,0,3,'a' =>";e%
e%=0:MENU 1,0,1,"a"
PRINT #1,"MENU 1,0,1,'a' =>";e%
e%=0:MENU 1,1,1,"b"
PRINT #1,"MENU 1,1,1,'b' =>";e%
e%=0:MENU 1,1,0
PRINT #1,"MENU 1,1,0 =>";e%
e%=0:MENU 5,3,1
PRINT #1,"MENU 5,3,1 =>";e%
e%=0:MENU RESET
PRINT #1,"MENU RESET =>";e%
n%=0:TIMER ON:z=TIMER:WHILE TIMER<z+2.3:WEND:TIMER OFF
PRINT #1,"ticks in 2.3 s at .5";n%
n%=0:ON TIMER(1) GOSUB tick:TIMER ON:z=TIMER:WHILE TIMER<z+1.5:WEND:TIMER STOP:k%=n%:WHILE TIMER<z+4.5:WEND
m%=n%:TIMER ON:a=1:a=2:a=3
PRINT #1,"stop";k%;m%;n%:TIMER OFF
n%=0:TIMER OFF:z=TIMER:WHILE TIMER<z+2.2:WEND:TIMER ON:a=1:a=2
CLOSE #1:OPEN "events.out" FOR APPEND AS #1
PRINT #1,"off forgets";n%
n%=0:ON TIMER(1) GOSUB slow:z=TIMER:WHILE TIMER<z+4.6:WEND:TIMER OFF
PRINT #1,"slow routine";n%
n%=0:ON TIMER(1) GOSUB tick:TIMER ON:z=TIMER:SLEEP:TIMER OFF
PRINT #1,"sleep";n%;INT(TIMER-z+.5)
n%=0:ON TIMER(1) GOSUB 0:TIMER ON:z=TIMER:WHILE TIMER<z+1.5:WEND:TIMER OFF
PRINT #1,"gosub 0";n%
n%=0:ON TIMER(1) GOSUB tick:TIMER ON:d!=TIMER:CALL wait2(d!):PRINT #1,"in a sub";n%:TIMER OFF
CLOSE #1
SYSTEM
tick:n%=n%+1:RETURN
slow:n%=n%+1:q=TIMER:WHILE TIMER<q+1.4:WEND:RETURN
SUB wait2(s!) STATIC
WHILE TIMER<s!+2.3:WEND
END SUB
fail:e%=ERR:RESUME NEXT
