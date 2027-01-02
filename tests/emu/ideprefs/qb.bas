REM $DIALECT QBASIC
DEF SEG = 0
DIM n AS INTEGER
handle = 2
OPEN "T:ideqb.txt" FOR OUTPUT AS #1
FOR n = 1 TO 3
  PRINT #1, n * _
    handle
NEXT
CLOSE
x$ = 5
