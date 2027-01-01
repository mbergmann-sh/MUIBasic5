"""Makes tests/amigabasic/draw.bas: every drawing is read back with POINT."""
cases=[
('PSET fractions',"PSET (1.4,1.4):PSET (3.5,1.5):PSET (6.6,1.6):PSET (8.5,2.5):PSET (-.4,4),2:PSET (-.6,5),3"),
('PSET step',"PSET (5,5):PSET STEP(2,1),2:PSET STEP(2,1),3:PRESET STEP(-2,-1):PSET STEP(0,3)"),
('PSET outside',"PSET (-1,-1):PSET (500,2):PSET (2,500):PSET STEP(-498,-498)"),
('PSET colours',"PSET (0,0),0:PSET (1,0),1:PSET (2,0),2:PSET (3,0),3:PSET (4,0),4:PSET (5,0),5:PSET (6,0),-1"),
('LINE slopes',"LINE (0,0)-(39,10):LINE (0,23)-(10,0),2:LINE (39,23)-(20,12),3"),
('LINE back',"LINE (39,10)-(0,0):LINE (10,0)-(0,23),2"),
('LINE chain',"LINE (2,2)-(10,2):LINE -(10,10),2:LINE -STEP(-5,5),3:LINE STEP(2,0)-STEP(6,0)"),
('LINE fractions',"LINE (1.5,1.5)-(10.5,4.5):LINE (1.4,10.4)-(10.4,14.4),2"),
('LINE box',"LINE (2,2)-(12,8),1,b:LINE (30,20)-(20,10),2,bf:LINE (35,1)-(35,1),3,b"),
('LINE outside',"LINE (-10,-10)-(50,20):LINE (30,-5)-(60,15),2,b"),
('LINE box outside',"LINE (-5,10)-(5,30),3,bf"),
('LINE pattern',"PATTERN &HF0F0:LINE (0,1)-(39,1):LINE (39,3)-(0,3):LINE (2,5)-(20,20),2,b:LINE (25,5)-(38,20),3:PATTERN &HFFFF"),
('LINE pattern runs on',"PATTERN &HFF00:LINE (0,1)-(10,1):LINE -(30,1),2:LINE (0,5)-(5,20):LINE (0,22)-(39,22),3,bf:PATTERN &HFFFF"),
('CIRCLE',"CIRCLE (20,12),15"),
('CIRCLE aspect 1',"CIRCLE (20,12),10,2,,,1"),
('CIRCLE aspect 2',"CIRCLE (20,12),10,2,,,2"),
('CIRCLE aspect 5',"CIRCLE (20,12),10,2,,,5"),
('CIRCLE aspect .1',"CIRCLE (20,12),18,2,,,.1"),
('CIRCLE small',"CIRCLE (5,5),0:CIRCLE (15,5),1,2:CIRCLE (25,5),2,3:CIRCLE (35,5),3"),
('CIRCLE arc 0 1.5',"CIRCLE (20,12),18,1,0,1.5,.5"),
('CIRCLE arc 1.5 0',"CIRCLE (20,12),18,1,1.5,0,.5"),
('CIRCLE arc 3 5',"CIRCLE (20,12),18,1,3,5,.5"),
('CIRCLE pie',"CIRCLE (20,12),18,1,-.5,-2,.5"),
('CIRCLE pie 45',"CIRCLE (20,12),18,1,-.01,-1.570796,.5"),
('CIRCLE pie one side',"CIRCLE (20,12),18,1,-1,3,.5"),
('CIRCLE too far',"CIRCLE (20,12),18,1,0,7"),
('CIRCLE 2 pi',"CIRCLE (20,12),18,1,0,6.283186"),
('CIRCLE negative',"CIRCLE (20,12),-5"),
('CIRCLE negative aspect',"CIRCLE (20,12),9,1,,,-1"),
('CIRCLE then step',"CIRCLE (20,12),9:PSET STEP(0,0),3:LINE -(30,12),2"),
('CIRCLE outside',"CIRCLE (2,2),15"),
('PAINT',"CIRCLE (20,12),15,2:PAINT (20,12),3,2"),
('PAINT own border',"LINE (5,5)-(25,15),2,b:PAINT (10,10),2"),
('PAINT other border',"LINE (5,5)-(25,15),2,b:LINE (10,5)-(10,15),3:PAINT (7,7),1,2"),
('PAINT then step',"LINE (5,5)-(25,15),2,b:PAINT (10,10),2:PSET STEP(0,0),3"),
('PAINT outside',"PAINT (-5,-5),2"),
('PAINT pattern',"PATTERN ,f%:LINE (5,5)-(25,15),2,b:PAINT (10,10),3,2"),
('AREA',"AREA (5,5):AREA (30,5):AREA STEP(-10,15):AREAFILL"),
('AREA colour',"COLOR 2,3:AREA (5,5):AREA (30,5):AREA STEP(-10,15):AREAFILL:COLOR 1,0"),
('AREA invert',"LINE (10,0)-(20,23),2,bf:AREA (5,5):AREA (30,5):AREA (20,20):AREAFILL 1"),
('AREA pattern',"PATTERN ,f%:COLOR 2,3:AREA (5,5):AREA (30,5):AREA (20,20):AREAFILL:COLOR 1,0"),
('AREA two points',"AREA (5,5):AREA (30,5):AREAFILL"),
('AREA none',"AREAFILL"),
('AREA 2',"AREA (5,5):AREA (30,5):AREA (20,20):AREAFILL 2"),
('box pattern',"PATTERN ,f%:COLOR 2,3:LINE (3,3)-(30,20),1,bf:COLOR 1,0"),
('PUT',"LINE (1,1)-(9,5),3,b:GET (0,0)-(10,6),g%:PUT (20,10),g%:PUT (22,11),g%"),
('PUT PSET',"LINE (0,0)-(39,23),1,bf:LINE (1,1)-(9,5),2,b:GET (0,0)-(10,6),g%:PUT (20,10),g%,PSET:PUT (22,12),g%,PSET"),
('PUT PRESET',"LINE (1,1)-(9,5),2,b:GET (0,0)-(10,6),g%:PUT (20,10),g%,PRESET"),
('PUT AND',"LINE (1,1)-(9,5),3,bf:GET (0,0)-(10,6),g%:LINE (20,10)-(30,20),2,bf:PUT (22,12),g%,AND"),
('PUT OR',"LINE (1,1)-(9,5),1,b:GET (0,0)-(10,6),g%:LINE (20,10)-(30,20),2,bf:PUT (22,12),g%,OR"),
('PUT outside',"LINE (1,1)-(9,5),3,bf:GET (0,0)-(10,6),g%:PUT (35,20),g%:PUT (-3,10),g%"),
('GET too large',"GET (0,0)-(39,23),f%"),
('GET outside',"GET (-5,0)-(5,5),g%"),
('GET backwards',"PSET (1,1):GET (10,6)-(0,0),g%:PUT (20,10),g%"),
('SCROLL',"LINE (5,5)-(15,15),2,bf:SCROLL (0,0)-(39,23),3,2"),
('SCROLL back',"LINE (5,5)-(15,15),2,bf:SCROLL (4,4)-(20,20),-5,-4"),
('SCROLL far',"LINE (5,5)-(15,15),2,bf:SCROLL (4,4)-(20,20),30,0"),
('SCROLL background',"COLOR 1,3:LINE (5,5)-(15,15),2,bf:SCROLL (4,4)-(20,20),4,0:COLOR 1,0"),
('PRINT',"PRINT \"AbgM\";"),
('PRINT colour',"COLOR 2,3:LOCATE 2,2:PRINT \"xy\";:COLOR 1,0"),
('PRINT over',"LINE (0,0)-(39,23),2,bf:LOCATE 1,1:PRINT \"A B\";"),
('CLS colour',"COLOR 1,2:CLS:COLOR 1,0"),
]
L=["' Made by tests/amigabasic/mkdraw.py. Every drawing is read back with POINT.",
"ON ERROR GOTO fail",'OPEN "draw.out" FOR OUTPUT AS #1',
"DIM f%(7),g%(200)","FOR i%=0 TO 7:READ f%(i%):NEXT","DATA -3856,-3856,3855,3855,-21846,21845,255,-256",
'PRINT #1,"window 1";:FOR i%=0 TO 6:PRINT #1,WINDOW(i%);:NEXT:PRINT #1,',
'WINDOW 2,"draw",(20,40)-(220,120),16',
'PRINT #1,"window 2";:FOR i%=0 TO 6:PRINT #1,WINDOW(i%);:NEXT:PRINT #1,',
'PRINT #1,"outside";POINT(-1,0);POINT(0,-1);POINT(500,0);POINT(0,500);POINT(0,0)']
for n,(t,c) in enumerate(cases):
    L+=[f'PATTERN &HFFFF:COLOR 1,0:CLS:e%=0:t$="{t}"',c,'GOSUB show']
L+=['LINE (1,1)-(9,5),3,bf:PSET (0,0),2:GET (0,0)-(16,6),g%:PRINT #1,"GET data";:FOR i%=0 TO 32:PRINT #1," ";HEX$(g%(i%));:NEXT:PRINT #1,',
'FOR i%=4 TO 31 STEP 9:e%=0:WINDOW 3,"x",(0,20)-(100,60),i%:PRINT #1,"type";i%;WINDOW(1);WINDOW(2);WINDOW(3);e%:WINDOW CLOSE 3:NEXT',
'e%=0:WINDOW 3,"x",(0,20)-(900,60),16:PRINT #1,"too large";e%;WINDOW(1);WINDOW(2);WINDOW(3)',
'WINDOW CLOSE 3:PRINT #1,"after close";WINDOW(1)',
'e%=0:WINDOW OUTPUT 4:PRINT #1,"no window 4";e%;WINDOW(1)',
'CLOSE #1','SYSTEM',
'show:PRINT #1,"== ";t$;e%;WINDOW(4);WINDOW(5)',
'FOR y%=0 TO 23:a$="":FOR x%=0 TO 39:a$=a$+CHR$(46+POINT(x%,y%)+(POINT(x%,y%)>0)*-2):NEXT:PRINT #1,a$:NEXT:RETURN',
'fail:e%=ERR:RESUME NEXT']
open('tests/amigabasic/draw.bas','w',newline='\n').write('\n'.join(L)+'\n')
open('tests/amigabasic/pokes.bas','w',newline='\n').write('''' Limits of POKE and PEEK. Odd addresses come last.
ON ERROR GOTO fail
OPEN "pokes.out" FOR OUTPUT AS #1
DIM f%(3)
a&=VARPTR(f%(0))
POKE a&,255:PRINT #1,"255";e%;f%(0):e%=0
POKE a&,256:PRINT #1,"256";e%;f%(0):e%=0
POKE a&,-1:PRINT #1,"-1";e%;f%(0):e%=0
POKEW a&,65535&:PRINT #1,"65535";e%;f%(0):e%=0
POKEW a&,65536&:PRINT #1,"65536";e%;f%(0):e%=0
POKEW a&,-65536&:PRINT #1,"-65536";e%;f%(0):e%=0
POKEW a&,-32769&:PRINT #1,"-32769";e%;f%(0):e%=0
POKEL a&,3E9:PRINT #1,"3E9";e%;f%(0):e%=0
POKEW a&,2.5:PRINT #1,"2.5";e%;f%(0):e%=0
PRINT #1,"VARPTR";PEEKW(VARPTR(new.one%));e%:e%=0
a$="abc":PRINT #1,"descriptor";PEEK(VARPTR(a$));PEEK(VARPTR(a$)+1);SADD(a$)-PEEKL(VARPTR(a$)+2);e%:e%=0
CLOSE #1:OPEN "pokes2.out" FOR OUTPUT AS #1
x=PEEKW(a&+1):PRINT #1,"PEEKW odd";e%:e%=0:CLOSE #1:OPEN "pokes2.out" FOR APPEND AS #1
x=PEEKL(a&+1):PRINT #1,"PEEKL odd";e%:e%=0:CLOSE #1:OPEN "pokes2.out" FOR APPEND AS #1
POKEW a&+1,1:PRINT #1,"POKEW odd";e%:e%=0:CLOSE #1:OPEN "pokes2.out" FOR APPEND AS #1
POKEL a&+1,1:PRINT #1,"POKEL odd";e%:e%=0
CLOSE #1
SYSTEM
fail:e%=ERR:RESUME NEXT
''')
