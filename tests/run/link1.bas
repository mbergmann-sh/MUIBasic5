REM CHAIN and COMMON between compiled programs: link1 to link4
COMMON a%,b,c#,d&,t$,f(),g$(),h%()
OPTION BASE 1
OPEN "link.out" FOR OUTPUT AS #1
DIM f(3),g$(2,2),h%(20)
a%=7:b=1.5:c#=1/3#:d&=100000&:t$="te"+"xt":lost=9
FOR i%=1 TO 20:h%(i%)=i%*i%:NEXT
f(1)=.5:f(3)=3.5:g$(1,2)="one,two":g$(2,2)="constant"
ON ERROR GOTO bad
CHAIN "nothere.bas"
PRINT #1,"behind the error"
CHAIN "link2.bas"
bad:
PRINT #1,"error";ERR
RESUME NEXT
