REM limits and details of numbers
ON ERROR GOTO fail
OPEN "maths.out" FOR OUTPUT AS #1
FOR x=1000 TO 500000! STEP 1000
y=SIN(x)
IF bad THEN PRINT #1,"sin up to";x-1000:x=500001!
NEXT
bad=0
FOR x#=1000 TO 500000# STEP 1000
y#=SIN(x#)
IF bad THEN PRINT #1,"sin# up to";x#-1000:x#=500001#
NEXT
bad=0
PRINT #1,"cos";COS(100000!)
PRINT #1,"tan";TAN(100000!)
x=1:n=0
WHILE x>0 AND n<200:y=x:x=x/2:n=n+1:WEND
PRINT #1,"single";n;y
x#=1:n=0
WHILE x#>0 AND n<1200:y#=x#:x#=x#/2:n=n+1:WEND
PRINT #1,"double";n;y#
PRINT #1,"rnd";RND;RND;RND(1);RND(0);RND(0)
PRINT #1,RND(-1);RND(-1);RND;RND(-2)
RANDOMIZE 5:PRINT #1,RND;RND
RANDOMIZE 5:PRINT #1,RND;RND
PRINT #1,"exp";EXP(-100);EXP(-800#);EXP(0);EXP(10);EXP(.5)
PRINT #1,"log";LOG(2);LOG(.5);LOG(1E10);LOG(2#)
x=RND:PRINT #1,x
PRINT #1,"sqr";SQR(3);SQR(100000);SQR(.01);SQR(10#)
PRINT #1,"atn";ATN(2);ATN(100);ATN(-.5)
PRINT #1,"pow";2^.5;3^3;10^5;1.5^2.5;2^-3;10^-3;2%^3%;100000^2
PRINT #1,"types";LEN(STR$(1/3));LEN(STR$(1#/3));LEN(STR$(SIN(1%)))
PRINT #1,"abs";ABS(-5%);ABS(-100000);SGN(0);SGN(-1E-10)
CLOSE #1
SYSTEM
fail:
bad=1
PRINT #1," error";ERR
RESUME NEXT
