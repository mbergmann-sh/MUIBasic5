REM subprograms
ON ERROR GOTO fail
OPEN "subs.out" FOR OUTPUT AS #1
DIM SHARED glob
DIM v(5),t$(2)
glob=7:x=1:y=2:part=3
CALL plain
CALL plain
plain
PRINT #1,"main";x;y;glob;part
CALL add(x,y)
PRINT #1,"ref";x;y
CALL add((x),y)
PRINT #1,"value";x;y
CALL add(x+0,y)
PRINT #1,"expression";x;y
v(2)=5
add v(2),x
PRINT #1,"element";v(2);x
fill v(),3
PRINT #1,"array";v(0);v(3);v(5)
names t$()
PRINT #1,t$(1)
a$="abc"
txt a$
PRINT #1,a$
txt "const"
i%=3
ints i%
PRINT #1,i%
ints 3
ints x
ints (x)
add 1!,2!
add 1,2
leave 1!
leave -1!
again 3!
PRINT #1,"nested"
outer
early
PRINT #1,"handler"
bad
PRINT #1,"behind bad"
two x,x
PRINT #1,"two";x
add x
nosuch
CALL nosuch(1)
PRINT #1,"end"
CLOSE #1
SYSTEM
fail:
PRINT #1," error";ERR
RESUME NEXT
SUB plain STATIC
SHARED part
n=n+1
x=x+10
PRINT #1,"plain";n;x;y;glob;part
part=part+1:glob=glob+1
END SUB
SUB add(a,b) STATIC
a=a+b
b=b+1
END SUB
SUB fill(f(1),n) STATIC
FOR i=0 TO UBOUND(f):f(i)=i*n:NEXT
END SUB
SUB names(n$()) STATIC
n$(1)="one"
END SUB
SUB txt(t$) STATIC
PRINT #1,t$;LEN(t$)
t$=t$+"!"
END SUB
SUB ints(n%) STATIC
n%=n%+1
PRINT #1,"ints";n%
END SUB
SUB leave(n) STATIC
IF n>0 THEN EXIT SUB
PRINT #1,"not left"
END SUB
SUB again(n) STATIC
PRINT #1,"again";n
IF n>0 THEN again n-1
PRINT #1,"back";n
END SUB
SUB outer STATIC
z=5
CALL add(z,z)
PRINT #1,"outer";z
END SUB
SUB early STATIC
GOSUB inside
PRINT #1,"early"
EXIT SUB
inside:
PRINT #1,"inside"
RETURN
END SUB
SUB bad STATIC
x=1/0
PRINT #1,"still in bad"
END SUB
SUB two(a,b) STATIC
a=a+1
b=b+1
PRINT #1,a;b
END SUB
