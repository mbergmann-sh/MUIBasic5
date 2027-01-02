REM An error in a task ends the program (ACE)
DECLARE FUNCTION ADDRESS AddTask(ADDRESS t, ADDRESS pc, ADDRESS final) LIBRARY exec
LIBRARY "exec.library"
SUB wrong TASKPROC
  LONGINT i
  i = 1
  PRINT i
END SUB
ADDRESS t
t = ALLOC(92 + 4096)
POKE t + 8, 1
POKEL t + 54, t + 92 + 4096 : POKEL t + 58, t + 92 : POKEL t + 62, t + 92 + 4096
POKEL t + 74, t + 78 : POKEL t + 82, t + 74
AddTask(t, @wrong, 0)
SLEEP FOR 5
PRINT "never"
