REM for a screenshot: cursor, colours of the shell, a loop with INKEY$
CLS
PRINT "MUIBasic5 interpreter"
LOCATE 4,10:PRINT "line 4, column 10"
PRINT "line";CSRLIN
PRINT USING "###.##";3.14159;2.5
FILES "screen.bas"
n=0:t=TIMER
WHILE TIMER<t+10 AND TIMER>=t
IF INKEY$="" THEN n=n+1
WEND
OPEN "screen.out" FOR OUTPUT AS #1
PRINT #1,"no key waits:";n>100
CLOSE #1
SYSTEM
