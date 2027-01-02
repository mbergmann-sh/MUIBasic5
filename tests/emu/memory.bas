' PEEK, POKE, VARPTR and SADD. Addresses are not printed: they change.
ON ERROR GOTO fail
OPEN "memory.out" FOR OUTPUT AS #1
DIM f%(3),g&(1),d#(1)
i%=258:l&=16909060:s=1.5:d#=-2
p&=VARPTR(i%):PRINT #1,PEEK(p&);PEEK(p&+1);PEEKW(p&)
p&=VARPTR(l&):FOR k%=0 TO 3:PRINT #1,PEEK(p&+k%);:NEXT:PRINT #1,PEEKW(p&+2);PEEKL(p&)
PRINT #1,HEX$(PEEKL(VARPTR(s)));" ";HEX$(PEEKL(VARPTR(d#)));PEEKL(VARPTR(d#)+4)
' elements lie one behind the other
FOR k%=0 TO 3:f%(k%)=k%*100-50:NEXT
p&=VARPTR(f%(0)):FOR k%=0 TO 3:PRINT #1,PEEKW(p&+k%*2);:NEXT
PRINT #1,VARPTR(f%(3))-p&;VARPTR(g&(1))-VARPTR(g&(0));VARPTR(d#(1))-VARPTR(d#(0))
' what is poked is seen in the variable, in a loop too
POKEW VARPTR(i%),-7:PRINT #1,i%
POKEW VARPTR(i%),65535&:PRINT #1,i%
POKEL VARPTR(l&),-123456:PRINT #1,l&
POKE VARPTR(l&)+3,255:PRINT #1,l&
POKEL VARPTR(s),1077936128:PRINT #1,s
n%=0:FOR k%=1 TO 5:POKEW VARPTR(n%),n%+k%:n%=n%+1:NEXT:PRINT #1,n%
POKEW p&+2,1234:PRINT #1,f%(1)
fresh%=5:PRINT #1,PEEKW(VARPTR(fresh%));PEEKW(VARPTR(unused%))
' texts end with 0 behind them if the program wants it
a$="Amiga"+CHR$(0):p&=SADD(a$)
FOR k%=0 TO 5:PRINT #1,PEEK(p&+k%);:NEXT:PRINT #1,
POKE p&,ASC("O"):PRINT #1,LEFT$(a$,5)
' several that are not in a variable at the same time
b$="two":p&=SADD("one"+b$):q&=SADD(b$+"one")
PRINT #1,CHR$(PEEK(p&));CHR$(PEEK(p&+3));CHR$(PEEK(q&));CHR$(PEEK(q&+3))
' parameters of a SUB are the variables of the caller
inc i%:PRINT #1,i%
' errors
x=PEEKW(VARPTR(i%)+1)
x=PEEKL(VARPTR(l&)+1)
POKEW VARPTR(i%)+1,1
POKEL VARPTR(l&)+1,1
x=PEEK(3E9)
' limits, measured with the original
POKE VARPTR(i%),256
POKE VARPTR(i%),-1
POKEW VARPTR(i%),65536&
POKEW VARPTR(i%),-65537&
PRINT #1,i%
PRINT #1,"end"
CLOSE #1
SYSTEM
fail:PRINT #1,"[";ERR;"]":RESUME NEXT
SUB inc(v%) STATIC
POKEW VARPTR(v%),PEEKW(VARPTR(v%))+11
END SUB
