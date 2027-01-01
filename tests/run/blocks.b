REM CONST, EXIT, REPEAT and CASE of ACE
CONST max = 5, low = -2, half = .5
CONST big = 100000
PRINT max; low; half; big; max+low
FOR i=1 TO max
  IF i=3 THEN EXIT FOR
  PRINT i;
NEXT
PRINT "left at"; i
FOR i=1 TO 3
  FOR j=1 TO 100
    IF j>i THEN EXIT FOR
    PRINT j;
  NEXT
NEXT
PRINT "inner only"
n=0
WHILE -1
  n=n+1
  FOR i=1 TO 9
    IF n=4 THEN EXIT WHILE
  NEXT
WEND
PRINT "while"; n; i
REPEAT
  n=n-1
  IF n=1 THEN EXIT REPEAT
UNTIL n<0
PRINT "repeat"; n
REPEAT
  n=n+1
UNTIL n>0
PRINT "once"; n
FOR i=1 TO 4
  CASE
    i=1 : PRINT "one";
    i<3 : PRINT "two"; : PRINT "!";
    i=3 : IF n=2 THEN PRINT "three"; ELSE PRINT "never";
  END CASE
  PRINT "/";
NEXT
PRINT
FOR i=1 TO 3
  CASE
    i=2 : EXIT FOR
  END CASE
NEXT
PRINT "case left at"; i
SUB show(x)
  PRINT x; max
END SUB
show(max)
SUB hidden(max)
  PRINT max
END SUB
hidden(7)
REM arguments take the type of the parameter
SUB types(SHORTINT a, LONGINT b, c$)
  PRINT a; b; c$
END SUB
x=3 : y=70000
types(x, y, "text")
types(4, 5.2, "more")
REM names with a type in front of them
SHORTINT count
LONGINT total, biggest = 70000
STRING title = "text"
SINGLE part
count=2.6 : total=count+biggest : part=.5
PRINT count; total; part; title
DIM SHORTINT few(3)
few(2)=7.9
PRINT few(2)
SUB typed(x)
  SHARED total
  LONGINT count
  count=100000 : total=total+1 : x=9
  PRINT count; total
END SUB
typed(part)
PRINT count; total; part
