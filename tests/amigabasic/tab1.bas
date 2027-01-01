ON ERROR GOTO fail
GOTO main
fail:e=ERR:RESUME NEXT
main:
OPEN "tab1.out" FOR OUTPUT AS #1
OPEN "tab2.out" FOR OUTPUT AS #2
CLS:e=0:PRINT "ab";TAB(10)
p=POS(0):y=CSRLIN:PRINT #1,"PRINT 'ab';TAB(10) =>";e;p;y
CLS:e=0:PRINT "ab";SPC(3)
p=POS(0):y=CSRLIN:PRINT #1,"PRINT 'ab';SPC(3) =>";e;p;y
CLS:e=0:PRINT "ab";TAB(10);
p=POS(0):y=CSRLIN:PRINT #1,"PRINT 'ab';TAB(10); =>";e;p;y
CLS:e=0:PRINT TAB(10)
p=POS(0):y=CSRLIN:PRINT #1,"PRINT TAB(10) =>";e;p;y
CLS:e=0:PRINT "ab" SPC(3)
p=POS(0):y=CSRLIN:PRINT #1,"PRINT 'ab' SPC(3) =>";e;p;y
CLS:e=0:PRINT #2,"ab";TAB(10)
p=POS(0):y=CSRLIN:PRINT #1,"PRINT #2,'ab';TAB(10) =>";e;p;y
CLS:e=0:PRINT #2,"ab";SPC(3)
p=POS(0):y=CSRLIN:PRINT #1,"PRINT #2,'ab';SPC(3) =>";e;p;y
CLS:e=0:PRINT #2,"end"
p=POS(0):y=CSRLIN:PRINT #1,"PRINT #2,'end' =>";e;p;y
CLOSE
SYSTEM
