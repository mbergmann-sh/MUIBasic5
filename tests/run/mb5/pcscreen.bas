' The text screen of a PC: SCREEN 0 and what belongs to it. When the program
' ends the tests get all that stands on the screen.
SCREEN 0
ON ERROR GOTO trap
DIM SHARED errors$
LOCATE 26, 1                          ' too deep: error 5
LOCATE 1, 81
WIDTH 80, 30
WIDTH 80, 43
LOCATE 43, 1: PRINT "last line of 43"; 
WIDTH 80, 25                          ' clears the screen
LOCATE 43, 1
PRINT "errors:"; errors$
LOCATE 3, 5: PRINT "column 5"; CSRLIN; POS(0)
LOCATE , 7: PRINT "column 7"          ' the line stays
LOCATE 6
PRINT "line 6"
COLOR 14, 1
LOCATE 8, 1: PRINT CHR$(201); STRING$(3, 205); CHR$(187); CHR$(1); "!"
PRINT SCREEN(8, 1); SCREEN(8, 2); SCREEN(8, 1, 1); SCREEN(20, 1); SCREEN(20, 1, 1)
COLOR 31: PRINT "x";: PRINT SCREEN(CSRLIN, 1, 1)
COLOR 7, 0
LOCATE 11, 75: PRINT "abcdef"         ' fits
LOCATE 12, 75: PRINT "abcdefgh"       ' goes on in the next line
LOCATE 14, 1: PRINT STRING$(80, "-")
PRINT 1, 2, 3
SOUND 30000, 1: SOUND 440, .5: SOUND 32000, 100: SOUND 440, 0
SOUND 20, 1                           ' too low
LOCATE 25, 1: PRINT "bottom";
LOCATE 24, 1: PRINT "moves up"
PRINT "end";
LOCATE 20, 1: PRINT errors$
SCREEN 99
LOCATE 21, 1: PRINT errors$; SCREEN(26, 1)
PRINT errors$; SCREEN(1, 1) = 32
LOCATE 25, 75: PRINT "corner";          ' stays; the next character moves all up
PRINT "!";
CALL again: CALL again
REDIM a(2): a(1) = 5: REDIM a(3): PRINT a(1); UBOUND(a);
END
SUB again STATIC
  DIM kept(1 TO 3)                    ' in QBasic no error the second time
  kept(2) = kept(2) + 1: PRINT kept(2);
END SUB
trap:
errors$ = errors$ + STR$(ERR)
RESUME NEXT
