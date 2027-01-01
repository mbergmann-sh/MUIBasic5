' Shapes far larger than the window, like in the demo of the Extras disk. They once
' destroyed the list of free memory: then the screen cannot be opened.
DEFINT a-z
OPEN "area.out" FOR OUTPUT AS #1
WINDOW 2,"area",(20,20)-(280,95),15
DIM p(3):p(0)=-1:p(1)=-1:p(2)=-1:p(3)=-1
FOR k=1 TO 3
IF k=3 THEN PATTERN ,p
CLS:AREA (-400,-300):AREA (900,-300):AREA (130,1500):AREAFILL
PRINT #1,"all";POINT(0,0);POINT(260,0);POINT(0,75);POINT(260,75);POINT(130,40)
CLS:AREA (-300,20):AREA (130,-200):AREA (560,20):AREA (130,40):AREAFILL
PRINT #1,"some";POINT(0,10);POINT(130,35);POINT(5,70);POINT(255,70)
NEXT
SCREEN 1,640,200,2,2:WINDOW 3,"big",(0,0)-(600,150),8,1
CIRCLE (300,70),50:PAINT (300,70)
PRINT #1,"screen";WINDOW(1);POINT(300,70)
CLOSE #1
SYSTEM
