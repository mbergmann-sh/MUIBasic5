REM $DIALECT ACE
REM MSGBOX, INPUTBOX, INPUTBOX$ and FILEBOX$ of ACE, see acegadget.script
OPEN "O",#1,"acereq.out"
WINDOW 1,"Requesters",(10,20)-(400,120),31
PRINT #1,MSGBOX("Left button?","Yes","No")
PRINT #1,MSGBOX("Right button?","Yes","No")
MSGBOX "Only one","OK"
PRINT #1,INPUTBOX("A number","Number","17")
a$=INPUTBOX$("A word","Word","hello",100,60)
PRINT #1,a$
a$=INPUTBOX$("Cancelled","Word","hello")
PRINT #1,"<";a$;">"
a$=FILEBOX$("A file","RAM:")
PRINT #1,"<";a$;">"
PRINT #1,"end";ERR
