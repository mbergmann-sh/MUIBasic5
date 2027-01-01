#!/usr/bin/env python3
"""Which forms of a statement does AmigaBASIC take?

  syntax.py make DIR       programs DIR/syntax1.bas ... that try every form once
  syntax.py compare FILE   our parser (build/mb5.host) against the collected
                           results, original/syntax.out

Run the programs with one form only by run-amigabasic.ps1 -Alone: some end with
a requester. SHARED outside a SUB for instance is refused before the start
("Statement illegal outside subprogram").

The program writes "form =>number of the error", 0 for none. Error 2 is the
syntax error, 22 a missing operand; 13, 8, 18, 35 and 37 we find too: types,
unknown labels, FN and SUB, number of arguments. All others mean that the form was understood.
"""
import glob
import os
import subprocess
import sys
import tempfile

FORMS = r'''
POKEW(a&)=5
POKEW (a&),5
POKEW a&,5
POKEL a&,5
POKE a&,5
COLOR 1
COLOR 1,0
COLOR ,0
COLOR
COLOR 1,0,1
LOCATE 1
LOCATE 1,2
LOCATE ,2
LOCATE
LOCATE 1,2,3
CLS
BEEP
PSET (1,2)
PSET (1,2),1
PSET STEP(1,2)
PSET 1,2
PRESET (1,2)
PRESET (1,2),1
PSET (1,2),
LINE (1,2)-(3,4)
LINE -(3,4)
LINE (1,2)-STEP(3,4),1
LINE STEP(1,2)-(3,4),1,b
LINE (1,2)-(3,4),,bf
LINE (1,2)-(3,4),1,bx
LINE (1,2)-(3,4),1,b,2
LINE (1,2)
CIRCLE (50,50),9
CIRCLE (50,50),9,1
CIRCLE (50,50),9,,1,2
CIRCLE (50,50),9,1,1,2,.5
CIRCLE (50,50),9,,,,.5
CIRCLE STEP(5,5),9
CIRCLE (50,50)
CIRCLE (50,50),9,1,1,2,.5,1
PAINT (50,50)
PAINT (50,50),1
PAINT (50,50),1,1
PAINT (50,50),,1
PAINT STEP(5,5),1
AREA (1,2)
AREA STEP(9,0)
AREA STEP(0,9)
AREAFILL
AREAFILL 1
PATTERN &HFFFF
PATTERN &HFFFF,p%
PATTERN ,p%
PATTERN ,p%()
PATTERN
PALETTE 1,.5,.5,.5
PALETTE 1,.5,.5
GET (0,0)-(9,9),g%
GET (0,0)-(9,9),g%()
GET (0,0)-(9,9),g%(0)
GET (0,0)-STEP(9,9),g%
PUT (0,0),g%
PUT (0,0),g%(0)
PUT (0,0),g%,XOR
PUT (0,0),g%,PSET
PUT (0,0),g%,OR
PUT (0,0),g%,PRESET
PUT (0,0),g%,AND
PUT (0,0),g%,1
PUT STEP(1,1),g%
SCROLL (0,0)-(9,9),1,1
SCROLL (0,0)-(9,9),1
WINDOW 2
WINDOW 2,"a"
WINDOW 2,"a",(0,0)-(200,50)
WINDOW 2,"a",(0,0)-(200,50),15
WINDOW 2,,(0,0)-(200,50),15,-1
WINDOW 2,,,15
WINDOW OUTPUT 1
WINDOW OUTPUT 2
WINDOW CLOSE 2
WINDOW 1
WINDOW CLOSE
SCREEN 1,320,200,1,1
SCREEN CLOSE 1
SCREEN 1,320,200,1
MENU 1,0,1,"a"
MENU 1,1,1,"b"
MENU 1,1,0
MENU 1,1
MENU RESET
MENU ON
MENU OFF
MENU STOP
MENU
MOUSE ON
MOUSE OFF
TIMER ON
TIMER OFF
TIMER STOP
BREAK ON
BREAK OFF
COLLISION ON
COLLISION OFF
MOUSE
SOUND 440,1
SOUND 440,1,9
SOUND 440,1,,1
SOUND 440,1,9,1
SOUND 440
SOUND WAIT
SOUND RESUME
WAVE 0,SIN
WAVE 0,g%
WAVE 0
WIDTH 80
WIDTH 80,10
WIDTH ,10
WIDTH #1,255
WIDTH "SCRN:",80
WIDTH "SCRN:",80,10
WIDTH
OBJECT.X 1,5
OBJECT.VX 1,5
OBJECT.AX 1,5
OBJECT.ON
OBJECT.ON 1
OBJECT.ON 1,2
OBJECT.OFF
OBJECT.START
OBJECT.STOP
OBJECT.CLOSE
OBJECT.CLOSE 1
OBJECT.CLIP (0,0)-(50,50)
OBJECT.HIT 1,1,1
OBJECT.HIT 1,,1
OBJECT.HIT 1
OBJECT.PLANES 1,1,1
OBJECT.PLANES 1,,1
OBJECT.PRIORITY 1,1
OBJECT.SHAPE 1,a$
OBJECT.SHAPE 1,2
OBJECT.X 1
SWAP a,b
SWAP a b
RANDOMIZE 1
RANDOMIZE TIMER
LSET a$="b"
RSET a$="b"
LSET a$,"b"
MID$(a$,1)="b"
MID$(a$,1,1)="b"
LET a=1
LET a$="abc"
ERASE e
ERASE e,f
ERASE g()
DIM e(5)
DIM f(5),h(2,2)
DIM k
RESTORE
READ a
READ a$,b
ERROR 5
ERROR
CHDIR ":"
OPEN "x1" FOR OUTPUT AS 2
CLOSE 2
OPEN "x1" FOR INPUT AS #2
CLOSE #2
OPEN "x1" FOR APPEND AS #2
CLOSE #2,#3
OPEN "x1" FOR OUTPUT AS #2 LEN=100
CLOSE#2
OPEN "O",#2,"x1"
PRINT #2,1,2
PRINT #2,USING "##";1
PRINT #2
PRINT #2 1
WRITE #2,1,"a"
WRITE #2
CLOSE 2
OPEN "O",2,"x1",100
CLOSE 2
OPEN "R",#2,"x2",20
FIELD #2,5 AS r$,5 AS s$
FIELD 2,5 AS r$
FIELD #2,5 r$
PUT #2
PUT #2,1
PUT 2,1
GET #2,1
GET 2
CLOSE 2
OPEN "x2" AS #2 LEN=20
CLOSE 2
OPEN "x2"
OPEN "x1" FOR INPUT AS 2
INPUT #2,a$
LINE INPUT #2,a$
INPUT #2 a$
CLOSE 2
NAME "x1" AS "x3"
NAME "x3","x1"
KILL "x3"
KILL "x2"
PRINT 1 2
PRINT 1,,2
PRINT ;1
PRINT "a""b"
PRINT USING "##";1;2
PRINT USING "##",1
PRINT USING "##";
PRINT TAB(5);1
PRINT SPC(5);1
PRINT PTAB(50);1
WRITE 1,2
WRITE 1;2
WRITE
a=(1
a=1)
a=1+
a=ABS 1
a=ABS(1,2)
a=ABS()
a=RND
a=RND(1)
a=FRE(0)
a=FRE
a=FRE("")
a=POS(0)
a=POS
a=CSRLIN
a=CSRLIN(0)
a=LPOS(0)
a=TIMER
a=TIMER(0)
a=POINT(1,1)
a=POINT (1,1)
a=WINDOW(1)
a=WINDOW
a=MOUSE(0)
a=MENU(0)
a=STICK(0)
a=STRIG(0)
a=COLLISION(0)
a=ERR+ERL
a=LBOUND(g%)
a=UBOUND(g%)
a=UBOUND(g%,1)
a=UBOUND(g%())
a=VARPTR(a)
a=VARPTR(g%(0))
a=VARPTR(g%)
a=SADD(a$)
a=INSTR("abc","b")
a=INSTR(1,"abc","b")
a=INSTR(1,"abc","b",1)
a=INSTR("abc")
a=LEN("a")
a=EOF(1)
a=LOC(1)
a=LOF(1)
a=EOF(#1)
a=LOF(#1)
a$=MID$("abc",2)
a$=MID$("abc",2,1)
a$=LEFT$("abc",2)
a$=LEFT$("abc")
a$=STRING$(3,65)
a$=STRING$(3,"a")
a$=STRING$(3)
a$=SPACE$(3)
a$=INKEY$
a$=INPUT$(1,#1)
a$=INPUT$(1,1)
a$=DATE$
a$=TIME$
TIME$="10:00:00"
DATE$="01-01-1990"
a$=UCASE$("a")
a$=CHR$(65,66)
a$=MKI$(1)+MKL$(1)+MKS$(1)+MKD$(1)
a=CVI("aa")+CVL("aaaa")
a=NOT 1
a=NOT NOT 1
a=1 AND NOT 1
a=2^-1
a=- -1
a=+1
a=1=<2
a=1><2
a=1=>2
a$=1
a$="a"+1
a$="a"*2
a$="a"-"b"
a="a"<"b"
a=NOT "a"
a=-"a"
a=color
a%=1.5
name=1
name%=1
color%=1
IF a THEN a=1
IF a THEN a=1:b=2 ELSE b=3
IF a THEN ELSE b=3
IF 1 THEN a=1:ELSE a=2
IF a a=1
FOR i=1 TO 2:NEXT
FOR i=1 TO 2:NEXT i
FOR i=1 TO 2 STEP 1:NEXT
FOR i=1 TO 2:FOR j=1 TO 2:NEXT j,i
FOR i=1 TO 2:FOR j=1 TO 2:NEXT:NEXT
FOR i=1,2:NEXT
WHILE 0:WEND
ON 0 GOTO q,q
ON 3 GOTO q
ON 0 GOSUB q
ON TIMER(5) GOSUB q
ON TIMER GOSUB q
ON MOUSE GOSUB q
ON MENU GOSUB q
ON BREAK GOSUB q
ON COLLISION GOSUB q
ON MOUSE GOTO q
ON MOUSE GOSUB 0
ON 1 CALL sb
GOSUB q
GOSUB q,q
CALL sb
CALL sb()
sb
sb 1
CALL s1(1)
s1 1
s1(1)
s1 (1)
CALL s1 1
CALL s1(1,2)
s2 1,2
s2 (1),2
s2 (1),(2)
a=FNd(1)
a=FN d(1)
a=FNe
a=FNd
a=FNx(1)
DEF FNz(x)=x
DEF FN y(x)=x
DEF FNw=5
DEF FNv
DEF FNv$(x$)=x$+"a"
DEFINT q
DEFINT q-r
DEFINT q-r,t
DEFINT qq
DEFINT 1
OPTION BASE 0
OPTION BASE 2
OPTION BASE
OPTION 1
LIBRARY CLOSE
REM x
DATA 1,2
a=1 b=2
a=1 'x
:::a=1
?1
?
q$="a'b"
COMMON a
s1 1!
s1 a
s1 a%
s1 (a%)
s1 a%+1!
s1 "a"
s2 a,1!
OBJECT.PLANES 1
PUT (0,0)-(5,5),g%
a=LOC(#1)
ERASE p%()
LINE (1,2),1
LINE INPUT a
GET #1
x=1:LET x$="a"
MENU 1
PALETTE 1
WINDOW 2,"a",,15
SCROLL STEP(0,0)-(9,9),1,1
OBJECT.CLIP STEP(0,0)-(5,5)
GET STEP(0,0)-(9,9),g%
'''.strip('\n').split('\n')
# One of these ends the program without a message, or stops it before it starts.
# So they come last, each in a program of its own.
RISKY = [
    'a=1==2',
    'a=1>=<2',
    'a=1 - -1',
    'a=1*-1',
    'a=&HFF AND 1',
    'a=&17',
    'a=&O17',
    'a=1.5 2',
    'a=.5 .5',
    'a="a"',
    'IF a GOTO',
    # blocks and labels: a missing result file means that it did not start
    'FOR i=1 TO 2', 'NEXT', 'WHILE 0', 'WEND', 'IF a THEN', 'END IF', 'SUB t STATIC',
    'GOTO nolabel', 'IF 0 THEN nolabel', 'SHARED a',
    'IF 1 THEN sb', 'IF 1 THEN sb ELSE a=1', 'nosub', 'nosub 1', 'CALL nosub', 'CALL nosub(1)']
STARTS = ['COLOR 1', 'PALETTE 1,.5,.5,.5', 'MENU 1,0,1,"a"', 'SWAP a,b', 'PRINT 1 2', 'a=LEN("a")',
          'a=NOT 1', 'a$=1', 'FOR i=1 TO 2:NEXT', 'DEF FNz(x)=x']

HEAD = r'''REM syntax: made by syntax.py
DEF FNd(x)=x*2
DEF FNe=3
DIM g%(200),p%(7),e(3),f(3)
FOR i=0 TO 7:p%(i)=-1:NEXT
ON ERROR GOTO fail
OPEN "syntax%s.out" FOR OUTPUT AS #1
'''
TAIL = r'''CLOSE
SYSTEM
res:
IF er<>0 THEN PRINT #1,er ELSE PRINT #1,0
er=0:RETURN
q:
RETURN
fail:
IF er=0 THEN er=ERR
RESUME NEXT
DATA 1,2,3,4,5,6,7,8,9
SUB sb STATIC
END SUB
SUB s1(x) STATIC
END SUB
SUB s2(x,y) STATIC
END SUB
'''


def quoted(s):
    return '"' + s.replace('"', '"+CHR$(34)+"') + '"'


def make(where):
    parts = []
    for f in FORMS:
        if f in STARTS or not parts:
            parts.append([])
        parts[-1].append(f)
    for i, part in enumerate(parts + [[f] for f in RISKY], 1):
        out = HEAD.replace('%s', str(i))
        for f in part:
            out += 'a&=VARPTR(g%(0))\nPRINT #1,' + quoted(f + ' =>') + ';\nCLOSE #1:OPEN "syntax%d.out" FOR APPEND AS #1\n' % i + f + '\nGOSUB res\n'
        with open('%s/syntax%d.bas' % (where, i), 'w', newline='\n') as o:
            o.write(out + TAIL)


# Where we differ on purpose.
KNOWN = {
    'ERASE g()': 'the original finds no g first (38); with an array it is a syntax error',
    'PRINT #2 1': 'the original finds no open file 2 first (52) and looks no further',
    'GOSUB q,q': 'a slip; the original only notices it where RETURN comes back',
    'DEF FNv': 'a slip without any meaning',
    'DEFINT qq': 'a slip; only the first letter can count',
    'IF a GOTO': 'not reached: a is 0, the original checks only what it executes',
    'IF 0 THEN nolabel': 'not reached either',
    'CALL sb()': 'taken; harmless, and written by everybody who knows C',
}


def compare(name):
    """Result file: form => error number, or "start" if the program was refused
    before it started, or "hangs"."""
    seen = {}
    for line in open(name, encoding='latin-1'):
        if ' => ' in line:
            form, err = line.rstrip('\n').rsplit(' => ', 1)
            seen[form] = err.strip()
    differ, missing = 0, []
    for f in FORMS + RISKY:
        if seen.get(f, 'hangs') == 'hangs':
            missing.append(f)
            continue
        with tempfile.NamedTemporaryFile('w', suffix='.bas', delete=False) as t:
            t.write(HEAD + f + '\n' + TAIL)
        r = subprocess.run(['build/mb5.host', '--check', t.name], capture_output=True, text=True)
        os.unlink(t.name)
        refused = seen[f] in ('2', '8', '13', '18', '22', '35', '37', 'start')
        if refused != (r.returncode != 0) and f not in KNOWN:
            differ += 1
            ours = r.stdout.split('\n')[0].split(': ', 1)
            print('%-40s original %5s   ours: %s' % (f, seen[f], ours[1] if len(ours) > 1 else 'ok'))
    if missing:
        print('not measured: ' + ' | '.join(missing))
    print('statements: %d as the original, %d different, %d different on purpose, %d not measured'
          % (len(FORMS + RISKY) - differ - len(missing) - len(KNOWN), differ, len(KNOWN), len(missing)))
    return differ != 0


if __name__ == '__main__':
    if sys.argv[1] == 'make':
        make(sys.argv[2])
    else:
        sys.exit(compare(sys.argv[2]))
