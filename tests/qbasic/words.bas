' Test for the converter: „” ÉÍ» Û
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
Pattern$ = "³Mouse³": One.Area = 7: One.Menu = "abcdef"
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
REM Wave Ž
IF INKEY$ = CHR$(0) + "H" THEN BLOAD "c"
t# = TIMER: FOR i# = 1 TO 1000: NEXT i#      ' waits
IF TIMER - t# > .05 AND TIMER - t# < .3 THEN PRINT "waited"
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