' Times of the interpreter and of compiled programs, in seconds
DEFLNG a-z
DIM f%(8191)
t!=TIMER
FOR i%=1 TO 20000:n=n+i%:NEXT
PRINT "count   ";n;TIMER-t!
t!=TIMER
FOR r%=1 TO 2
c%=0
FOR i%=0 TO 8190:f%(i%)=1:NEXT
FOR i%=0 TO 8190
IF f%(i%) THEN
p%=i%+i%+3:k%=i%+p%
WHILE k%<=8190:f%(k%)=0:k%=k%+p%:WEND
c%=c%+1
END IF
NEXT
NEXT
PRINT "sieve   ";c%;TIMER-t!
t!=TIMER
x#=0
FOR i%=1 TO 3000:x#=x#+SIN(i%)*SQR(i%):NEXT
PRINT USING "maths    ####.######";x#;
PRINT TIMER-t!
t!=TIMER
FOR i%=1 TO 5000:a$=LEFT$(a$+CHR$(65+i% MOD 26),20):NEXT
PRINT "text    ";a$;TIMER-t!
