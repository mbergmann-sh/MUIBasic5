' Many values of the mathematical functions, all digits of their sums. Has to
' give the same on every processor.
OPEN "functions.out" FOR OUTPUT AS #1
DEFDBL a-z
DEFINT i
FOR i=1 TO 3000:x=i*1.37#-2000:a=a+SIN(x):b=b+COS(x):c=c+ATN(x):NEXT
PRINT #1,"sin";a:PRINT #1,"cos";b:PRINT #1,"atn";c
FOR i=1 TO 1500:x=i*.917#:d=d+TAN(x):e=e+LOG(x):f=f+SQR(x):NEXT
PRINT #1,"tan";d:PRINT #1,"log";e:PRINT #1,"sqr";f
FOR i=-700 TO 700 STEP 7:g=g+EXP(i/10#):h=h+(1.01#+i/2000#)^(i/9#):NEXT
PRINT #1,"exp";g:PRINT #1,"power";h
x=0:FOR i=1 TO 3000:x=x+SIN(i)*SQR(i):NEXT
PRINT #1,"single";x;LOG(10#);EXP(1#);4#*ATN(1#)
FOR i=1 TO 3000:IF ABS(SIN(i))>1 OR ABS(SQR(i)^2-i)>.01 THEN PRINT #1,"bad";i;SIN(i);SQR(i)
NEXT
CLOSE #1
