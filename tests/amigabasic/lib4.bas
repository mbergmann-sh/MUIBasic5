' Made by tests/amigabasic/mkprobe4.py.
ON ERROR GOTO fail
OPEN "lib4.out" FOR OUTPUT AS #1
e%=0:LIBRARY "exec.library"
PRINT #1,"LIBRARY 'exec.library' =>";e%
CLOSE #1:OPEN "lib4.out" FOR APPEND AS #1
e%=0:DECLARE FUNCTION FindTask&() LIBRARY:t&=FindTask&(0)
PRINT #1,"DECLARE FUNCTION FindTask&() LIBRARY:t&=FindTask&(0) =>";e%;t&<>0
CLOSE #1:OPEN "lib4.out" FOR APPEND AS #1
e%=0:DECLARE FUNCTION FindTask%() LIBRARY
PRINT #1,"DECLARE FUNCTION FindTask%() LIBRARY =>";e%
CLOSE #1:OPEN "lib4.out" FOR APPEND AS #1
e%=0:x%=FindTask%(0)
PRINT #1,"x%=FindTask%(0) =>";e%;x%;PEEKW(VARPTR(t&)+2)
CLOSE #1:OPEN "lib4.out" FOR APPEND AS #1
e%=0:DECLARE FUNCTION FindTask!() LIBRARY
PRINT #1,"DECLARE FUNCTION FindTask!() LIBRARY =>";e%
CLOSE #1:OPEN "lib4.out" FOR APPEND AS #1
e%=0:x!=FindTask!(0)
PRINT #1,"x!=FindTask!(0) =>";e%;x!;t&
CLOSE #1:OPEN "lib4.out" FOR APPEND AS #1
e%=0:DECLARE FUNCTION FindTask#() LIBRARY
PRINT #1,"DECLARE FUNCTION FindTask#() LIBRARY =>";e%
CLOSE #1:OPEN "lib4.out" FOR APPEND AS #1
e%=0:x#=FindTask#(0)
PRINT #1,"x#=FindTask#(0) =>";e%;x#;t&
CLOSE #1:OPEN "lib4.out" FOR APPEND AS #1
e%=0:DECLARE FUNCTION FindTask$() LIBRARY
PRINT #1,"DECLARE FUNCTION FindTask$() LIBRARY =>";e%
CLOSE #1:OPEN "lib4.out" FOR APPEND AS #1
e%=0:x$=FindTask$(0)
PRINT #1,"x$=FindTask$(0) =>";e%;x$
CLOSE #1:OPEN "lib4.out" FOR APPEND AS #1
e%=0:DECLARE FUNCTION FindTask() LIBRARY
PRINT #1,"DECLARE FUNCTION FindTask() LIBRARY =>";e%
CLOSE #1:OPEN "lib4.out" FOR APPEND AS #1
e%=0:x=FindTask(0)
PRINT #1,"x=FindTask(0) =>";e%;x;t&
CLOSE #1:OPEN "lib4.out" FOR APPEND AS #1
e%=0:DECLARE FUNCTION Nowhere&() LIBRARY
PRINT #1,"DECLARE FUNCTION Nowhere&() LIBRARY =>";e%
CLOSE #1:OPEN "lib4.out" FOR APPEND AS #1
e%=0:y&=Nowhere&(1)
PRINT #1,"y&=Nowhere&(1) =>";e%;y&
CLOSE #1:OPEN "lib4.out" FOR APPEND AS #1
e%=0:DECLARE FUNCTION AvailMem&(a&,b) LIBRARY
PRINT #1,"DECLARE FUNCTION AvailMem&(a&,b) LIBRARY =>";e%
CLOSE #1:OPEN "lib4.out" FOR APPEND AS #1
e%=0:y&=AvailMem&(2)
PRINT #1,"y&=AvailMem&(2) =>";e%;y&>1000
CLOSE #1:OPEN "lib4.out" FOR APPEND AS #1
CLOSE #1
SYSTEM
fail:e%=ERR:RESUME NEXT
