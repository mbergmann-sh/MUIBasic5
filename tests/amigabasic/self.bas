SAVE "self.tok":SAVE "self.asc",A:SYSTEM
REM a remark
' another remark
label:
10 PRINT "text";a$,b%;c&;d!;e#
20 GOTO 10
  GOSUB label
    x=0:x=1:x=9:x=10:x=11:x=255:x=256:x=32767:x=32768:x=-5
x=1.5:x=1.5#:x=.1:x=&HFF:x=&H7FFF:x=&O17:x=70000&:x=1E+20:x=1D+20
IF x>=1 AND y<>2 THEN 10 ELSE label
