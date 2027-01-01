REM Can AmigaBASIC be started from a script, and can the output be fetched?
OPEN "first.out" FOR OUTPUT AS #1
PRINT #1,"Hello from AmigaBASIC"
PRINT #1,1/4;1/3;-2;1#/3;100000;1E+10;32767;1234567;.01
PRINT #1,CINT(2.5);CINT(3.5);INT(-1.5);FIX(-1.5);7\2;-7 MOD 3
PRINT #1,FRE(0)>0;5>3;"a"<"b"
CLOSE #1
SYSTEM
