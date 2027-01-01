REM A long text goes on in the next line (measured with the original)
WIDTH 10
PRINT "abcdefghijklmno";
PRINT POS(0)
PRINT "0123456789"
PRINT "x"
WIDTH 255
PRINT "abcdefghijklmno"
WIDTH 1
a$=STRING$(3000,"y")
PRINT a$;
PRINT POS(0)
