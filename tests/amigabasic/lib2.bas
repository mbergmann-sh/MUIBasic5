' Made by tests/amigabasic/mkprobe4.py.
DIM c%(10)
r&=0:a&=0:i%=0:s!=0:d#=0:k%=0:b&=0:q&=0:e%=0
ON ERROR GOTO fail
OPEN "lib2.out" FOR OUTPUT AS #1
e%=0:c%(0)=8303:c%(1)=4:c%(2)=8367:c%(3)=8:c%(4)=20085
PRINT #1,"c%(0)=8303:c%(1)=4:c%(2)=8367:c%(3)=8:c%(4)=20085 =>";e%;c%(4)
CLOSE #1:OPEN "lib2.out" FOR APPEND AS #1
e%=0:a&=VARPTR(c%(0)):CALL a&(VARPTR(r&),1234567&)
PRINT #1,"a&=VARPTR(c%(0)):CALL a&(VARPTR(r&),1234567&) =>";e%;r&
CLOSE #1:OPEN "lib2.out" FOR APPEND AS #1
e%=0:r&=0:a&=VARPTR(c%(0)):CALL a&(VARPTR(r&),5)
PRINT #1,"r&=0:a&=VARPTR(c%(0)):CALL a&(VARPTR(r&),5) =>";e%;r&
CLOSE #1:OPEN "lib2.out" FOR APPEND AS #1
e%=0:r&=0:a&=VARPTR(c%(0)):CALL a&(VARPTR(r&),-5)
PRINT #1,"r&=0:a&=VARPTR(c%(0)):CALL a&(VARPTR(r&),-5) =>";e%;r&
CLOSE #1:OPEN "lib2.out" FOR APPEND AS #1
e%=0:r&=0:a&=VARPTR(c%(0)):i%=-7:CALL a&(VARPTR(r&),i%)
PRINT #1,"r&=0:a&=VARPTR(c%(0)):i%=-7:CALL a&(VARPTR(r&),i%) =>";e%;r&
CLOSE #1:OPEN "lib2.out" FOR APPEND AS #1
e%=0:r&=0:a&=VARPTR(c%(0)):a& VARPTR(r&),6
PRINT #1,"r&=0:a&=VARPTR(c%(0)):a& VARPTR(r&),6 =>";e%;r&
CLOSE #1:OPEN "lib2.out" FOR APPEND AS #1
e%=0:r&=0:a&=VARPTR(c%(0)):CALL a&(VARPTR(r&),7!)
PRINT #1,"r&=0:a&=VARPTR(c%(0)):CALL a&(VARPTR(r&),7!) =>";e%;r&
CLOSE #1:OPEN "lib2.out" FOR APPEND AS #1
e%=0:r&=0:a&=VARPTR(c%(0)):CALL a&(VARPTR(r&),"a")
PRINT #1,"r&=0:a&=VARPTR(c%(0)):CALL a&(VARPTR(r&),'a') =>";e%;r&
CLOSE #1:OPEN "lib2.out" FOR APPEND AS #1
e%=0:r&=0:s!=VARPTR(c%(0)):CALL s!(VARPTR(r&),8)
PRINT #1,"r&=0:s!=VARPTR(c%(0)):CALL s!(VARPTR(r&),8) =>";e%;r&
CLOSE #1:OPEN "lib2.out" FOR APPEND AS #1
e%=0:r&=0:d#=VARPTR(c%(0)):CALL d#(VARPTR(r&),9)
PRINT #1,"r&=0:d#=VARPTR(c%(0)):CALL d#(VARPTR(r&),9) =>";e%;r&
CLOSE #1:OPEN "lib2.out" FOR APPEND AS #1
e%=0:k%=5:CALL k%(1)
PRINT #1,"k%=5:CALL k%(1) =>";e%
CLOSE #1:OPEN "lib2.out" FOR APPEND AS #1
e%=0:b&=VARPTR(c%(4)):CALL b&
PRINT #1,"b&=VARPTR(c%(4)):CALL b& =>";e%
CLOSE #1:OPEN "lib2.out" FOR APPEND AS #1
e%=0:CALL b&(1,2,3)
PRINT #1,"CALL b&(1,2,3) =>";e%
CLOSE #1:OPEN "lib2.out" FOR APPEND AS #1
e%=0:b&
PRINT #1,"b& =>";e%
CLOSE #1:OPEN "lib2.out" FOR APPEND AS #1
e%=0:q&=0:CALL q&(1)
PRINT #1,"q&=0:CALL q&(1) =>";e%
CLOSE #1:OPEN "lib2.out" FOR APPEND AS #1
CLOSE #1
SYSTEM
fail:e%=ERR:RESUME NEXT
