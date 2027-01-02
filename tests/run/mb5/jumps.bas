' The jumps of this program once got their last sizes in a round in which one grew
' and another one shrank by the same number of bytes: see mb5_compile().
DEFINT a-z
n = 7: t = 0
IF n > 3 THEN
ELSE
END IF
t = t + 1
IF n > 4 THEN
  n = n + 0
  t = t + n * 2
  t = t + 1
END IF
PRINT t; n
