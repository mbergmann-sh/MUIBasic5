REM Strings and arrays at an address, and SIZE (ACE)
STRING buf$ SIZE 12
ADDRESS a, m
a = @buf$
buf$ = "Hello"
PRINT buf$; LEN(buf$); PEEK(a); PEEK(a + 5)
POKE a, 74 : POKE a + 5, 33 : POKE a + 6, 0
PRINT buf$; " "; buf$ + buf$
buf$ = "longer than the place"
PRINT buf$; LEN(buf$); SADD(buf$) = a; VARPTR(buf$) = a
STRING small SIZE 4
small = "abcdef" : PRINT small
DIM names$(2) SIZE 5
names$(1) = "abcdefgh" : PRINT names$(1); "|"; names$(2); "|"
REM a string that is somewhere else
m = ALLOC(64)
STRING there ADDRESS m
there = "Workbench"
PRINT there; PEEK(m); PEEK(m + 8); PEEK(m + 9)
POKE m + 4, 0
PRINT there; LEN(there)
REM strings one behind the other
DIM list$(3) SIZE 16 ADDRESS m
list$(0) = "zero" : list$(1) = "a text that is too long" : list$(3) = "three"
PRINT list$(0); "|"; list$(1); "|"; list$(2); "|"; list$(3); "|"; there
PRINT @list$(1) - m; @list$ = m
REM what statements change comes back
MID$(buf$, 1, 2) = "XY" : PRINT buf$
SWAP buf$, small : PRINT buf$; "|"; small; "|"
LSET buf$ = "q" : PRINT buf$; "|"
READ buf$, list$(2), small : PRINT buf$; "|"; list$(2); "|"; small
DATA one, two and more, three
OPEN "O", #1, "address.tmp"
PRINT #1, "first line, long enough" : PRINT #1, "x,y"
CLOSE #1
OPEN "I", #1, "address.tmp"
LINE INPUT #1, buf$ : INPUT #1, small, list$(0)
CLOSE #1 : KILL "address.tmp"
PRINT buf$; "|"; small; "|"; list$(0)
REM members of a structure
STRUCT Rec
  STRING nam SIZE 8
  SHORTINT n
END STRUCT
DECLARE STRUCT Rec r
READ r->nam, r->n : PRINT r->nam; r->n
DATA Commodore, 77
REM arrays of numbers
ADDRESS n
n = ALLOC(80)
DIM words%(9) ADDRESS n
FOR i% = 0 TO 9 : words%(i%) = i% * i% : NEXT
DIM longs&(4) ADDRESS n + 40
longs&(4) = 123456 : words%(0) = -5
PRINT words%(9); words%(0); longs&(4); longs&(0); @words%(3) - n
DIM words%(3) ADDRESS n + 4
PRINT words%(0); words%(3); UBOUND(words%)
REM the last index runs fastest
DIM grid%(1, 2) ADDRESS n
grid%(0, 1) = 1 : grid%(1, 0) = 3
PRINT @grid%(0, 1) - @grid%(0, 0); @grid%(1, 0) - @grid%(0, 0); UBOUND(grid%, 1); UBOUND(grid%, 2)
REM in a SUB
fill(m, 2)
fill(m, 3)
PRINT list$(2); "|"; list$(3); "|"
PRINT twice$("ab"); twice$("cde")
ON ERROR GOTO wrong
DIM bad%(3) ADDRESS 0
PRINT "on"
END
wrong:
PRINT "error"; ERR
RESUME NEXT

SUB fill(ADDRESS where, SHORTINT k)
  DIM v$(3) SIZE 16 ADDRESS where
  STRING own$
  PRINT "["; own$; "]";
  own$ = "x" : PRINT PEEK(@own$)
  v$(k) = "number" + STR$(k)
END SUB

SUB STRING twice(STRING t)
  POKE @t, 65
  twice = t + t
END SUB
