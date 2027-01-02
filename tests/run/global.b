REM GLOBAL and COMMON: every SUB knows them, without SHARED (ACE)
GLOBAL LONGINT counter, big
GLOBAL STRING who$
GLOBAL x
COMMON SINGLE factor
counter = 5 : big = 100000
who$ = "ACE" : factor = 1.5 : x = 2
DECLARE SUB show
bump(3)
bump(4)
show
PRINT counter; big; who$; factor; x

SUB bump(SHORTINT n)
  counter = counter + n
  big = big * 2
  who$ = who$ + "!"
  factor = factor + 1
  other = other + 1          ' this one is its own
  PRINT n; other
END SUB

SUB show
  PRINT counter; big; who$; factor; x; other
  x = 7
END SUB
REM HANDLE of a file that is open, and of others
OPEN "O",#1,"global.tmp"
PRINT #1, "ABC"
PRINT HANDLE(1) <> 0; HANDLE(2); HANDLE(0); HANDLE(300)
CLOSE #1
PRINT HANDLE(1)
KILL "global.tmp"
