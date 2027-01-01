' SINGLE and DOUBLE: the routines of compiled code against those of the
' interpreter, bit by bit. Limits first, then numbers from RND.
ON ERROR GOTO fail
OPEN "real.out" FOR OUTPUT AS #1
DEF FNh$(x)=HEX$(CVL(MKS$(x)))
DEF FNd$(x#)=HEX$(CVL(LEFT$(MKD$(x#),4)))+"."+HEX$(CVL(RIGHT$(MKD$(x#),4)))
DIM v(19),w#(13),m(3,2),m3#(2,1,2),q%(4)
FOR i%=0 TO 19:READ v(i%):NEXT
DATA 0,1,-1,.5,-.5,1.5,2.5,-2.5,3,.1,16777215,-16777216,32767.5,-32768.5
DATA 2147483000,3E9,1E38,-3E38,1.2E-38,-1E-30
FOR i%=0 TO 13:READ w#(i%):NEXT
DATA 0,1,-1,.5,2.5,-3.5,.1#,2147483647.5#,-2147483648#,1D300,-1D300,1D-300,3D38,9007199254740993#
' every pair
FOR i%=0 TO 19:FOR k%=0 TO 19
a=v(i%):b=v(k%)
r=7:r=a+b:PRINT #1,FNh$(r);" ";:r=7:r=a-b:PRINT #1,FNh$(r);" ";
r=7:r=a*b:PRINT #1,FNh$(r);" ";:r=7:r=a/b:PRINT #1,FNh$(r);" ";
c%=(a<b)+2*(a=b)+4*(a>b)+8*(a<=b)+16*(a>=b)+32*(a<>b):PRINT #1,c%;
IF a<b THEN PRINT #1,"<"; ELSE PRINT #1,">=";
IF a=b THEN PRINT #1,"=" ELSE PRINT #1,"<>"
NEXT:NEXT
FOR i%=0 TO 13:FOR k%=0 TO 13
a#=w#(i%):b#=w#(k%)
r#=7:r#=a#+b#:PRINT #1,FNd$(r#);" ";:r#=7:r#=a#-b#:PRINT #1,FNd$(r#);" ";
r#=7:r#=a#*b#:PRINT #1,FNd$(r#);" ";:r#=7:r#=a#/b#:PRINT #1,FNd$(r#);" ";
c%=(a#<b#)+2*(a#=b#)+4*(a#>b#)+8*(a#<=b#)+16*(a#>=b#)+32*(a#<>b#):PRINT #1,c%
NEXT:NEXT
' one number: types, INT, FIX, ABS, functions
FOR i%=0 TO 19
a=v(i%):PRINT #1,a;:GOSUB one
NEXT
FOR i%=0 TO 13
a#=w#(i%):PRINT #1,a#;
r%=7:r%=a#:PRINT #1,r%;:r&=7:r&=a#:PRINT #1,r&;:r=7:r=a#:PRINT #1,FNh$(r);" ";
r#=7:r#=INT(a#):PRINT #1,FNd$(r#);" ";:r#=7:r#=FIX(a#):PRINT #1,FNd$(r#);" ";
r#=7:r#=ABS(a#):PRINT #1,FNd$(r#);" ";:r#=7:r#=-a#:PRINT #1,FNd$(r#);" ";
r#=7:r#=SQR(a#):PRINT #1,FNd$(r#);" ";:r#=7:r#=SIN(a#):PRINT #1,FNd$(r#);" ";
r#=7:r#=EXP(a#):PRINT #1,FNd$(r#);" ";:r#=7:r#=LOG(a#):PRINT #1,FNd$(r#);" ";
r#=7:r#=a#^3:PRINT #1,FNd$(r#);" ";:r%=7:r%=SGN(a#):PRINT #1,r%
NEXT
FOR i%=1 TO 6:READ l&
r=7:r=l&:PRINT #1,FNh$(r);" ";:r#=7:r#=l&:PRINT #1,FNd$(r#);" ";
r#=l&/3:PRINT #1,FNd$(r#);" ";:r=l&*.5:PRINT #1,FNh$(r);" ";
r%=7:r%=ABS(l&):r&=7:r&=ABS(l&):PRINT #1,r%;r&:NEXT
DATA 0,1,-3,16777217,2147483647,-2147483648
' numbers of all sizes
RANDOMIZE 5
FOR n%=1 TO 400
e%=INT(RND*50)-25:a=(RND-.5)*2^e%:IF n% AND 1 THEN e%=INT(RND*50)-25
b=(RND-.5)*2^e%:l&=(RND-.5)*2^INT(RND*31):a#=(RND+RND/3#)*2^e%:b#=(RND-.7#)*a
r=a+b:PRINT #1,FNh$(r);" ";:r=a-b:PRINT #1,FNh$(r);" ";:r=a*b:PRINT #1,FNh$(r);" ";
r=a/b:PRINT #1,FNh$(r);" ";:r=l&:PRINT #1,FNh$(r);" ";:r=a#:PRINT #1,FNh$(r);" ";
r=INT(a):PRINT #1,FNh$(r);" ";:r=FIX(b):PRINT #1,FNh$(r);" ";:r&=a*100:PRINT #1,r&;
r&=a#:PRINT #1,r&;:r#=a+b#*l&:PRINT #1,FNd$(r#);" ";:r#=a#/b#-a:PRINT #1,FNd$(r#);
PRINT #1,(a<b);(a#>b#)
NEXT
' RND is not drawn twice, even if the fast code gives up behind it
x%=RND*100000:PRINT #1,x%;:x%=RND*1000:PRINT #1,x%;:IF RND<.5 THEN PRINT #1,"small";
q%(RND*9)=1:x=INT(RND*6)+1:PRINT #1,x;RND(0)
' arrays with more dimensions
FOR i=0 TO 3:FOR k=0 TO 2:m(i,k)=i+k/8:NEXT:NEXT
FOR i%=0 TO 2:FOR k%=0 TO 1:FOR j%=0 TO 2:m3#(i%,k%,j%)=i%*100+k%*10+j%+.5#:NEXT:NEXT:NEXT
m(1,1)=m(3,2)*m(2,1)+m3#(2,1,2):PRINT #1,m(1,1);m3#(1,1,0);m3#(0,1,2);m3#(2,0,1)
x=m(4,0):x=m(0,3):x=m(-1,0):m3#(2,2,0)=1
' loops
FOR i=1 TO 2 STEP .25:PRINT #1,i;:NEXT:PRINT #1,i
FOR i=2 TO 1 STEP -.3:PRINT #1,i;:NEXT:PRINT #1,i
FOR i#=0 TO 1 STEP .1#:PRINT #1,i#;:NEXT:PRINT #1,i#
s=-.5:FOR i=1 TO 0 STEP s:PRINT #1,i;:NEXT:PRINT #1,i
s#=.5:FOR i#=1 TO 2 STEP s#:PRINT #1,i#;:NEXT:PRINT #1,i#
s=0:FOR i=1 TO 2 STEP s:n%=n%+1:IF n%>410 THEN i=5
NEXT:PRINT #1,i;n%
FOR i=3E38 TO 3.3E38 STEP 2E37:PRINT #1,i;:NEXT:PRINT #1,i
IF .5 THEN PRINT #1,"yes";
x=0:IF x THEN PRINT #1,"no";
x=-x:IF x THEN PRINT #1,"no";
x#=1D-200:IF x# THEN PRINT #1,"yes"
p=1.5:p#=2.25:both p,p#:PRINT #1,p;p#
both (p),p#:PRINT #1,p;p#
CLOSE #1
SYSTEM
one:
r%=7:r%=a:PRINT #1,r%;:r&=7:r&=a:PRINT #1,r&;:r#=7:r#=a:PRINT #1,FNd$(r#);" ";
r=7:r=INT(a):PRINT #1,FNh$(r);" ";:r=7:r=FIX(a):PRINT #1,FNh$(r);" ";
r=7:r=ABS(a):PRINT #1,FNh$(r);" ";:r=7:r=-a:PRINT #1,FNh$(r);" ";
r=7:r=SQR(a):PRINT #1,FNh$(r);" ";:r=7:r=COS(a):PRINT #1,FNh$(r);" ";
r=7:r=EXP(a):PRINT #1,FNh$(r);" ";:r=7:r=LOG(a):PRINT #1,FNh$(r);" ";
r=7:r=a^2:PRINT #1,FNh$(r);" ";:r=7:r=2^a:PRINT #1,FNh$(r);" ";
r=7:r=ATN(a):PRINT #1,FNh$(r);" ";:r%=7:r%=a MOD 7:PRINT #1,r%;
r%=7:r%=a\3:PRINT #1,r%;:r%=7:r%=a AND 255:PRINT #1,r%;:r%=7:r%=NOT a:PRINT #1,r%
RETURN
fail:PRINT #1,"[";ERR;"]";:RESUME NEXT
SUB both(x,y#) STATIC
x=x+y#:y#=y#*x-x:z=z+x
FOR x=1 TO 2:y#=y#+x:NEXT
PRINT #1,x;y#;z;
END SUB
