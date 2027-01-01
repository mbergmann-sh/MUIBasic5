COMMON a%,b,c#,d&,t$,f(),g$(),h%()
PRINT #1,"link2";a%;b;c#;d&;t$;lost
PRINT #1,LBOUND(h%);UBOUND(h%);LBOUND(g$,2);UBOUND(g$,2);g$(1,2);g$(2,2)
s%=0
FOR i%=1 TO 20:s%=s%+h%(i%):NEXT
PRINT #1,s%;f(1);f(2);f(3)
ON ERROR GOTO bad
x%=h%(0)
i%=21:h%(i%)=1
x=f(1,1)
ON ERROR GOTO 0
ERASE h%
DIM h%(5)
FOR i%=0 TO 5:h%(i%)=i%:NEXT
DIM z%(3,3):z%(3,2)=32:z%(1,1)=11
t$=t$+"2":u$="all":v=2.25
CHAIN "link3.bas",,ALL
bad:
PRINT #1,"error";ERR
RESUME NEXT
