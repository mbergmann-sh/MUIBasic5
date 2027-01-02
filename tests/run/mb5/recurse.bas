' FUNCTION, SUBs that call themselves, variables that are new in every call
DEFINT A-Z
DECLARE FUNCTION Fact# (n)
DECLARE FUNCTION Fib (n)
DECLARE SUB QuickSort (a(), Low, High)
CONST LAST = 20
TYPE Pair
  a AS INTEGER
  b AS STRING * 2
END TYPE
DIM SHARED depth, calls
DIM v(1 TO LAST), p AS Pair
PRINT Fact#(5); Fact(10); Fib(15); calls
PRINT Twice$("ab"); Twice("cd"); LEN(Twice$(Twice$("xyz")))
PRINT Answer; Answer * 2; Answer% + 1
FOR i = 1 TO LAST: v(i) = (i * 7) MOD 23: NEXT
QuickSort v(), 1, LAST
FOR i = 1 TO LAST: PRINT v(i);: NEXT: PRINT
' by reference, also through several calls
x = 1
Down x, 3
PRINT "x"; x
y = 5: PRINT Add(y, 2); y: PRINT Add((y), 2); y
' locals are new in every call, those of STATIC are not
FOR i = 1 TO 3: Fresh: Keep: NEXT
' a function in an index, in an argument, on both sides
DIM w(5)
w(Add((1), 1)) = Add((2), Fib(5)): PRINT w(2)
w(Twist(1)) = Twist(2) + Twist(1): PRINT w(1); w(2)
p.a = 4: p.b = "zz": Change p: PRINT p.a; p.b
' arrays in a SUB that calls itself
Nest 1
' errors inside
ON ERROR GOTO handler
PRINT "before"; Bad(3); "behind"
PRINT 1 + Bad(3) * 2
PRINT "deep"; depth
Forever
PRINT "stopped"
END
handler: PRINT "error"; ERR: RESUME NEXT

FUNCTION Fact# (n)
  IF n <= 1 THEN Fact# = 1 ELSE Fact# = n * Fact#(n - 1)
END FUNCTION

FUNCTION Fib (n) STATIC
  calls = calls + 1
  IF n < 2 THEN
    Fib = n
  ELSE
    Fib = Fib(n - 1) + Fib(n - 2)
  END IF
END FUNCTION

FUNCTION Twice$ (t AS STRING)
  Twice$ = t + t
END FUNCTION

FUNCTION Answer
  Answer = 42
  EXIT FUNCTION
  Answer = 0
END FUNCTION

FUNCTION Add (a, b)
  a = a + b
  Add = a
END FUNCTION

FUNCTION Twist (n)
  DIM t(3)
  t(n) = n
  IF n > 1 THEN t(n) = t(n) + Twist(n - 1)
  Twist = t(n)
END FUNCTION

SUB QuickSort (a(), Low, High)
  IF Low < High THEN
    pivot = a((Low + High) \ 2)
    i = Low: j = High
    DO
      DO WHILE a(i) < pivot: i = i + 1: LOOP
      DO WHILE a(j) > pivot: j = j - 1: LOOP
      IF i <= j THEN SWAP a(i), a(j): i = i + 1: j = j - 1
    LOOP UNTIL i > j
    QuickSort a(), Low, j
    QuickSort a(), i, High
  END IF
END SUB

' every level has its own n, all of them the same number
SUB Down (number, n)
  own = n
  IF n > 0 THEN number = number * 2: Down number, n - 1
  Other number
  PRINT own; n; number
END SUB

SUB Other (q)
  IF q < 100 THEN q = q + 1
END SUB

SUB Fresh
  n = n + 1: t$ = t$ + "x"
  STATIC k
  k = k + 1
  PRINT n; t$; k;
END SUB

SUB Keep STATIC
  n = n + 1: t$ = t$ + "x"
  PRINT n; t$
END SUB

SUB Change (r AS Pair)
  DIM s AS Pair
  s = r: s.a = s.a + 1: r = s: r.b = "q"
END SUB

SUB Nest (n)
  DIM a(n) AS STRING
  a(n) = STRING$(n, "*")
  IF n < 4 THEN Nest n + 1
  PRINT n; a(n); UBOUND(a);
  IF n = 1 THEN PRINT
END SUB

FUNCTION Bad (n)
  Bad = n
  IF n > 1 THEN Bad = Bad(n - 1) + 1
  IF n = 2 THEN PRINT 1 \ 0
END FUNCTION

SUB Forever
  Forever
END SUB
