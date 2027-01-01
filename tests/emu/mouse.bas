' Mouse, menus and keys; tests/emu/hand.c does what a user would do.
DEFINT a-z
OPEN "mouse.out" FOR OUTPUT AS #1
SCREEN 1,640,200,2,2
WINDOW 2,"events",(0,0)-(600,150),8,1
MENU 1,0,1,"Project":MENU 1,1,1,"Open":MENU 1,2,2,"  Check":MENU 1,3,0,"Never"
MENU 2,0,1,"Edit":MENU 2,1,1,"Cut":MENU 2,2,1,"Paste"
ON MENU GOSUB chosen:MENU ON
ON MOUSE GOSUB clicked:MOUSE ON
PRINT #1,"start";MOUSE(0);MENU(0);STICK(2);STICK(3);STRIG(3)
PRINT "ready"
OPEN "mouse.ready" FOR OUTPUT AS #2:CLOSE #2
t!=TIMER
WHILE m<2 AND TIMER<t!+30:SLEEP:WEND
MOUSE OFF:MENU OFF
PRINT "Key: ";
k$="":WHILE k$="" AND TIMER<t!+40:k$=INKEY$:WEND
PRINT k$:PRINT #1,"key ";k$
k$="":WHILE k$="" AND TIMER<t!+40:k$=INKEY$:WEND
PRINT #1,"cursor";ASC(k$+" ")
k$="":WHILE k$="" AND TIMER<t!+40:k$=INKEY$:WEND
PRINT #1,"function key";ASC(k$+" ")
INPUT "Number";n:PRINT #1,"number";n
LINE INPUT "Text: ";a$:PRINT #1,"text ";a$
MENU RESET
PRINT "Now the close gadget":PRINT #1,"open";WINDOW(7)<>0
WHILE WINDOW(1)=2 AND TIMER<t!+50:WEND
PRINT #1,"closed";WINDOW(1);:WINDOW OUTPUT 2:PRINT #1,WINDOW(1);WINDOW(7)
CLOSE #1
SYSTEM
chosen: a=MENU(0):b=MENU(1):m=m+1
PRINT "menu";a;b:PRINT #1,"menu";a;b;MENU(0):RETURN
clicked: s=MOUSE(0):PRINT "mouse";s;TIMER
PRINT #1,"mouse";s;MOUSE(1);MOUSE(2);MOUSE(3);MOUSE(4)
IF s>=0 THEN RETURN
WHILE MOUSE(0)<0:x=MOUSE(5):y=MOUSE(6):WEND
PRINT #1,"released";MOUSE(5);MOUSE(6);x;y:RETURN
