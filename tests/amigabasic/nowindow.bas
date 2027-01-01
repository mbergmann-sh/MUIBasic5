' Made by tests/amigabasic/mkprobe.py.
ON ERROR GOTO fail
OPEN "nowindow.out" FOR OUTPUT AS #1
e%=0:WINDOW CLOSE 1
PRINT #1,"WINDOW CLOSE 1 =>";e%;WINDOW(0);WINDOW(1);WINDOW(2)
e%=0:PRINT "x"
PRINT #1,"PRINT without window =>";e%
e%=0:PSET (1,1)
PRINT #1,"PSET without window =>";e%;POINT(1,1)
e%=0:WINDOW 1
PRINT #1,"WINDOW 1 =>";e%;WINDOW(1);WINDOW(2);WINDOW(3)
CLOSE #1
SYSTEM
fail:e%=ERR:RESUME NEXT
