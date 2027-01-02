OPEN "pal1.out" FOR OUTPUT AS #9:CLOSE #9
ON ERROR GOTO fail
GOTO main
fail:e=ERR:RESUME NEXT
SUB note(t$) STATIC
OPEN "pal1.out" FOR APPEND AS #9:PRINT #9,t$:CLOSE #9
END SUB
main:
SCREEN 1,320,200,3,1:WINDOW 2,"p",,,1
c&=PEEKL(PEEKL(PEEKL(WINDOW(7)+46)+48)+4)
FOR i=0 TO 32:p=i/32:PALETTE 1,p,i/33,i/35
note "palette 32, 33, 35:"+STR$(i)+" "+HEX$(PEEKW(c&+2)):NEXT
FOR i=0 TO 20:PALETTE 1,i/20,i/20,i/20:note "palette 20:"+STR$(i)+" "+HEX$(PEEKW(c&+2)):NEXT
FOR i=0 TO 15:PALETTE 1,i/15,i/16,i/15:note "palette 15, 16:"+STR$(i)+" "+HEX$(PEEKW(c&+2)):NEXT
PALETTE 1,.2,.4,.8:note "palette .2 .4 .8 "+HEX$(PEEKW(c&+2))
SYSTEM
