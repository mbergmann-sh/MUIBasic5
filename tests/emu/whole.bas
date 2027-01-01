' Whole numbers at their limits: where the fast code of -O1 has to give up, and
' what it may not change before.
ON ERROR GOTO fail
OPEN "whole.out" FOR OUTPUT AS #1
DIM f%(20),g&(20),t%(3,3)
DIM v%(7),w&(7)
FOR i%=0 TO 7:READ v%(i%):NEXT
FOR i%=0 TO 7:READ w&(i%):NEXT
DATA 0,1,-1,7,-300,181,32767,-32768
DATA 0,1,-1,70000,-40000,32768,2147483647,-2147483648
' every operation with every pair; r% and r& keep their value after an error
FOR i%=0 TO 7:FOR k%=0 TO 7
a%=v%(i%):b%=v%(k%):r%=5:r&=5
PRINT #1,"%";a%;b%;
r%=a%+b%:PRINT #1,r%;:r%=a%-b%:PRINT #1,r%;:r%=a%*b%:PRINT #1,r%;
r%=a%\b%:PRINT #1,r%;:r%=a% MOD b%:PRINT #1,r%;
r&=a%+b%:PRINT #1,r&;:r&=a%*b%:PRINT #1,r&;:r&=a%-b%:PRINT #1,r&
r%=a% AND b%:PRINT #1,r%;:r%=a% OR b%:PRINT #1,r%;:r%=a% XOR b%:PRINT #1,r%;
r%=a% EQV b%:PRINT #1,r%;:r%=a% IMP b%:PRINT #1,r%;
r%=(a%<b%)+2*(a%=b%)+4*(a%>b%)+8*(a%<=b%)+16*(a%>=b%)+32*(a%<>b%):PRINT #1,r%
NEXT:NEXT
FOR i%=0 TO 7:FOR k%=0 TO 7
a&=w&(i%):b&=w&(k%):r%=5:r&=5
PRINT #1,"&";a&;b&;
r&=a&+b&:PRINT #1,r&;:r&=a&-b&:PRINT #1,r&;:r&=a&*b&:PRINT #1,r&;
r&=a&\b&:PRINT #1,r&;:r&=a& MOD b&:PRINT #1,r&;
r%=a&+b&:PRINT #1,r%;:r%=a&\b&:PRINT #1,r%
r&=a& AND b&:PRINT #1,r&;:r&=a& OR b&:PRINT #1,r&;:r&=a& XOR b&:PRINT #1,r&;
r&=a& EQV b&:PRINT #1,r&;:r&=a& IMP b&:PRINT #1,r&;
r%=(a&<b&)+2*(a&=b&)+4*(a&>b&)+8*(a&<=b&)+16*(a&>=b&)+32*(a&<>b&):PRINT #1,r%
NEXT:NEXT
FOR i%=0 TO 7:FOR k%=0 TO 7
a%=v%(i%):b&=w&(k%):r%=5:r&=5
r&=a%+b&:PRINT #1,r&;:r&=b&*a%:PRINT #1,r&;:r&=b&\a%:PRINT #1,r&;:r%=a%-b&:PRINT #1,r%
NEXT:NEXT
FOR i%=0 TO 7
r%=5:r%=-v%(i%):PRINT #1,r%;:r&=5:r&=-w&(i%):PRINT #1,r&;:r%=5:r%=NOT v%(i%):PRINT #1,r%;
r%=5:r%=NOT w&(i%):PRINT #1,r%;:r%=5:r%=w&(i%):PRINT #1,r%
IF v%(i%) THEN PRINT #1,"true"; ELSE PRINT #1,"false";
IF w&(i%)>v%(i%) THEN PRINT #1," larger" ELSE PRINT #1," not larger"
NEXT
' arrays: limits, negative index, two dimensions, an array nobody has dimensioned
f%(0)=1:f%(20)=2:f%(21)=3:f%(-1)=4:PRINT #1,f%(0);f%(20):r%=7:r%=f%(21):r%=f%(-1):PRINT #1,r%
g&(20)=70000:g&(3)=g&(20)+1:f%(4)=g&(20):PRINT #1,g&(3);f%(4)
k%=3:f%(k%+1)=f%(k%)+k%*k%:PRINT #1,f%(4)
n&=20:f%(n&)=-9:PRINT #1,f%(20):n&=100000:f%(n&)=1
FOR i%=0 TO 3:FOR k%=0 TO 3:t%(i%,k%)=i%*10+k%:NEXT:NEXT:PRINT #1,t%(2,3);t%(3,2)
u%(10)=6:PRINT #1,u%(10):u%(11)=6
' loops: both directions, steps in variables, not at all, up to the last number
FOR i%=5 TO 1:PRINT #1,"never":NEXT:PRINT #1,i%
FOR i%=5 TO 1 STEP -2:PRINT #1,i%;:NEXT:PRINT #1,i%
s%=3:e%=10:FOR i%=1 TO e% STEP s%:s%=1:e%=2:PRINT #1,i%;:NEXT:PRINT #1,i%
s%=-4:FOR i%=10 TO 1 STEP s%:PRINT #1,i%;:NEXT:PRINT #1,i%
FOR i&=99998 TO 100001:PRINT #1,i&;:NEXT:PRINT #1,i&
FOR i%=32765 TO 32767:PRINT #1,i%;:NEXT:PRINT #1,i%
FOR i%=1 TO 3:FOR k%=i% TO 3:n%=n%+i%*k%:NEXT k%,i%:PRINT #1,n%
FOR i%=1 TO 10:IF i%=4 THEN i%=8
PRINT #1,i%;:NEXT:PRINT #1,i%
i%=0:WHILE i%<5:i%=i%+1:IF i%=3 THEN skip
PRINT #1,i%;
skip:WEND:PRINT #1,
' variables of the caller, SWAP, the line of an error
p%=5:q&=6:addup p%,q&:PRINT #1,p%;q&
addup (p%),q&:PRINT #1,p%;q&
a%=1:b%=2:SWAP a%,b%:PRINT #1,a%;b%
change f%():PRINT #1,f%(1);f%(2)
1000 r%=32767:r%=r%+1
1010 r%=r%-1:PRINT #1,r%
CLOSE #1
SYSTEM
fail:PRINT #1,"[";ERR;ERL;"]";:RESUME NEXT
SUB addup(x%,y&) STATIC
x%=x%+1:y&=y&+x%:z%=z%+1:PRINT #1,"sub";x%;y&;z%
FOR x%=1 TO 3:y&=y&*2:NEXT
END SUB
SUB change(a%(1)) STATIC
a%(1)=a%(1)+5:a%(2)=a%(1)*2
END SUB
