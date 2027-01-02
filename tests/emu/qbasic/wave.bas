' A wave, as somebody could have written it for QBasic
DEF SEG = 0: POKE 1047, 0
SCREEN 9
VIEW (20, 10)-(620, 300), 1, 15
WINDOW (0, -1.1)-(6.2832, 1.1)
Style% = &HFF00
LINE (0, 0)-(6.2832, 0), 7, , Style%
PSET (0, 0)
FOR X = 0 TO 6.28 STEP .02
  LINE -(X, SIN(3 * X)), 14
NEXT X
PAINT (.5, .3), CHR$(&HC3) + CHR$(&H3C) + CHR$(&HFF) + CHR$(&H3C), 14
WINDOW
DRAW "C12 BM300,60 TA30 U20 R30 D20 L30 BE5 P10,12 TA0"
FOR I = 1 TO 20000: NEXT I
LOCATE 24, 1: PRINT "Press a key";
DO: LOOP WHILE INKEY$ = ""
