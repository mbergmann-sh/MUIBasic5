REM SUB ... CALLBACK called by utility.library (ACE)
DECLARE FUNCTION LONGINT CallHookPkt(ADDRESS h, ADDRESS o, ADDRESS m) LIBRARY utility
LIBRARY "utility.library"
LONGINT result, kept, calls
SUB fill(ADDRESS h, ADDRESS o, ADDRESS m) CALLBACK
  SHARED calls
  ++calls
  PRINT "called"; calls; PEEKL(m)
  POKEL o, PEEKL(h + 16)
  fill = 1000000 + calls
END SUB
ADDRESS hook : hook = ALLOC(20)
ADDRESS packet : packet = ALLOC(8)
POKEL hook + 8, @fill
POKEL hook + 16, 12345
POKEL packet, 77
kept = 4711
FOR i = 1 TO 3
  PRINT CallHookPkt(hook, packet + 4, packet); PEEKL(packet + 4); kept; i
NEXT
LIBRARY CLOSE "utility.library"
