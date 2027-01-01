REM sequential and random files
ON ERROR GOTO fail
OPEN "files.out" FOR OUTPUT AS #1
OPEN "data1" FOR OUTPUT AS #2
PRINT #1,"new";LOF(2);LOC(2)
WRITE #2,1,"two",-3.5,"with x"
WRITE #2,"a";2;1#/3
PRINT #2,"plain, text",7;8
PRINT #2," 12  13,14"
PRINT #2,"""quoted"" rest,next"
PRINT #2,"1x2"
PRINT #2,""
PRINT #2,"last line, whole"
PRINT #1,"size";LOF(2);LOC(2)
PRINT #1,"eof out";
PRINT #1,EOF(2)
CLOSE #2
OPEN "I",#2,"data1"
PRINT #1,"size";LOF(2);LOC(2);EOF(2)
LINE INPUT #2,a$:PRINT #1,"[";a$;"]"
INPUT #2,a$,b,c:PRINT #1,"[";a$;"]";b;c
INPUT #2,a$,b$:PRINT #1,"[";a$;"][";b$;"]"
INPUT #2,a,b,c:PRINT #1,a;b;c
INPUT #2,a$:PRINT #1,"[";a$;"]"
INPUT #2,b$:PRINT #1,"[";b$;"]"
INPUT #2,c$:PRINT #1,"[";c$;"]"
INPUT #2,a:PRINT #1,a
INPUT #2,a$:PRINT #1,"[";a$;"]"
LINE INPUT #2,a$:PRINT #1,"[";a$;"]";EOF(2);LOC(2)
LINE INPUT #2,a$
INPUT #2,a$
PRINT #2,"x"
CLOSE #2
CLOSE #2
CLOSE #9
PRINT #2,"x"
INPUT #2,a
PRINT #1,LOF(2)
OPEN "data1" FOR INPUT AS #2
PRINT #1,INPUT$(3,#2);"|";INPUT$(2,2);"|"
OPEN "data1" FOR INPUT AS #2
OPEN "nofile" FOR INPUT AS #3
OPEN "" FOR INPUT AS #3
OPEN "x" FOR INPUT AS #0
OPEN "x" FOR INPUT AS #256
OPEN "X",#3,"data1"
CLOSE
OPEN "files.out" FOR APPEND AS #1
PRINT #1,"append";LOF(1);LOC(1)
OPEN "data1" FOR APPEND AS 2
PRINT #2,"more"
CLOSE 2
OPEN "data1" FOR INPUT AS 2
WHILE NOT EOF(2):LINE INPUT #2,a$:n=n+1:WEND
PRINT #1,n;a$
CLOSE 2
OPEN "R",#2,"data2",10
PRINT #1,"random";LOF(2);LOC(2)
FIELD #2,4 AS a$,6 AS b$
PRINT #1,LEN(a$);LEN(b$)
LSET a$="ab":RSET b$="xyz"
PUT #2,1
PRINT #1,LOF(2);LOC(2)
LSET a$="3rd":LSET b$="third one"
PUT #2,3
LSET a$="next":PUT #2
PRINT #1,LOF(2);LOC(2)
GET #2,1:PRINT #1,"[";a$;"][";b$;"]";LOC(2);EOF(2)
GET #2,3:PRINT #1,"[";a$;"][";b$;"]";LOC(2);EOF(2)
GET #2:PRINT #1,"[";a$;"][";b$;"]";LOC(2);EOF(2)
GET #2:PRINT #1,LOC(2);EOF(2);ASC(a$)
GET #2,0
GET #2,-1
FIELD #2,2 AS c$,2 AS d$,6 AS e$
GET #2,3:PRINT #1,c$;"|";d$;"|";e$;"|";a$
FIELD #2,8 AS c$,3 AS d$
a$="free"
GET #2,1:PRINT #1,a$;"|";b$
CLOSE #2
PRINT #1,LEN(b$);LEN(c$);b$
OPEN "data2" AS #2 LEN=5
PRINT #1,LOF(2)
FIELD #2,5 AS a$
GET #2,2:PRINT #1,a$;"|"
PRINT #2,"ab";
PUT #2,2
GET #2,2:PRINT #1,a$;"|"
PRINT #2,"toolong"
CLOSE #2
OPEN "data2" AS #2 LEN=5
FIELD #2,5 AS a$
PRINT #2,"cd";
PRINT #2,"e";
PUT #2,1
GET #2,1:PRINT #1,a$;"|"
PRINT #2,"f";
GET #2,2
LSET a$="12345"
PRINT #2,"ghi"
PUT #2,2
PUT #2
PUT #2
PRINT #1,LOF(2);LOC(2)
CLOSE #2
FIELD #2,5 AS a$
GET #1,1
KILL "data2"
KILL "data2"
NAME "data1" AS "data3"
NAME "data1" AS "data4"
OPEN "data4" FOR OUTPUT AS #2:CLOSE #2
NAME "data3" AS "data4"
OPEN "data4" FOR INPUT AS #2
PRINT #1,LOF(2);EOF(2)
INPUT #2,a$
CLOSE
OPEN "files.out" FOR APPEND AS #1
KILL "data3":KILL "data4"
PRINT #1,"end"
CLOSE #1
SYSTEM
fail:
PRINT #1," error";ERR
RESUME NEXT
