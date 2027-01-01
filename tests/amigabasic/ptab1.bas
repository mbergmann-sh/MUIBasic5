ON ERROR GOTO fail
GOTO main
fail:e=ERR:RESUME NEXT
main:
OPEN "ptab1.out" FOR OUTPUT AS #1
CLS:e=0:PRINT PTAB(50);
p=POS(0):x=WINDOW(4):y=WINDOW(5)
PRINT #1,"PRINT PTAB(50); =>";e;p;x;y
CLS:e=0:PRINT PTAB(50);"ab";
p=POS(0):x=WINDOW(4):y=WINDOW(5)
PRINT #1,"PRINT PTAB(50);'ab'; =>";e;p;x;y
CLS:e=0:PRINT "abcdefghij";PTAB(20);
p=POS(0):x=WINDOW(4):y=WINDOW(5)
PRINT #1,"PRINT 'abcdefghij';PTAB(20); =>";e;p;x;y
CLS:e=0:PRINT "abcdefghij";PTAB(20);"x";
p=POS(0):x=WINDOW(4):y=WINDOW(5)
PRINT #1,"PRINT 'abcdefghij';PTAB(20);'x'; =>";e;p;x;y
CLS:e=0:PRINT PTAB(0);
p=POS(0):x=WINDOW(4):y=WINDOW(5)
PRINT #1,"PRINT PTAB(0); =>";e;p;x;y
CLS:e=0:PRINT PTAB(7);
p=POS(0):x=WINDOW(4):y=WINDOW(5)
PRINT #1,"PRINT PTAB(7); =>";e;p;x;y
CLS:e=0:PRINT PTAB(8);
p=POS(0):x=WINDOW(4):y=WINDOW(5)
PRINT #1,"PRINT PTAB(8); =>";e;p;x;y
CLS:e=0:PRINT PTAB(50);TAB(10);
p=POS(0):x=WINDOW(4):y=WINDOW(5)
PRINT #1,"PRINT PTAB(50);TAB(10); =>";e;p;x;y
CLS:e=0:PRINT PTAB(50);TAB(3);"x";
p=POS(0):x=WINDOW(4):y=WINDOW(5)
PRINT #1,"PRINT PTAB(50);TAB(3);'x'; =>";e;p;x;y
CLS:e=0:PRINT PTAB(50),
p=POS(0):x=WINDOW(4):y=WINDOW(5)
PRINT #1,"PRINT PTAB(50), =>";e;p;x;y
CLS:e=0:PRINT PTAB(50),"x";
p=POS(0):x=WINDOW(4):y=WINDOW(5)
PRINT #1,"PRINT PTAB(50),'x'; =>";e;p;x;y
CLS:e=0:PRINT PTAB(50);SPC(2);
p=POS(0):x=WINDOW(4):y=WINDOW(5)
PRINT #1,"PRINT PTAB(50);SPC(2); =>";e;p;x;y
CLS:e=0:PRINT "ab";PTAB(50.6);
p=POS(0):x=WINDOW(4):y=WINDOW(5)
PRINT #1,"PRINT 'ab';PTAB(50.6); =>";e;p;x;y
CLS:e=0:PRINT PTAB(-1);
p=POS(0):x=WINDOW(4):y=WINDOW(5)
PRINT #1,"PRINT PTAB(-1); =>";e;p;x;y
CLS:e=0:PRINT PTAB(32767);
p=POS(0):x=WINDOW(4):y=WINDOW(5)
PRINT #1,"PRINT PTAB(32767); =>";e;p;x;y
CLS:e=0:PRINT PTAB(32768&);
p=POS(0):x=WINDOW(4):y=WINDOW(5)
PRINT #1,"PRINT PTAB(32768&); =>";e;p;x;y
CLS:e=0:PRINT PTAB(700);
p=POS(0):x=WINDOW(4):y=WINDOW(5)
PRINT #1,"PRINT PTAB(700); =>";e;p;x;y
CLS:e=0:PRINT PTAB(700);"x";
p=POS(0):x=WINDOW(4):y=WINDOW(5)
PRINT #1,"PRINT PTAB(700);'x'; =>";e;p;x;y
CLS:e=0:PRINT PTAB(50)
p=POS(0):x=WINDOW(4):y=WINDOW(5)
PRINT #1,"PRINT PTAB(50) =>";e;p;x;y
CLS:e=0:PRINT PTAB(600);"abcdef";
p=POS(0):x=WINDOW(4):y=WINDOW(5)
PRINT #1,"PRINT PTAB(600);'abcdef'; =>";e;p;x;y
CLS:e=0:PRINT #1,"[";PTAB(50);"]";
p=POS(0):x=WINDOW(4):y=WINDOW(5)
PRINT #1,"PRINT #1,'[';PTAB(50);']'; =>";e;p;x;y
CLS:e=0:PRINT USING "##";PTAB(50);5;
p=POS(0):x=WINDOW(4):y=WINDOW(5)
PRINT #1,"PRINT USING '##';PTAB(50);5; =>";e;p;x;y
CLS:e=0:a$=PTAB(50)
p=POS(0):x=WINDOW(4):y=WINDOW(5)
PRINT #1,"a$=PTAB(50) =>";e;p;x;y
CLS:e=0:WIDTH 20:PRINT PTAB(300);"ab";
p=POS(0):x=WINDOW(4):y=WINDOW(5)
PRINT #1,"WIDTH 20:PRINT PTAB(300);'ab'; =>";e;p;x;y
CLS:e=0:WIDTH 255:PRINT "ab";
p=POS(0):x=WINDOW(4):y=WINDOW(5)
PRINT #1,"WIDTH 255:PRINT 'ab'; =>";e;p;x;y
CLOSE #1
SYSTEM
