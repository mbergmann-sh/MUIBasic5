' Test for the converter: ÑîÅ …Õª €
DEFINT A-Z
DECLARE SUB Show (A$, B)
DECLARE SUB Beeps ()
DECLARE FUNCTION Twice% (N)
'$INCLUDE: 'other.bi'
TYPE Thing
  Area AS INTEGER
  Menu AS STRING * 4
END TYPE
DIM One AS Thing, Window1
Mouse = 3: Mouse1 = 4                 ' Mouse is a word of MUIBasic5, Mouse1 is taken
Pattern$ = "≥Mouse≥": One.Area = 7: One.Menu = "abcdef"
IF Mouse = 3 THEN Show Pattern$, Mouse ELSE Beeps
IF Mouse = 4 THEN Show Pattern$, Mouse ELSE Beeps: PRINT "both"
IF Mouse = 3 THEN Beeps
IF Mouse = 3 THEN Object = 5: PRINT Object
DEF SEG = 0
IF Mouse = 3 THEN POKE 1047, 0
Key1 = PEEK(1047 + (2 * 3)) + 1: PRINT Key1
PRINT One.Area; One.Menu; Mouse1; _
      Twice%(Mouse)
READ A$, B$: PRINT A$; "/"; B$
DATA Mouse, "{x}" : ' menu
REM Wave é
IF INKEY$ = CHR$(0) + "H" THEN PLAY "c"
100 Show "end", 1
END
SUB Beeps
  PRINT "beeps"
END SUB
SUB Show (A$, B)
  PRINT A$; B
END SUB
FUNCTION Twice% (N)
  Twice% = 2 * N
END FUNCTION
