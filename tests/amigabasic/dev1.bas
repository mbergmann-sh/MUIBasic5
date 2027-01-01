ON ERROR GOTO fail
GOTO main
fail:e=ERR:RESUME NEXT
SUB note(t$) STATIC
OPEN "dev1.out" FOR APPEND AS #9:PRINT #9,t$:CLOSE #9
END SUB
main:
OPEN "dev1.out" FOR OUTPUT AS #9:CLOSE #9
x=-9:y=-9:z=-9
e=0:OPEN "SCRN:" AS 1:note "open SCRN:"+STR$(e)
e=0:x=LOC(1):note "  loc"+STR$(e)+STR$(x)
e=0:y=LOF(1):note "  lof"+STR$(e)+STR$(y)
e=0:CLOSE 1:note "  close"+STR$(e)
x=-9:y=-9:z=-9
e=0:OPEN "SCRN:" FOR INPUT AS 1:note "open SCRN: FOR INPUT"+STR$(e)
e=0:x=LOC(1):note "  loc"+STR$(e)+STR$(x)
e=0:y=LOF(1):note "  lof"+STR$(e)+STR$(y)
e=0:CLOSE 1:note "  close"+STR$(e)
x=-9:y=-9:z=-9
e=0:OPEN "SCRN:" FOR OUTPUT AS 1:note "open SCRN: FOR OUTPUT"+STR$(e)
e=0:x=LOC(1):note "  loc"+STR$(e)+STR$(x)
e=0:y=LOF(1):note "  lof"+STR$(e)+STR$(y)
e=0:CLOSE 1:note "  close"+STR$(e)
x=-9:y=-9:z=-9
e=0:OPEN "SCRN:" FOR APPEND AS 1:note "open SCRN: FOR APPEND"+STR$(e)
e=0:x=LOC(1):note "  loc"+STR$(e)+STR$(x)
e=0:y=LOF(1):note "  lof"+STR$(e)+STR$(y)
e=0:CLOSE 1:note "  close"+STR$(e)
x=-9:y=-9:z=-9
e=0:OPEN "scrn:" AS 1:note "open scrn:"+STR$(e)
e=0:x=LOC(1):note "  loc"+STR$(e)+STR$(x)
e=0:y=LOF(1):note "  lof"+STR$(e)+STR$(y)
e=0:CLOSE 1:note "  close"+STR$(e)
x=-9:y=-9:z=-9
e=0:OPEN "scrn:" FOR INPUT AS 1:note "open scrn: FOR INPUT"+STR$(e)
e=0:x=LOC(1):note "  loc"+STR$(e)+STR$(x)
e=0:y=LOF(1):note "  lof"+STR$(e)+STR$(y)
e=0:CLOSE 1:note "  close"+STR$(e)
x=-9:y=-9:z=-9
e=0:OPEN "scrn:" FOR OUTPUT AS 1:note "open scrn: FOR OUTPUT"+STR$(e)
e=0:x=LOC(1):note "  loc"+STR$(e)+STR$(x)
e=0:y=LOF(1):note "  lof"+STR$(e)+STR$(y)
e=0:CLOSE 1:note "  close"+STR$(e)
x=-9:y=-9:z=-9
e=0:OPEN "scrn:" FOR APPEND AS 1:note "open scrn: FOR APPEND"+STR$(e)
e=0:x=LOC(1):note "  loc"+STR$(e)+STR$(x)
e=0:y=LOF(1):note "  lof"+STR$(e)+STR$(y)
e=0:CLOSE 1:note "  close"+STR$(e)
x=-9:y=-9:z=-9
e=0:OPEN "KYBD:" AS 1:note "open KYBD:"+STR$(e)
e=0:x=LOC(1):note "  loc"+STR$(e)+STR$(x)
e=0:y=LOF(1):note "  lof"+STR$(e)+STR$(y)
e=0:CLOSE 1:note "  close"+STR$(e)
x=-9:y=-9:z=-9
e=0:OPEN "KYBD:" FOR INPUT AS 1:note "open KYBD: FOR INPUT"+STR$(e)
e=0:x=LOC(1):note "  loc"+STR$(e)+STR$(x)
e=0:y=LOF(1):note "  lof"+STR$(e)+STR$(y)
e=0:CLOSE 1:note "  close"+STR$(e)
x=-9:y=-9:z=-9
e=0:OPEN "KYBD:" FOR OUTPUT AS 1:note "open KYBD: FOR OUTPUT"+STR$(e)
e=0:x=LOC(1):note "  loc"+STR$(e)+STR$(x)
e=0:y=LOF(1):note "  lof"+STR$(e)+STR$(y)
e=0:CLOSE 1:note "  close"+STR$(e)
x=-9:y=-9:z=-9
e=0:OPEN "KYBD:" FOR APPEND AS 1:note "open KYBD: FOR APPEND"+STR$(e)
e=0:x=LOC(1):note "  loc"+STR$(e)+STR$(x)
e=0:y=LOF(1):note "  lof"+STR$(e)+STR$(y)
e=0:CLOSE 1:note "  close"+STR$(e)
x=-9:y=-9:z=-9
e=0:OPEN "COM1:" AS 1:note "open COM1:"+STR$(e)
e=0:x=LOC(1):note "  loc"+STR$(e)+STR$(x)
e=0:y=LOF(1):note "  lof"+STR$(e)+STR$(y)
e=0:CLOSE 1:note "  close"+STR$(e)
x=-9:y=-9:z=-9
e=0:OPEN "COM1:" FOR INPUT AS 1:note "open COM1: FOR INPUT"+STR$(e)
e=0:x=LOC(1):note "  loc"+STR$(e)+STR$(x)
e=0:y=LOF(1):note "  lof"+STR$(e)+STR$(y)
e=0:CLOSE 1:note "  close"+STR$(e)
x=-9:y=-9:z=-9
e=0:OPEN "COM1:" FOR OUTPUT AS 1:note "open COM1: FOR OUTPUT"+STR$(e)
e=0:x=LOC(1):note "  loc"+STR$(e)+STR$(x)
e=0:y=LOF(1):note "  lof"+STR$(e)+STR$(y)
e=0:CLOSE 1:note "  close"+STR$(e)
x=-9:y=-9:z=-9
e=0:OPEN "COM1:" FOR APPEND AS 1:note "open COM1: FOR APPEND"+STR$(e)
e=0:x=LOC(1):note "  loc"+STR$(e)+STR$(x)
e=0:y=LOF(1):note "  lof"+STR$(e)+STR$(y)
e=0:CLOSE 1:note "  close"+STR$(e)
x=-9:y=-9:z=-9
e=0:OPEN "COM1:9600,n,8,1" AS 1:note "open COM1:9600,n,8,1"+STR$(e)
e=0:x=LOC(1):note "  loc"+STR$(e)+STR$(x)
e=0:y=LOF(1):note "  lof"+STR$(e)+STR$(y)
e=0:CLOSE 1:note "  close"+STR$(e)
x=-9:y=-9:z=-9
e=0:OPEN "COM1:9600,n,8,1" FOR INPUT AS 1:note "open COM1:9600,n,8,1 FOR INPUT"+STR$(e)
e=0:x=LOC(1):note "  loc"+STR$(e)+STR$(x)
e=0:y=LOF(1):note "  lof"+STR$(e)+STR$(y)
e=0:CLOSE 1:note "  close"+STR$(e)
x=-9:y=-9:z=-9
e=0:OPEN "COM1:9600,n,8,1" FOR OUTPUT AS 1:note "open COM1:9600,n,8,1 FOR OUTPUT"+STR$(e)
e=0:x=LOC(1):note "  loc"+STR$(e)+STR$(x)
e=0:y=LOF(1):note "  lof"+STR$(e)+STR$(y)
e=0:CLOSE 1:note "  close"+STR$(e)
x=-9:y=-9:z=-9
e=0:OPEN "COM1:9600,n,8,1" FOR APPEND AS 1:note "open COM1:9600,n,8,1 FOR APPEND"+STR$(e)
e=0:x=LOC(1):note "  loc"+STR$(e)+STR$(x)
e=0:y=LOF(1):note "  lof"+STR$(e)+STR$(y)
e=0:CLOSE 1:note "  close"+STR$(e)
e=0:OPEN "COM1:300" AS 1:note "com1 300"+STR$(e)
CLOSE 1
e=0:OPEN "COM1:110" AS 1:note "com1 110"+STR$(e)
CLOSE 1
e=0:OPEN "COM1:19200" AS 1:note "com1 19200"+STR$(e)
CLOSE 1
e=0:OPEN "COM1:123" AS 1:note "com1 123"+STR$(e)
CLOSE 1
e=0:OPEN "COM1:0" AS 1:note "com1 0"+STR$(e)
CLOSE 1
e=0:OPEN "COM1:9600,e" AS 1:note "com1 9600,e"+STR$(e)
CLOSE 1
e=0:OPEN "COM1:9600,o" AS 1:note "com1 9600,o"+STR$(e)
CLOSE 1
e=0:OPEN "COM1:9600,x" AS 1:note "com1 9600,x"+STR$(e)
CLOSE 1
e=0:OPEN "COM1:9600,n,7" AS 1:note "com1 9600,n,7"+STR$(e)
CLOSE 1
e=0:OPEN "COM1:9600,n,5" AS 1:note "com1 9600,n,5"+STR$(e)
CLOSE 1
e=0:OPEN "COM1:9600,n,9" AS 1:note "com1 9600,n,9"+STR$(e)
CLOSE 1
e=0:OPEN "COM1:9600,n,8,2" AS 1:note "com1 9600,n,8,2"+STR$(e)
CLOSE 1
e=0:OPEN "COM1:9600,n,8,3" AS 1:note "com1 9600,n,8,3"+STR$(e)
CLOSE 1
e=0:OPEN "COM1:9600,,," AS 1:note "com1 9600,,,"+STR$(e)
CLOSE 1
e=0:OPEN "COM1:,n,8,1" AS 1:note "com1 ,n,8,1"+STR$(e)
CLOSE 1
e=0:OPEN "COM1:9600,N,8,1" AS 1:note "com1 9600,N,8,1"+STR$(e)
CLOSE 1
e=0:OPEN "COM1:abc" AS 1:note "com1 abc"+STR$(e)
CLOSE 1
e=0:OPEN "COM1:9600,n,8,1,1" AS 1:note "com1 9600,n,8,1,1"+STR$(e)
CLOSE 1
e=0:OPEN "COM1:1200,e,7,1" AS 1:note "com1 1200,e,7,1"+STR$(e)
CLOSE 1
e=0:OPEN "SCRN:" FOR OUTPUT AS 1:note "open"+STR$(e)
e=0:PRINT #1,"abc";:note "print"+STR$(e)
p=POS(0):note "pos"+STR$(p)
e=0:PRINT #1,1,2:note "print"+STR$(e)
CLOSE 1
e=0:OPEN "COM1:9600,n,8,1" AS 1:note "open"+STR$(e)
e=0:PRINT #1,"abc";:note "send"+STR$(e)
e=0:x=LOC(1):note "loc"+STR$(e)+STR$(x)
e=0:FIELD #1,10 AS a$:note "field"+STR$(e)
e=0:GET #1,1:note "get"+STR$(e)
CLOSE 1
e=0:OPEN "COM1:" AS 1:OPEN "COM1:" AS 2:note "two"+STR$(e)
CLOSE
e=0:WIDTH "SCRN:",40:note "width scrn"+STR$(e)
e=0:WIDTH "COM1:",40:note "width com1"+STR$(e)
e=0:KILL "SCRN:":note "kill"+STR$(e)
e=0:OPEN "LPT1:" FOR INPUT AS 1:note "lpt1"+STR$(e)
CLOSE 1
e=0:OPEN "LPT1:BIN" FOR OUTPUT AS 1:note "lpt1 bin"+STR$(e)
e=0:y=LOF(1):note "lof"+STR$(e)+STR$(y)
CLOSE 1
e=0:OPEN "COM1:" FOR INPUT AS 1:x=EOF(1):note "com1 eof"+STR$(e)+STR$(x)
CLOSE 1
e=0:OPEN "KYBD:" FOR INPUT AS 1:x=EOF(1):note "kybd eof"+STR$(e)+STR$(x)
CLOSE 1
SYSTEM
