REM SCREEN with the modes of ACE, windows with their borders in the rectangle
OPEN "O",#1,"acescreen.out"
SUB show(SHORTINT m, SHORTINT w, SHORTINT h, SHORTINT d)
  SHORTINT i
  SCREEN 9,w,h,d,m
  IF ERR <> 0 THEN
    PRINT #1,"mode"; m; "does not open"
    EXIT SUB
  END IF
  WINDOW 16,,(0,10)-(w,h),32,9
  PRINT #1,"mode"; m; ERR; WINDOW(2); WINDOW(3); WINDOW(6)
  FOR i = 0 TO 255
    IF i <= WINDOW(6) THEN LINE (i,20)-(i,60),i
  NEXT
  PALETTE 1,1,.5,0
  PRINT "mode"; m
  COLOR 0,128,255 : PRINT "blue"; ERR
  COLOR 255,0,0 : PRINT "red"
  SLEEP FOR 1.5
  WINDOW CLOSE 16
  SCREEN CLOSE 9
END SUB
show(5,320,200,6)
show(6,320,200,6)
show(7,320,200,8)
show(8,640,200,8)
show(9,1280,200,4)
show(10,320,200,8)
show(11,640,200,8)
show(12,1280,200,8)
show(13,640,480,8)
show(13,640,480,16)
show(13,640,480,24)
SCREEN 1,0,0,0,13
PRINT #1,"like the Workbench"; ERR; SCREEN(1) <> 0
SCREEN CLOSE 1
SCREEN 1,320,200,2,1
WINDOW 2,"whole screen",(0,0)-(320,200),15,1
PRINT #1,"whole screen"; ERR
SLEEP FOR 1
WINDOW 2,"too large",(0,0)-(330,200),15,1
PRINT #1,"too large"; ERR
WINDOW CLOSE 2
SCREEN CLOSE 1
WINDOW 1,"Workbench",(10,20)-(300,120),31
COLOR 255,0,0 : PRINT "red" : COLOR 0,160,0 : PRINT "green"
PRINT #1,"end"; ERR
CLOSE #1
SLEEP FOR 3
WINDOW CLOSE 1
