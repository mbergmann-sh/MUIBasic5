REM LTRIM$, RTRIM$, TRIM$ and LCASE$: spaces and tabs
a$ = "  " + CHR$(9) + "Two Words" + CHR$(9) + " "
PRINT "<"; LTRIM$("  x "); "><"; RTRIM$("  x "); "><"; TRIM$(a$); ">"
PRINT LEN(LTRIM$(a$)); LEN(RTRIM$(a$)); LEN(TRIM$("   ")); LEN(TRIM$("")); LEN(a$)
PRINT LTRIM$(STR$(12)); LCASE$("ABC xyz Z1"); a$ = a$
