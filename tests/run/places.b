REM Variables machine code knows by their names live in its memory (ACE)
GLOBAL SHORTINT gi
GLOBAL STRING gs$
GLOBAL LONGINT big
GLOBAL SINGLE f
GLOBAL LONGINT arr
DIM LONGINT own(3)
gi=5 : gs$="hello" : f=.25 : big=100000
++gi
--big
PRINT gi; gs$; big; f
FOR gi=1 TO 3
  PRINT gi;
  IF gi=2 THEN ++gi
NEXT
PRINT gi
f2&=7
SWAP big,f2&
PRINT big;f2&
bump(gi)
PRINT gi;LEN(gs$);PEEKW(@gi)
POKEW @gi,99
PRINT gi
gs$=gs$+" you"
PRINT gs$;PEEK(SADD(gs$)+1)
READ gi,gs$,f
DATA 17,"text here",2.5
PRINT gi;gs$;f
SUB bump(SHORTINT n)
  gi=gi+n
END SUB
SUB never
ASSEM
  move.w _gi,d0
  move.l _gs,a0
  move.l _big,d1
  move.l _f,d2
  move.l _DOSBase,a6
  move.l _AbsExecBase,a6
  jsr _LVOForbid(a6)
  jsr _strcpy
END ASSEM
END SUB
