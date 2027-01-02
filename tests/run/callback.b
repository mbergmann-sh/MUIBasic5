REM SUB ... CALLBACK; CALL with the address stands for the system (ACE)
GLOBAL LONGINT hits
DIM a(5)
SUB fact&(n&)
  IF n& < 2 THEN
    fact& = 1
  ELSE
    fact& = n& * fact&(n& - 1)
  END IF
END SUB
SUB inner(ADDRESS h, ADDRESS o, ADDRESS m) CALLBACK
  ++hits
  PRINT "inner"; hits
  inner = 1
END SUB
SUB hook(ADDRESS h, ADDRESS o, ADDRESS m) CALLBACK
  SHARED a, in&
  ++hits
  a(2) = a(2) + 1.5
  t$ = "text" + STR$(hits)
  PRINT t$; fact&(5)
  IF hits = 2 THEN CALL in&
  hook = 123456789
END SUB
SUB worker TASKPROC
  ++hits
END SUB
at& = @hook : in& = @inner
PRINT at& <> 0; at& = @hook; in& <> at&; @worker <> 0
FOR i = 1 TO 3
  x = i * 2
  CALL at&
  PRINT i; x; a(2)
NEXT
PRINT hits
