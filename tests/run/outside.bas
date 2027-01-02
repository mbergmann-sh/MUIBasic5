' Libraries of AmigaOS and machine code; see tests/run/library.py.
DECLARE FUNCTION AvailMem&() LIBRARY
DECLARE FUNCTION AllocMem&() LIBRARY
DECLARE FUNCTION FindTask&() LIBRARY
DECLARE FUNCTION FindTask%() LIBRARY
DEFLNG a-z
DIM c%(10)
OPEN "outside.out" FOR OUTPUT AS #1
LIBRARY "exec.library":LIBRARY "dos.library"
PRINT #1,"memory";AvailMem&(0)>10000
m=AllocMem&(100,65537&):PRINT #1,"got";m<>0;PEEKL(m);PEEKL(m+96)
a$="Hello, library"
CALL CopyMem(SADD(a$),m,LEN(a$))
b$="":FOR i=0 TO LEN(a$)-1:b$=b$+CHR$(PEEK(m+i)):NEXT:PRINT #1,b$
FreeMem m,100
t=FindTask&(0):PRINT #1,"task";t=PEEKL(PEEKL(4)+276);(t AND 65535&)=(FindTask%(0) AND 65535&)
FOR i=0 TO 4:READ c%(i):NEXT
DATA &H206F,4,&H20AF,8,&H4E75
r=0:a=VARPTR(c%(0)):CALL a(VARPTR(r),1234567&):PRINT #1,"code";r
a VARPTR(r),-5:PRINT #1,"again";r
s!=a:CALL s!(VARPTR(r),8):PRINT #1,"single";r
d#=a:CALL d#(VARPTR(r),9):PRINT #1,"double";r
' changes d2, d5, d7, a2, a5 and a6, and removes an argument itself
FOR i=0 TO 8:READ c%(i):NEXT
DATA &H7401,&H7A02,&H7E03,&H2448,&H2A48,&H2C48,&H265F,&H588F,&H4ED3
x=77:y#=1.5:CALL a(1,2,3):PRINT #1,"registers";x;y#
n=0:FOR i=1 TO 1000:n=n+1:CALL a(i,n,1):NEXT:PRINT #1,"often";n
LIBRARY CLOSE
CLOSE #1
