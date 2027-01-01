' Limits of POKE and PEEK. Odd addresses come last.
ON ERROR GOTO fail
OPEN "pokes.out" FOR OUTPUT AS #1
DIM f%(3)
a&=VARPTR(f%(0))
POKE a&,255:PRINT #1,"255";e%;f%(0):e%=0
POKE a&,256:PRINT #1,"256";e%;f%(0):e%=0
POKE a&,-1:PRINT #1,"-1";e%;f%(0):e%=0
POKEW a&,65535&:PRINT #1,"65535";e%;f%(0):e%=0
POKEW a&,65536&:PRINT #1,"65536";e%;f%(0):e%=0
POKEW a&,-65536&:PRINT #1,"-65536";e%;f%(0):e%=0
POKEW a&,-32769&:PRINT #1,"-32769";e%;f%(0):e%=0
POKEL a&,3E9:PRINT #1,"3E9";e%;f%(0):e%=0
POKEW a&,2.5:PRINT #1,"2.5";e%;f%(0):e%=0
PRINT #1,"VARPTR";PEEKW(VARPTR(new.one%));e%:e%=0
a$="abc":PRINT #1,"descriptor";PEEK(VARPTR(a$));PEEK(VARPTR(a$)+1);SADD(a$)-PEEKL(VARPTR(a$)+2);e%:e%=0
CLOSE #1:OPEN "pokes2.out" FOR OUTPUT AS #1
x=PEEKW(a&+1):PRINT #1,"PEEKW odd";e%:e%=0:CLOSE #1:OPEN "pokes2.out" FOR APPEND AS #1
x=PEEKL(a&+1):PRINT #1,"PEEKL odd";e%:e%=0:CLOSE #1:OPEN "pokes2.out" FOR APPEND AS #1
POKEW a&+1,1:PRINT #1,"POKEW odd";e%:e%=0:CLOSE #1:OPEN "pokes2.out" FOR APPEND AS #1
POKEL a&+1,1:PRINT #1,"POKEL odd";e%:e%=0
CLOSE #1
SYSTEM
fail:e%=ERR:RESUME NEXT
