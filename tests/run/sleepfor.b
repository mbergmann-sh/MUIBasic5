REM SLEEP FOR takes seconds and parts of them
t# = TIMER
SLEEP FOR .3
PRINT TIMER - t# > .25 AND TIMER - t# < .6
t# = TIMER
FOR i = 1 TO 100: SLEEP FOR .002: NEXT
PRINT TIMER - t# > .1 AND TIMER - t# < .5
