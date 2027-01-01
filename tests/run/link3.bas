PRINT #1,"link3";a%;b;c#;d&;t$;u$;v;lost
FOR i%=0 TO 5:PRINT #1,h%(i%);:NEXT
PRINT #1,z%(3,2);z%(1,1);f(1);f(3);g$(2,2)
ON ERROR GOTO bad
q%=z%(3)
q%=f(4)
ON ERROR GOTO 0
p h%()
ERASE f
f(4)=4:PRINT #1,f(4);f(3)
n%=n%+1
CHAIN "link4.bas",200,ALL
SUB p(y%(1)) STATIC
y%(2)=22
PRINT #1,"sub";y%(1);y%(2);UBOUND(y%)
END SUB
bad:
PRINT #1,"error";ERR
RESUME NEXT
