REM $DIALECT MB5
' All characters and colours of a PC, the cursor and the keys.
SCREEN 0
FOR i = 0 TO 255
  LOCATE 2 + i \ 32, 4 + (i MOD 32) * 2
  IF i <> 7 AND (i < 9 OR i > 13) AND (i < 28 OR i > 31) THEN PRINT CHR$(i);
NEXT
FOR b = 0 TO 7
  FOR f = 0 TO 15
    COLOR f, b: LOCATE 11 + b, 4 + f * 4: PRINT f;
  NEXT
NEXT
COLOR 7, 0
LOCATE 20, 4: PRINT "Press Q, arrow up, F1: ";
LOCATE , , 1
OPEN "keys.out" FOR OUTPUT AS #1
k$ = INPUT$(1): PRINT #1, k$
DO: k$ = INKEY$: LOOP UNTIL LEN(k$)
PRINT #1, LEN(k$); ASC(k$); ASC(MID$(k$, 2))
DO: k$ = INKEY$: LOOP UNTIL LEN(k$)
PRINT #1, LEN(k$); ASC(k$); ASC(MID$(k$, 2))
LINE INPUT a$
PRINT #1, a$; SCREEN(20, 27); SCREEN(20, 28); CSRLIN
t = TIMER
FOR i = 1 TO 10: SOUND 30000, 2: NEXT
t = TIMER - t
PRINT #1, t > .9 AND t < 1.3
CLOSE #1
WIDTH 80, 50
FOR i = 1 TO 60: PRINT "line"; i: NEXT
LOCATE 50, 60: PRINT "line 50, column 60";
