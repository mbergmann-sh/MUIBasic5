REM DEF FN in ACE and MB5: the name in one word, apart, and without FN
DEF FNtwice(x) = 2 * x
DEF FN half(x) = x / 2
DEF third(x) = x / 3
DEF fnName$(a$) = "<" + a$ + ">"
DEF FNone = 1
fname$ = "a variable"
DIM fnum(3)
fnum(2) = 7
PRINT FNtwice(6); FN half(6); third(6); fntwice(FNtwice(1)); FNone
PRINT fnName$("x"); fname$; fnum(2)
PRINT FNhalf(8); FN twice(8)
