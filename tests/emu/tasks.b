REM SUB ... TASKPROC started with AddTask (ACE)
DECLARE FUNCTION ADDRESS AddTask(ADDRESS t, ADDRESS pc, ADDRESS final) LIBRARY exec
DECLARE FUNCTION RemTask(ADDRESS t) LIBRARY exec
LIBRARY "exec.library"
GLOBAL LONGINT counter, ready, rounds
SUB worker TASKPROC
  LONGINT i
  FOR i = 1 TO 20000
    ++counter
  NEXT
  ready = ready + 1
END SUB
SUB endless TASKPROC
  WHILE -1
    ++rounds
  WEND
END SUB
SUB ADDRESS start(ADDRESS code)
  ADDRESS t
  t = ALLOC(92 + 4096)
  POKE t + 8, 1
  POKEL t + 54, t + 92 + 4096
  POKEL t + 58, t + 92
  POKEL t + 62, t + 92 + 4096
  POKEL t + 74, t + 78
  POKEL t + 82, t + 74
  AddTask(t, code, 0)
  start = t
END SUB
ADDRESS a, b
LONGINT i
a = start(@worker)
WHILE ready = 0 : ++i : WEND
PRINT "one task:"; counter; i > 0
RemTask(a)
a = start(@worker) : b = start(@endless)
WHILE ready = 1 : SLEEP FOR .1 : WEND
PRINT "two tasks:"; counter; rounds > 0
i = rounds
SLEEP FOR .5
PRINT "it goes on:"; rounds > i
RemTask(b)
i = rounds
SLEEP FOR .3
PRINT "removed:"; rounds = i
b = start(@endless)
SLEEP FOR .2
PRINT "the end, one task is still there:"; rounds > i
