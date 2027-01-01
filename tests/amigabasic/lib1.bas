' Made by tests/amigabasic/mkprobe4.py.
DECLARE FUNCTION ReadPixel&() LIBRARY
DECLARE FUNCTION ReadPixel%() LIBRARY
DECLARE FUNCTION FindTask&() LIBRARY
DECLARE FUNCTION FindTask%() LIBRARY
DECLARE FUNCTION FindTask!() LIBRARY
DECLARE FUNCTION FindTask#() LIBRARY
DECLARE FUNCTION ReadPixel$() LIBRARY
DECLARE FUNCTION Nowhere&() LIBRARY
ON ERROR GOTO fail
OPEN "lib1.out" FOR OUTPUT AS #1
e%=0:x&=FindTask&(0)
PRINT #1,"x&=FindTask&(0) =>";e%;x&
CLOSE #1:OPEN "lib1.out" FOR APPEND AS #1
e%=0:CALL Move(WINDOW(8),1,1)
PRINT #1,"CALL Move(WINDOW(8),1,1) =>";e%
CLOSE #1:OPEN "lib1.out" FOR APPEND AS #1
e%=0:LIBRARY "nothing.library"
PRINT #1,"LIBRARY 'nothing.library' =>";e%
CLOSE #1:OPEN "lib1.out" FOR APPEND AS #1
e%=0:LIBRARY "graphics"
PRINT #1,"LIBRARY 'graphics' =>";e%
CLOSE #1:OPEN "lib1.out" FOR APPEND AS #1
e%=0:LIBRARY "graphics.library"
PRINT #1,"LIBRARY 'graphics.library' =>";e%
CLOSE #1:OPEN "lib1.out" FOR APPEND AS #1
e%=0:LIBRARY "exec.library"
PRINT #1,"LIBRARY 'exec.library' =>";e%
CLOSE #1:OPEN "lib1.out" FOR APPEND AS #1
e%=0:LIBRARY "exec.library"
PRINT #1,"LIBRARY 'exec.library' =>";e%
CLOSE #1:OPEN "lib1.out" FOR APPEND AS #1
e%=0:a&=Move&
PRINT #1,"a&=Move& =>";e%;a&<>0
CLOSE #1:OPEN "lib1.out" FOR APPEND AS #1
e%=0:b!=Move
PRINT #1,"b!=Move =>";e%;b!<>0
CLOSE #1:OPEN "lib1.out" FOR APPEND AS #1
e%=0:r&=WINDOW(8)
PRINT #1,"r&=WINDOW(8) =>";e%;r&<>0
CLOSE #1:OPEN "lib1.out" FOR APPEND AS #1
e%=0:PSET (10,20),2:CALL Move&(r&,10,20)
PRINT #1,"PSET (10,20),2:CALL Move&(r&,10,20) =>";e%;PEEKW(r&+36);PEEKW(r&+38)
CLOSE #1:OPEN "lib1.out" FOR APPEND AS #1
e%=0:CALL Move&(r&,11&,21&)
PRINT #1,"CALL Move&(r&,11&,21&) =>";e%;PEEKW(r&+36);PEEKW(r&+38)
CLOSE #1:OPEN "lib1.out" FOR APPEND AS #1
e%=0:i%=12:j%=-22:CALL Move&(r&,i%,j%)
PRINT #1,"i%=12:j%=-22:CALL Move&(r&,i%,j%) =>";e%;PEEKW(r&+36);PEEKW(r&+38)
CLOSE #1:OPEN "lib1.out" FOR APPEND AS #1
e%=0:Move& r&,13,23
PRINT #1,"Move& r&,13,23 =>";e%;PEEKW(r&+36);PEEKW(r&+38)
CLOSE #1:OPEN "lib1.out" FOR APPEND AS #1
e%=0:Move r&,14,24
PRINT #1,"Move r&,14,24 =>";e%;PEEKW(r&+36);PEEKW(r&+38)
CLOSE #1:OPEN "lib1.out" FOR APPEND AS #1
e%=0:CALL Move(r&,15,25)
PRINT #1,"CALL Move(r&,15,25) =>";e%;PEEKW(r&+36);PEEKW(r&+38)
CLOSE #1:OPEN "lib1.out" FOR APPEND AS #1
e%=0:CALL Move#(r&,16,26)
PRINT #1,"CALL Move#(r&,16,26) =>";e%;PEEKW(r&+36);PEEKW(r&+38)
CLOSE #1:OPEN "lib1.out" FOR APPEND AS #1
e%=0:CALL Move%(r&,17,27)
PRINT #1,"CALL Move%(r&,17,27) =>";e%;PEEKW(r&+36);PEEKW(r&+38)
CLOSE #1:OPEN "lib1.out" FOR APPEND AS #1
e%=0:CALL MOVE&(r&,18,28)
PRINT #1,"CALL MOVE&(r&,18,28) =>";e%;PEEKW(r&+36);PEEKW(r&+38)
CLOSE #1:OPEN "lib1.out" FOR APPEND AS #1
e%=0:CALL Move&(r&,19!,29)
PRINT #1,"CALL Move&(r&,19!,29) =>";e%;PEEKW(r&+36);PEEKW(r&+38)
CLOSE #1:OPEN "lib1.out" FOR APPEND AS #1
e%=0:CALL Move&(r&,19.5,29)
PRINT #1,"CALL Move&(r&,19.5,29) =>";e%;PEEKW(r&+36);PEEKW(r&+38)
CLOSE #1:OPEN "lib1.out" FOR APPEND AS #1
e%=0:CALL Move&(r&,19#,29)
PRINT #1,"CALL Move&(r&,19#,29) =>";e%;PEEKW(r&+36);PEEKW(r&+38)
CLOSE #1:OPEN "lib1.out" FOR APPEND AS #1
e%=0:CALL Move&(r&,"a",29)
PRINT #1,"CALL Move&(r&,'a',29) =>";e%;PEEKW(r&+36);PEEKW(r&+38)
CLOSE #1:OPEN "lib1.out" FOR APPEND AS #1
e%=0:CALL Move&(r&,40000,5)
PRINT #1,"CALL Move&(r&,40000,5) =>";e%;PEEKW(r&+36);PEEKW(r&+38)
CLOSE #1:OPEN "lib1.out" FOR APPEND AS #1
e%=0:CALL Move&(r&,(3+4),5)
PRINT #1,"CALL Move&(r&,(3+4),5) =>";e%;PEEKW(r&+36);PEEKW(r&+38)
CLOSE #1:OPEN "lib1.out" FOR APPEND AS #1
e%=0:x&=ReadPixel&(r&,10,20)
PRINT #1,"x&=ReadPixel&(r&,10,20) =>";e%;x&
CLOSE #1:OPEN "lib1.out" FOR APPEND AS #1
e%=0:x%=ReadPixel%(r&,10,20)
PRINT #1,"x%=ReadPixel%(r&,10,20) =>";e%;x%
CLOSE #1:OPEN "lib1.out" FOR APPEND AS #1
e%=0:x&=ReadPixel&(r&,-10,20)
PRINT #1,"x&=ReadPixel&(r&,-10,20) =>";e%;x&
CLOSE #1:OPEN "lib1.out" FOR APPEND AS #1
e%=0:x%=ReadPixel%(r&,-10,20)
PRINT #1,"x%=ReadPixel%(r&,-10,20) =>";e%;x%
CLOSE #1:OPEN "lib1.out" FOR APPEND AS #1
e%=0:x$=ReadPixel$(r&,10,20)
PRINT #1,"x$=ReadPixel$(r&,10,20) =>";e%;x$
CLOSE #1:OPEN "lib1.out" FOR APPEND AS #1
e%=0:t&=FindTask&(0)
PRINT #1,"t&=FindTask&(0) =>";e%;t&<>0;t&>32767
CLOSE #1:OPEN "lib1.out" FOR APPEND AS #1
e%=0:x%=FindTask%(0)
PRINT #1,"x%=FindTask%(0) =>";e%;x%;PEEKW(VARPTR(t&)+2)=x%
CLOSE #1:OPEN "lib1.out" FOR APPEND AS #1
e%=0:x!=FindTask!(0)
PRINT #1,"x!=FindTask!(0) =>";e%;x!=t&
CLOSE #1:OPEN "lib1.out" FOR APPEND AS #1
e%=0:x#=FindTask#(0)
PRINT #1,"x#=FindTask#(0) =>";e%;x#=t&
CLOSE #1:OPEN "lib1.out" FOR APPEND AS #1
e%=0:x=FindTask(0)
PRINT #1,"x=FindTask(0) =>";e%;x
CLOSE #1:OPEN "lib1.out" FOR APPEND AS #1
e%=0:PRINT FindTask&(0)=t&;
PRINT #1,"PRINT FindTask&(0)=t&; =>";e%
CLOSE #1:OPEN "lib1.out" FOR APPEND AS #1
e%=0:ReadPixel& r&,10,20
PRINT #1,"ReadPixel& r&,10,20 =>";e%
CLOSE #1:OPEN "lib1.out" FOR APPEND AS #1
e%=0:CALL ReadPixel&(r&,10,20)
PRINT #1,"CALL ReadPixel&(r&,10,20) =>";e%
CLOSE #1:OPEN "lib1.out" FOR APPEND AS #1
e%=0:x&=Nowhere&(1)
PRINT #1,"x&=Nowhere&(1) =>";e%;x&
CLOSE #1:OPEN "lib1.out" FOR APPEND AS #1
e%=0:CALL Nothing&(1)
PRINT #1,"CALL Nothing&(1) =>";e%
CLOSE #1:OPEN "lib1.out" FOR APPEND AS #1
e%=0:Nothing& 1
PRINT #1,"Nothing& 1 =>";e%
CLOSE #1:OPEN "lib1.out" FOR APPEND AS #1
e%=0:LIBRARY CLOSE
PRINT #1,"LIBRARY CLOSE =>";e%
CLOSE #1:OPEN "lib1.out" FOR APPEND AS #1
e%=0:a&=Move&
PRINT #1,"a&=Move& =>";e%;a&<>0
CLOSE #1:OPEN "lib1.out" FOR APPEND AS #1
e%=0:CALL Move&(WINDOW(8),1,1)
PRINT #1,"CALL Move&(WINDOW(8),1,1) =>";e%
CLOSE #1:OPEN "lib1.out" FOR APPEND AS #1
e%=0:x&=FindTask&(0)
PRINT #1,"x&=FindTask&(0) =>";e%;x&
CLOSE #1:OPEN "lib1.out" FOR APPEND AS #1
e%=0:LIBRARY CLOSE
PRINT #1,"LIBRARY CLOSE =>";e%
CLOSE #1:OPEN "lib1.out" FOR APPEND AS #1
CLOSE #1
SYSTEM
fail:e%=ERR:RESUME NEXT
