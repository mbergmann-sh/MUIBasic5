COMMON h%()
100 PRINT #1,"not here"
200 PRINT #1,"link4";n%;h%(2);t$;f(4)
210 IF n%<3 THEN n%=n%+1:RUN 300
220 END
300 CLOSE #1:OPEN "link.out" FOR APPEND AS #1:PRINT #1,"run";n%;h%(2):CLOSE
