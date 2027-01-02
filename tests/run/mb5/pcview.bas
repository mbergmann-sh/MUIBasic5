' VIEW, WINDOW, PMAP, POINT(n), DRAW, LINE with a style and PAINT with a pattern
OPEN "pcview.tmp" FOR OUTPUT AS #1
SCREEN 2
' the numbers of this part are in the manual of QuickBASIC 4.5, 5.6.2
WINDOW (-10, -30)-(-5, -10)
LINE (-9, -28)-(-6, -24)
PRINT #1, POINT(0); POINT(1); POINT(2); POINT(3)
x% = PMAP(-6, 0): y% = PMAP(-24, 1): u% = PMAP(x%, 2): v% = PMAP(y%, 3)
PRINT #1, x%; y%; u%; v%
PRINT #1, POINT(-9, -28); POINT(-6, -24); POINT(-6, -28)
' y grows downwards, and the order of the corners does not matter
WINDOW SCREEN (10, 20)-(0, 0)
PSET (10, 20): PSET (0, 0)
WINDOW
PRINT #1, POINT(639, 199); POINT(0, 0)
' PUT: after WINDOW the point is the lowest line
SCREEN 9
DIM p&(20), q&(20)
LINE (10, 10)-(13, 12), 4, BF: PSET (10, 10), 5
GET (10, 10)-(13, 12), p&
WINDOW (0, 0)-(639, 349)
PUT (100, 49), p&, PSET
WINDOW
PRINT #1, POINT(100, 298); POINT(103, 300); POINT(100, 301); POINT(100, 297)
' VIEW moves 0,0 and cuts off, VIEW SCREEN only cuts off
CLS
VIEW (150, 175)-(50, 60), 1, 2
PSET (10, 10), 14: PSET (-5, 10), 14: PSET (101, 10), 14
LINE (-20, 30)-(200, 30), 6: LINE (90, 100)-(200, 200), 7, BF
CIRCLE (100, 50), 20, 12
PRINT #1, POINT(10, 10); POINT(-1, 0); POINT(0, 0); POINT(0, 30); POINT(100, 115);
PRINT #1, POINT(80, 50); POINT(0); POINT(1)
VIEW
PRINT #1, POINT(60, 70); POINT(45, 70); POINT(49, 60); POINT(49, 90); POINT(150, 175);
PRINT #1, POINT(151, 175); POINT(170, 110)
VIEW SCREEN (50, 60)-(150, 175)
PSET (10, 10), 14: PSET (70, 70), 14
PRINT #1, POINT(70, 70); POINT(10, 10);
CLS
VIEW
PRINT #1, POINT(70, 70); POINT(49, 60)
' PAINT stays inside of VIEW
VIEW (0, 0)-(9, 9): PAINT (5, 5), 3, 15: VIEW
PRINT #1, POINT(9, 9); POINT(10, 9)
' GET and PUT only inside of VIEW
ON ERROR GOTO wrong
VIEW (10, 10)-(20, 20)
PUT (8, 8), p&, PSET: PUT (9, 0), p&, PSET: GET (0, 0)-(11, 1), p&
VIEW
' DRAW
CLS
DRAW "BM100,100 C14 U10 R5 D10 l5"
PRINT #1, POINT(100, 90); POINT(105, 95); POINT(103, 100); POINT(0); POINT(1)
DRAW "BE2 P4,14"
PRINT #1, POINT(104, 91); POINT(106, 91)
DRAW "BM200,100;NU10;NR10;S8 D4 M+3,-2 S4 BM-6,+4"
PRINT #1, POINT(200, 90); POINT(210, 100); POINT(200, 108); POINT(206, 104); POINT(0); POINT(1)
DRAW "BM300,100 A1 U20 A0 BM300,100 TA180 R10 TA0"
PRINT #1, POINT(290, 100); POINT(280, 100); POINT(0); POINT(1)
DRAW "BM400,100 C2 R0 C3 F3 G3 H3 E3"
PRINT #1, POINT(403, 103); POINT(400, 106); POINT(397, 103); POINT(400, 100)
DRAW "Q": DRAW "M5": DRAW "C16": DRAW "P1"
' a style begins with its highest bit
CLS
LINE (0, 0)-(15, 0), 5, , &HF0F1
LINE (0, 5)-(15, 9), 5, B, &HAAAA
FOR x = 0 TO 15: PRINT #1, HEX$(POINT(x, 0)); : NEXT: PRINT #1, ""
FOR x = 0 TO 15: PRINT #1, HEX$(POINT(x, 5)); : NEXT: PRINT #1, ""
' patterns of the manual, 5.8.2
SCREEN 2
t$ = CHR$(&H84) + CHR$(&HCC) + CHR$(&HB4) + CHR$(&H84) + CHR$(&H84) + CHR$(0)
CIRCLE (100, 60), 50: PAINT (100, 60), t$
FOR y = 60 TO 65
  FOR x = 96 TO 103: PRINT #1, HEX$(POINT(x, y)); : NEXT: PRINT #1, ""
NEXT
PRINT #1, POINT(160, 60)
SCREEN 1
LINE (10, 25)-(310, 150), 3, B
PAINT (160, 100), 2, 3
t$ = CHR$(&H55) + CHR$(&H55) + CHR$(&HAA) + CHR$(&HAA) + CHR$(&HFF) + CHR$(&H1B)
PAINT (160, 100), t$, , CHR$(&HAA)
FOR y = 60 TO 65
  FOR x = 20 TO 23: PRINT #1, HEX$(POINT(x, y)); : NEXT: PRINT #1, " ";
NEXT
PRINT #1, ""
SCREEN 8
LINE (50, 50)-(570, 150), 15, B
t$ = CHR$(&HC3) + CHR$(&H3C) + CHR$(&HFF) + CHR$(&H3C)
t$ = t$ + t$: t$ = t$ + CHR$(&H3C) + CHR$(&HC3) + CHR$(&HFF) + CHR$(&HC3)
COLOR 15: PAINT (320, 100), t$
FOR y = 60 TO 62
  FOR x = 64 TO 71: PRINT #1, HEX$(POINT(x, y)); : NEXT: PRINT #1, " ";
NEXT
PRINT #1, ""
PAINT (1, 1), "abc"
VIEW (0, 0)-(640, 10)
WINDOW (1, 1)-(1, 2)
x = POINT(4)
SCREEN 0
VIEW (0, 0)-(10, 10)
DRAW "U5"
x = PMAP(1, 0)
PRINT #1, "errors"; n
CLOSE
OPEN "pcview.tmp" FOR INPUT AS #1
WIDTH 80, 50
WHILE NOT EOF(1): LINE INPUT #1, a$: PRINT a$: WEND
CLOSE : KILL "pcview.tmp"
END
wrong: n = n + 1: PRINT #1, "error"; ERR; n: RESUME NEXT
