REM Errors as in ACE: noted for ERR, and ON ERROR, ON BREAK, ON TIMER with CALL and GOTO
DECLARE SUB oops
OPEN "I",#1,"is.not.there"
PRINT "opened"; HANDLE(1); ERR; ERR
PRINT EOF(1)
ON ERROR CALL oops
OPEN "I",#1,"is.not.there"
PRINT "not trapped"; ERR
ERROR ON
OPEN "I",#1,"is.not.there"
PRINT "after the SUB"; n
LINE INPUT #7,a$
PRINT "once more"; n
ERROR OFF
LINE INPUT #7,a$
PRINT "off"; ERR
ON ERROR GOTO handler
ERROR ON
LINE INPUT #7,a$
PRINT "never"
STOP
handler:
PRINT "handler"; ERR
LINE INPUT #7,a$
PRINT "no handler in the handler"; ERR
DECLARE SUB tick
ON TIMER(.1) CALL tick
TIMER ON
WHILE ticks < 2: SLEEP: WEND
PRINT "ticks"; ticks >= 2
ON TIMER(.05) GOTO done
TIMER ON
WHILE -1: SLEEP: WEND
done:
PRINT "done"
x = 1 / 2 : FOR i = 1 TO 3000 : NEXT
END

SUB oops
  SHARED n
  n = n + 1
  PRINT "SUB"; ERR
END SUB
SUB tick
  SHARED ticks
  ticks = ticks + 1
END SUB
