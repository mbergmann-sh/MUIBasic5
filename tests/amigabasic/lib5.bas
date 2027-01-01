' Made by tests/amigabasic/mkprobe4.py.
PRINT "x"
ON ERROR GOTO fail
OPEN "lib5.out" FOR OUTPUT AS #1
e%=0:LIBRARY "graphics.library"
PRINT #1,"LIBRARY 'graphics.library' =>";e%
CLOSE #1:OPEN "lib5.out" FOR APPEND AS #1
e%=0:r&=WINDOW(8)
PRINT #1,"r&=WINDOW(8) =>";e%
CLOSE #1:OPEN "lib5.out" FOR APPEND AS #1
e%=0:CALL Move&(r&,10,20,30)
PRINT #1,"CALL Move&(r&,10,20,30) =>";e%;PEEKW(r&+36);PEEKW(r&+38)
CLOSE #1:OPEN "lib5.out" FOR APPEND AS #1
e%=0:CALL Move&(r&,10)
PRINT #1,"CALL Move&(r&,10) =>";e%;PEEKW(r&+36);PEEKW(r&+38)
CLOSE #1:OPEN "lib5.out" FOR APPEND AS #1
CLOSE #1
SYSTEM
fail:e%=ERR:RESUME NEXT
