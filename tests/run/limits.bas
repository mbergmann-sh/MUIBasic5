REM where SIN, COS and TAN give up
ON ERROR GOTO fail
OPEN "limits.out" FOR OUTPUT AS #1
a=1000:b=20000
FOR i=1 TO 24:x=(a+b)/2:bad=0:y=TAN(x):IF bad THEN b=x ELSE a=x
NEXT
PRINT #1,"tan";a
c#=500000#:d#=1E9#
FOR i=1 TO 40:x#=(c#+d#)/2:bad=0:y#=SIN(x#):IF bad THEN d#=x# ELSE c#=x#
NEXT
PRINT #1,"sin#";c#
c#=1000#:d#=1E9#
FOR i=1 TO 40:x#=(c#+d#)/2:bad=0:y#=TAN(x#):IF bad THEN d#=x# ELSE c#=x#
NEXT
PRINT #1,"tan#";c#
PRINT #1,"rnd";RND(-.5);RND(-1.5);RND(-2.5);RND(-70000!);RND(.5)
PRINT #1,RND(-3E9)
RANDOMIZE -1:PRINT #1,RND
RANDOMIZE 70000!:PRINT #1,RND
RANDOMIZE 2.5:PRINT #1,RND
CLOSE #1
SYSTEM
fail:
bad=1
RESUME NEXT
