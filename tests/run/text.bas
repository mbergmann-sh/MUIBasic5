REM strings, arrays and their errors
ON ERROR GOTO fail
OPEN "text.out" FOR OUTPUT AS #1
a$="hello"
PRINT #1,"LEFT ";LEFT$(a$,2);"|";LEFT$(a$,0);"|";LEFT$(a$,9);"|"
PRINT #1,"RIGHT ";RIGHT$(a$,2);"|";RIGHT$(a$,0);"|";RIGHT$(a$,9);"|"
PRINT #1,"MID ";MID$(a$,2,3);"|";MID$(a$,4);"|";MID$(a$,9);"|";MID$(a$,2,0);"|"
PRINT #1,"LEFT -1 ";
PRINT #1,LEFT$(a$,-1)
PRINT #1,"MID 0 ";
PRINT #1,MID$(a$,0)
PRINT #1,"INSTR";INSTR(a$,"l");INSTR(4,a$,"l");INSTR(a$,"x");INSTR(a$,"");INSTR(3,a$,"");INSTR("","a");INSTR("","");INSTR(9,a$,"l");INSTR(6,a$,"")
PRINT #1,"INSTR 0 ";
PRINT #1,INSTR(0,a$,"l")
PRINT #1,"ASC";ASC("A");ASC(CHR$(228))
PRINT #1,"ASC empty ";
PRINT #1,ASC("")
PRINT #1,"CHR ";CHR$(65);
PRINT #1,CHR$(256)
PRINT #1,CHR$(-1)
PRINT #1,"STRING ";STRING$(3,"ab");STRING$(3,42);SPACE$(2);"|"
PRINT #1,STRING$(3,"")
PRINT #1,STRING$(-1,"a")
PRINT #1,STRING$(2,300)
PRINT #1,SPACE$(-1)
PRINT #1,"UCASE ";UCASE$("abc"+CHR$(228)+"xyz1")
b$=a$
MID$(b$,2,2)="EYX"
PRINT #1,b$
MID$(b$,4)="12345"
PRINT #1,b$
MID$(b$,2,0)="zz"
PRINT #1,b$
MID$(b$,5)=""
PRINT #1,b$
MID$(b$,6)="q"
PRINT #1,b$
MID$(b$,0)="q"
PRINT #1,b$
c$="12345678"
LSET c$="ab"
PRINT #1,c$;"|"
RSET c$="ab"
PRINT #1,c$;"|"
RSET c$="abcdefghijk"
PRINT #1,c$;"|"
LSET c$="abcdefghijk"
PRINT #1,c$;"|"
LSET d$="x"
PRINT #1,LEN(d$)
d$=STRING$(3000,"x")
PRINT #1,LEN(d$)
d$=d$+d$
PRINT #1,LEN(d$)
d$=""
PRINT #1,"compare";"a"<"B";"a"<CHR$(228);"ab">"a";""="";"a "="a"
PRINT #1,"mix ";
PRINT #1,a$+1
PRINT #1,a$-a$
x=a$
b$=5
PRINT #1,"dim"
PRINT #1,f(3);f(10)
PRINT #1,f(11)
PRINT #1,f(-1)
PRINT #1,f(1,1)
DIM f(20)
DIM g(3,4)
DIM g(3,4)
g(3,4)=7
g(2.5,1)=8
PRINT #1,g(3,4);g(2,1);g(3,1)
PRINT #1,LBOUND(g);UBOUND(g);UBOUND(g,1);UBOUND(g,2)
PRINT #1,UBOUND(g,3)
PRINT #1,UBOUND(g,0)
PRINT #1,UBOUND(none)
ERASE g
ERASE g
PRINT #1,g(1)
ERASE g
DIM g(-1)
DIM h%(2)
h%(1)=40000
h%(1)=2.5
PRINT #1,h%(1)
DIM n$(2)
n$(0)="zero":n$(2)="two"
SWAP n$(0),n$(2)
PRINT #1,n$(0);n$(1);n$(2)
SWAP a$,x
SWAP h%(1),x
SWAP h%(1),h%(2)
PRINT #1,h%(1);h%(2)
SWAP a,b
a=1
SWAP a,bb
SWAP bbb,a
PRINT #1,a;bb;bbb
PRINT #1,bc
SWAP a,bc
SWAP u(1),a
SWAP a,u(2)
OPTION BASE 1
DIM k(3)
PRINT #1,LBOUND(k);
PRINT #1,k(0)
OPTION BASE 0
CLOSE #1
SYSTEM
fail:
PRINT #1," error";ERR
RESUME NEXT
