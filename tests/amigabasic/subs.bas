SAVE "subs.tok":SAVE "subs.asc",A:SYSTEM
DECLARE FUNCTION Open& LIBRARY
SUB test(a,b$(1),c%) STATIC
  SHARED d,e$()
  STATIC f
  EXIT SUB
END SUB
CALL test(1,x$(),2)
test 1,x$(),2
