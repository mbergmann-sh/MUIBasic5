' Graphics on the screen of a PC: shapes, pictures as QBasic has them, errors
DEFINT A-Z
DIM p&(20), q%(40), big&(200), few&(1), pal&(15)
OPEN "pcdraw.tmp" FOR OUTPUT AS #1
SCREEN 9
PRINT #1, POINT(0, 0); POINT(-1, 0); POINT(640, 0); POINT(639, 349)
PSET (10, 10), 14: PSET STEP(2, 0), 5: PRESET (10, 10)
PRINT #1, POINT(10, 10); POINT(12, 10)
' a picture as a program has it in DATA: 6 x 7 dots, colour 14
FOR i = 0 TO 8: READ p&(i): NEXT
DATA 458758,202116096,471604224,943208448,943208448,943208448,471604224,202116096,0
PUT (100, 100), p&, PSET
FOR y = 100 TO 106
  a$ = ""
  FOR x = 100 TO 105: a$ = a$ + HEX$(POINT(x, y)): NEXT
  PRINT #1, a$
NEXT
PUT (100, 100), p&
PRINT #1, POINT(104, 100); POINT(102, 103)
' and back: the same numbers, in & and in %
PUT (100, 100), p&, PSET
GET (100, 100)-(105, 106), big&
e = 0: FOR i = 0 TO 7: e = e - (big&(i) <> p&(i)): NEXT: PRINT #1, "other"; e
GET (100, 100)-STEP(5, 6), q%(2)
PRINT #1, q%(2); q%(3); q%(4); q%(5); q%(6)
' what PUT does with colour 14 on colour 3
LINE (200, 100)-(220, 120), 3, BF
PUT (200, 100), p&, AND: PUT (208, 100), p&, OR: PUT (200, 110), p&, XOR
PUT (208, 110), p&, PRESET
PRINT #1, POINT(204, 100); POINT(200, 100); POINT(212, 100); POINT(208, 100);
PRINT #1, POINT(204, 110); POINT(200, 110); POINT(212, 110); POINT(208, 110)
' shapes: a circle is round, 4/3 * 350/640 = .73
CIRCLE (300, 200), 40, 12
PRINT #1, POINT(340, 200); POINT(260, 200); POINT(300, 229); POINT(300, 171); POINT(300, 200)
PAINT (300, 200), 2, 12
PRINT #1, POINT(300, 200); POINT(339, 200); POINT(341, 200)
CIRCLE (400, 200), 40, 12, , , 2
PRINT #1, POINT(420, 200); POINT(400, 240); POINT(440, 200)
CIRCLE (500, 200), 40, 12, 0, 1.5708
PRINT #1, POINT(540, 200); POINT(500, 171); POINT(460, 200); POINT(500, 229)
LINE (10, 200)-(20, 210), 9, B: LINE -(30, 210), 4
PRINT #1, POINT(10, 205); POINT(15, 205); POINT(20, 210); POINT(30, 210)
LINE (-10, 300)-(700, 300), 6: PRINT #1, POINT(0, 300); POINT(639, 300)
' CLS 2 only between the lines of VIEW PRINT, 14 dots each
VIEW PRINT 9 TO 24: CLS 2
PRINT #1, POINT(104, 100); POINT(204, 110); POINT(12, 10); POINT(300, 200)
VIEW PRINT
' errors
ON ERROR GOTO wrong
GET (0, 0)-(20, 20), few&
PUT (636, 0), p&, PSET
PUT (-1, 0), p&, PSET
PSET (1, 1), 16
PALETTE 4, 64
PALETTE 16, 0
PALETTE 4, 0
PALETTE 4, -1
PALETTE USING pal&
PALETTE USING pal&(1)
PALETTE
SCREEN 1
COLOR 1, 0
LINE (0, 0)-(3, 0), 2: GET (0, 0)-(4, 0), q%: PRINT #1, q%(0); q%(1); q%(2)
PSET (0, 0), 4
SCREEN 13: PSET (1, 1), 200: GET (0, 0)-(1, 1), q%
PRINT #1, q%(0); q%(1); q%(2); HEX$(q%(3))
SCREEN 0
PSET (1, 1), 1
PRINT #1, "errors"; n
CLOSE
OPEN "pcdraw.tmp" FOR INPUT AS #1
VIEW PRINT 1 TO 25
WIDTH 80, 50
WHILE NOT EOF(1): LINE INPUT #1, a$: PRINT a$: WEND
CLOSE : KILL "pcdraw.tmp"
END
wrong: n = n + 1: PRINT #1, "error"; ERR; n: RESUME NEXT
