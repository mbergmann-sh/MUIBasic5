#!/usr/bin/env python3
"""Direct mode: lines typed, and what has to come back."""
import os
import subprocess
import sys
import tempfile

# (typed, expected output without the prompts)
SESSIONS = [
    ('variables stay from line to line', r'''
a=5
b$="x"
PRINT a*2;b$
DIM c(3):c(3)=7
PRINT c(3)
SWAP a,c(3):PRINT a;c(3)
FOR i=1 TO 3:PRINT i;:NEXT:PRINT
''', ' 10 x\n 7 \n 7  5 \n 1  2  3 \n'),
    ('line numbers, RUN, LIST, DELETE', r'''
20 PRINT "two"
10 PRINT "one"
30 PRINT "three"
20 PRINT "zwei"
LIST
RUN
30
DELETE 10
LIST
LIST 20-
LIST 99
''', '10 PRINT "one"\n20 PRINT "zwei"\n30 PRINT "three"\none\nzwei\nthree\n'
        '20 PRINT "zwei"\n20 PRINT "zwei"\nerror 8: Undefined label\n'),
    ('STOP, a look at the variables, CONT', r'''
10 FOR i=1 TO 3:IF i=2 THEN STOP
20 PRINT i;n:NEXT
RUN
PRINT "i is";i
n=9
q=1:r=2
CONT
CONT
''', ' 1  0 \nprogram:1: STOP\ni is 2 \n 2  9 \n 3  9 \nerror 17: Can\'t continue\n'),
    ('errors do not end it', r'''
PRINT 1/0
x=
FOR i=1 TO 2
DEF FNa(x)=x
nosuch
PRINT "still here"
''', 'error 11: Division by zero\nerror 22: Missing operand\n'
        'line:1:1: block without end: FOR\nerror 12: Illegal direct\n'
        'error 35: Undefined subprogram\nstill here\n'),
    ('SAVE, NEW, LOAD, MERGE', r'''
10 PRINT "saved"
SAVE "p.bas",A
SAVE "q.bas"
NEW
LIST
LOAD "p.bas",R
LOAD "q.bas"
20 PRINT "more"
NEW
LOAD "q.bas"
LIST
30 PRINT "end"
MERGE "p.bas"
LIST
''', 'saved\n10 PRINT "saved"\n10 PRINT "saved"\n30 PRINT "end"\n10 PRINT "saved"\n'),
    ('a program with an error does not block the line', r'''
10 WHILE 1
PRINT "works"
RUN
''', 'works\nprogram:1:4: block without end: WHILE\n'),
    ('GOTO into the program and SUBs', r'''
10 PRINT "ten":END
20 SUB s(x) STATIC
30 n=n+1:PRINT x;n
40 END SUB
GOTO 10
s 2!
a=4:s a
''', 'ten\n 2  1 \n 4  2 \n'),
    ('LET, REM, DEF FN with a blank', r'''
10 DEF FN twice(x)=2*x:REM PRINT "not this"
20 LET a=FN twice(4)
30 PRINT a;FNtwice(1):' nor this
RUN
''', ' 8  2 \n'),
    ('INPUT', r'''
INPUT "name";a$,b
Joe,x
Joe,5
PRINT a$;b
LINE INPUT "line ";a$
one, "two"
PRINT a$
''', 'name? ?Redo from start\nname? Joe 5 \nline one, "two"\n'),
]


def main():
    tool = os.path.abspath(sys.argv[1])
    bad = 0
    for name, typed, want in SESSIONS:
        with tempfile.TemporaryDirectory() as d:
            r = subprocess.run([tool], cwd=d, input=typed[1:] + 'SYSTEM\n',
                               stdout=subprocess.PIPE, stderr=subprocess.STDOUT,
                               universal_newlines=True, timeout=60)
        got = r.stdout.replace('MUIBasic5, direct mode. SYSTEM leaves.\n', '')
        got = got.replace('Ok\n', '')
        if got != want or r.returncode:
            bad += 1
            print('%s: exit code %d\n--- wanted\n%s--- got\n%s'
                  % (name, r.returncode, want, got))
    print('direct mode: %d good, %d wrong' % (len(SESSIONS) - bad, bad))
    return 1 if bad else 0


if __name__ == '__main__':
    sys.exit(main())
