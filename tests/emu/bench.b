' Speed, the same text for MUIBasic5 and ACE. n% is replaced by the number of
' rounds; tools/run-compiled-tests.sh makes the variants.
n%=1
DIM f%(8191)
t=TIMER
FOR r%=1 TO n%
s&=0
FOR i%=1 TO 20000
s&=s&+i%
NEXT
NEXT
PRINT "count";s&;TIMER-t
t=TIMER
FOR r%=1 TO n%
c%=0
FOR i%=0 TO 8190
f%(i%)=1
NEXT
FOR i%=0 TO 8190
IF f%(i%)=1 THEN
p%=i%+i%+3
k%=i%+p%
WHILE k%<=8190
f%(k%)=0
k%=k%+p%
WEND
c%=c%+1
END IF
NEXT
NEXT
PRINT "sieve";c%;TIMER-t
t=TIMER
FOR r%=1 TO n%
x=0
FOR i%=1 TO 2000
x=x+i%*.5
NEXT
NEXT
PRINT "single";x;TIMER-t
t=TIMER
FOR r%=1 TO n%
x=0
FOR i%=1 TO 200
x=x+SIN(i%)*SQR(i%)
NEXT
NEXT
PRINT "sine";x;TIMER-t
t=TIMER
FOR r%=1 TO n%
FOR i%=1 TO 500
a$=LEFT$(a$+CHR$(65+i% MOD 26),20)
NEXT
NEXT
PRINT "text ";a$;TIMER-t
