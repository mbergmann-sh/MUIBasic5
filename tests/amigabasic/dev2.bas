OPEN "dev2.out" FOR OUTPUT AS #9:CLOSE #9
ON ERROR GOTO fail
GOTO main
fail:e=ERR:RESUME NEXT
SUB note(t$) STATIC
OPEN "dev2.out" FOR APPEND AS #9:PRINT #9,t$:CLOSE #9
END SUB
main:
e=0:OPEN "KYBD:" FOR INPUT AS 1:note "open"+STR$(e)
e=0:x=-9:x=EOF(1):note "eof"+STR$(e)+STR$(x)
CLOSE 1
e=0:OPEN "COM1:9600,n,8,1" AS 1:note "open"+STR$(e)
e=0:x=-9:x=EOF(1):note "eof"+STR$(e)+STR$(x)
CLOSE 1
e=0:OPEN "SCRN:" FOR OUTPUT AS 1:note "open"+STR$(e)
e=0:x=-9:x=EOF(1):note "eof"+STR$(e)+STR$(x)
CLOSE 1
note "closed"
e=0:CLEAR ,40000:note "clear"+STR$(e)
OPEN "dev2.out" FOR APPEND AS #9:PRINT #9,"fre";FRE(0):CLOSE #9
e=0:WIDTH "SCRN:",40:note "width scrn"+STR$(e)
SYSTEM
