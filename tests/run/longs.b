REM MOD and NOT with LONG, which AmigaBASIC does not have
LONGINT a, b
SHORTINT i, k
a = 100000 : b = 3
PRINT a MOD b; -a MOD b; a MOD -b; a MOD 70000; 5 MOD a; 7.5 MOD 2; 1234567 MOD 1000
a = -2147483647 : b = -1
PRINT a MOD b; (a - 1) MOD b; (a - 1) MOD 10
i = -17 : k = 5
PRINT i MOD k; i MOD a; a MOD k
PRINT NOT 0; NOT 100000; NOT i; NOT a; NOT 2.6
a = &H12345678
PRINT HEX$(a AND NOT 255); " "; HEX$(a AND NOT 65535)
b = 0
FOR i = 1 TO 1000
  b = (b * 31 + i) MOD 1000003
NEXT
PRINT b
b = 0
ON ERROR GOTO wrong
PRINT a MOD b
PRINT 3000000000# MOD 2
END
wrong:
PRINT "error"; ERR
RESUME NEXT
