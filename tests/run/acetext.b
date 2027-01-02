REM the functions of ACE for strings and bits
PRINT STARTSWITH("Workbench", "Work"); STARTSWITH("Work", "Workbench"); STARTSWITH("a", "")
PRINT ENDSWITH("Workbench", "bench"); ENDSWITH("bench", "Workbench"); ENDSWITH("", "")
PRINT ENDSWITH("Workbench", "Bench")
PRINT RINSTR("abcabc", "bc"); RINSTR(4, "abcabc", "bc"); RINSTR(1, "abcabc", "bc"); RINSTR(99, "abcabc", "bc")
PRINT RINSTR("abc", ""); RINSTR("", "a"); RINSTR(0, "abc", "a"); RINSTR("ab", "abc")
p = LEN("a/b/c")
WHILE p > 0
  p = RINSTR(p, "a/b/c", "/")
  PRINT p;
  p = p - 1
WEND
PRINT
PRINT "<"; LPAD$("7", 3, "0x"); "><"; RPAD$("ab", 5, "."); "><"; LPAD$("long", 2, "-"); "><"; RPAD$("ab", -1, "-"); "><"; LPAD$("ab", 4, ""); ">"
PRINT "<"; REPEAT$("-=", 4); "><"; REPEAT$("x", 0); "><"; REPEAT$("x", -3); "><"; REPEAT$("", 9); ">"
PRINT LEN(REPEAT$("0123456789", 300))
PRINT REVERSE$("Amiga"); REVERSE$(""); REVERSE$("1")
PRINT REPLACE$("aaa", "aa", "b"); " "; REPLACE$("a-b-c", "-", ""); " "; REPLACE$("a-b", "-", " - "); " "; REPLACE$("a-b", "", "x"); " "; REPLACE$("", "a", "b"); "."
PRINT BIN$(10); " "; BIN$(0); " "; BIN$(2.6); " "; BIN$(65536); " "; BIN$(-1)
PRINT SHL(1, 4); SHL(1, 31); SHL(1, 32); SHL(-3, 2); SHL(40000, 1)
PRINT SHR(256, 4); SHR(-8, 1); SHR(-1, 40); SHR(1, 32); SHR(100000, 3)
PRINT FMT$("%s has %d items, %5d|%-5d|%05d|", "box", 3, 42, 42, -42)
PRINT FMT$("%x %04x %lx %u %lu %c%c 100%%", 255, 255, -1, 7, -1, 65, 66)
PRINT FMT$("<%6s><%-6s><%.2s>", "abc", "abc", "abc"); FMT$("%d", 2.6); FMT$("50%"); FMT$("%q")
OPTION 2+,O+
RANDOMIZE 12345
r1 = RND
r2 = RND
RANDOMIZE 12345
IF RND = r1 AND RND = r2 AND r1 <> r2 THEN PRINT "the same again"
RANDOMIZE 100000
SHORTINT si
LONGINT li
SINGLE sf
PRINT SIZEOF(byte); SIZEOF(shortint); SIZEOF(longint); SIZEOF(address); SIZEOF(single); SIZEOF(si); SIZEOF(li); SIZEOF(sf); SIZEOF(d#)
d = DAY
IF d >= 0 AND d <= 6 THEN PRINT "day"
ON ERROR GOTO wrong
x$ = FMT$("%d %d", 1)
x$ = FMT$("%d", "a")
x$ = FMT$("%s", 1)
x$ = REPEAT$("0123456789", 4000)
ON ERROR GOTO 0
ASSERT 1 = 1, "not this"
ASSERT d >= 0
PRINT "going on"
ASSERT 1 = 2, "one " + "is not two"
PRINT "never"
END
wrong:
PRINT "error"; ERR
RESUME NEXT
