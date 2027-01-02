' A screen with 32 colours, also on a graphics card; see wb.script.
DEFINT a-y
OPEN "card.out" FOR OUTPUT AS #1
SCREEN 1,320,200,5,1
WINDOW 1,"Screen",(5,20)-(290,180),31,1
PALETTE 30,1,.5,0
PRINT #1,"colours";WINDOW(6)
FOR i=0 TO 31:LINE (i*8,20)-(i*8+7,60),i,bf:NEXT
DIM g(5000):GET (0,20)-(255,60),g:PUT (4,80),g,PSET
n=0:FOR i=0 TO 31:n=n-(POINT(i*8+3,30)=i)-(POINT(i*8+7,90)=i):NEXT
PRINT #1,"right";n
CLOSE #1
z=TIMER:WHILE TIMER<z+8:WEND
SYSTEM
