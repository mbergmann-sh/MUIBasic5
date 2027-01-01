' DO ... LOOP and SELECT CASE of the dialect MB5
DEFINT a-z
n = 3
DO WHILE n > 0
  PRINT n;
  n = n - 1
LOOP
PRINT
DO UNTIL n = 2: n = n + 1: LOOP
PRINT "until"; n
DO
  n = n + 1
LOOP WHILE n < 5
PRINT "behind"; n
DO
  n = n - 1
LOOP UNTIL n
PRINT "any number"; n
DO WHILE n < 0
  PRINT "never"
LOOP
' EXIT DO leaves the nearest DO, also out of a FOR in it
DO
  FOR i = 1 TO 5
    IF i = 3 THEN EXIT DO
  NEXT
LOOP
PRINT "exit"; i
i = 0
DO
  i = i + 1
  j = 0
  DO
    j = j + 1
    IF j = i THEN EXIT DO
  LOOP
  PRINT i; j;
  IF i = 3 THEN EXIT DO
LOOP
PRINT
FOR i = -1 TO 11
  SELECT CASE i
  CASE 1
    PRINT " one";
  CASE 2, 3, 5
    PRINT " prime";
  CASE 6 TO 8, 10
    PRINT " range";
  CASE IS < 0, IS >= 11
    PRINT " out";
  CASE ELSE
    PRINT " else";
  END SELECT
NEXT
PRINT
' strings, nested, without ELSE, several statements in a line
w$ = "bee"
SELECT CASE w$ + ""
  CASE "a" TO "b": PRINT "a to b"
  CASE IS > "c": PRINT "c"
  CASE "bee": PRINT "bee": SELECT CASE LEN(w$): CASE 3: PRINT "three": END SELECT
END SELECT
SELECT CASE w$
CASE "x"
  PRINT "wrong"
END SELECT
x! = 2.5
SELECT CASE x!
CASE 2, 3: PRINT "rounded"
CASE 2.5: PRINT "exact"
END SELECT
' the value is taken once, the first CASE that fits counts
k = 1
SELECT CASE k
CASE 1
  k = 2
CASE 2
  PRINT "wrong"
CASE ELSE
  PRINT "wrong"
END SELECT
PRINT "k"; k
' errors inside and RESUME NEXT
ON ERROR GOTO handler
SELECT CASE 7
CASE 7
  PRINT 1 \ 0
  PRINT "next"
END SELECT
FOR i = 1 TO 2: SELECT CASE i: CASE 1: GOSUB s: END SELECT: NEXT
CALL first: second: END
s: PRINT "sub": RETURN
handler: PRINT "error"; ERR: RESUME NEXT
CONST MASK = "##.#", SAME = 1
SUB first STATIC
  CONST SAME = 2, W = 6
  DIM f AS STRING * W
  f = "x": PRINT USING MASK; SAME; : PRINT LEN(f)
END SUB
SUB second STATIC
  CONST W = 3 + SAME
  PRINT W; SAME
END SUB
