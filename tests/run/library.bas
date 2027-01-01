' LIBRARY and CALL; tests/run/library.py makes the .bmap files and compares.
DECLARE FUNCTION Sum&(a&,b&) LIBRARY
DECLARE FUNCTION Short%() LIBRARY
DECLARE FUNCTION Lost&() LIBRARY
DEFINT i
OPEN "library.out" FOR OUTPUT AS #1
ON ERROR GOTO fail
e=0:x&=Sum&(1,2):PRINT #1,"before";e
e=0:LIBRARY "none.library":PRINT #1,"none";e
e=0:LIBRARY "one.library":LIBRARY "one.library":PRINT #1,"one";e
e=0:x&=Sum&(1,2):PRINT #1,"function";e;x&
e=0:x&=SUM&(3,x&):PRINT #1,"other letters";e;x&
e=0:i=Short%(32767):PRINT #1,"cut";e;i
e=0:x&=Sum&(1,2,3):PRINT #1,"too many";e;x&
e=0:x&=Sum&(1!,2):PRINT #1,"single";e
e=0:x&=Sum&("a",2):PRINT #1,"text";e
e=0:CALL Nothing(1):PRINT #1,"nothing";e
e=0:CALL Plain(1,2):Plain 1,2:CALL Plain&(1,2):PRINT #1,"statement";e
e=0:CALL Plain%(1,2):PRINT #1,"integer";e
e=0:CALL Sum&(1,2):PRINT #1,"declared";e
e=0:CALL xOpen(1):CALL Open2:PRINT #1,"names";e
e=0:LIBRARY "two.library":LIBRARY "three.library":LIBRARY "four.library"
LIBRARY "five.library":PRINT #1,"five";e
e=0:LIBRARY "six.library":PRINT #1,"six";e
e=0:LIBRARY CLOSE:PRINT #1,"close";e
e=0:CALL Plain(1,2):PRINT #1,"closed";e
e=0:x&=Sum&(1,2):PRINT #1,"closed function";e
e=0:LIBRARY "six.library":x&=Lost&(1):PRINT #1,"lost";e
k%=5:e=0:CALL k%(1):PRINT #1,"code in %";e
q&=0:e=0:CALL q&(1):PRINT #1,"no code";e
CLOSE #1
SYSTEM
fail:e=ERR:RESUME NEXT
