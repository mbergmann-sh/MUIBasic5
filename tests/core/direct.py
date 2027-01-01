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
        '20 PRINT "zwei"\n20 PRINT "zwei"\nerror 5: Illegal function call\n'),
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
    # TIMER is too large for RANDOMIZE after 9:06, but has a form of its own
    ('RANDOMIZE TIMER at any time of the day', r'''
RANDOMIZE TIMER:PRINT "good"
RANDOMIZE 40000!
''', 'good\nerror 6: Overflow\n'),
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


def keys(tool):
    """INKEY$ and INPUT$ on a terminal."""
    import pty
    import time
    with tempfile.TemporaryDirectory() as d:
        with open(d + '/k.bas', 'w') as f:
            f.write('a$=INKEY$:PRINT "[";a$;"]"\n'
                    'w:a$=INKEY$:IF a$="" THEN w\n'
                    'PRINT "got ";a$:b$=INPUT$(2):PRINT b$\n'
                    'INPUT x:PRINT x+1\n')
        pid, fd = pty.fork()
        if not pid:
            os.chdir(d)
            os.execv(tool, [tool, '--run', 'k.bas'])
        got = ''
        for wait, send in (('[]', 'q'), ('got q', 'rs'), ('? ', '41\n'), ('42', '')):
            end = time.time() + 10
            while wait not in got and time.time() < end:
                try:
                    got += os.read(fd, 1000).decode('latin-1')
                except OSError:
                    break
            os.write(fd, send.encode()) if send else None
        good = os.waitpid(pid, 0)[1] == 0 and 'rs\r\n' in got and ' 42 ' in got
    if not good:
        print('keys: got', repr(got))
    return not good


SESSIONS += [
    ('LIST of parts, into a file, LLIST', r'''
10 a=1
20 b=2
30 c=3
LIST -20
LIST 10-20
LIST 20
LIST ,"l.txt"
LIST 30,"SCRN:"
LLIST 20-
OPEN "l.txt" FOR INPUT AS #1
LINE INPUT #1,a$:PRINT a$
CLOSE
''', '10 a=1\n20 b=2\n10 a=1\n20 b=2\n20 b=2\n30 c=3\n10 a=1\n'
        '[printer]20 b=2\n30 c=3\n'),
    ('commands on the text inside a program', r'''
10 PRINT "a"
20 LIST 10
30 PRINT "b"
40 ON ERROR GOTO 90
50 MERGE "missing.bas"
60 RUN "missing.bas"
70 DELETE 10
80 PRINT "never"
90 PRINT ERR:RESUME NEXT
RUN
LIST -30
''', 'a\n10 PRINT "a"\nb\n 53 \n 53 \n20 LIST 10\n30 PRINT "b"\n'),
    ('MERGE ends a program, LOAD with R keeps files open', r'''
100 PRINT #1,"two":CLOSE:PRINT "loaded"
SAVE "b.bas",A
NEW
10 OPEN "x.txt" FOR OUTPUT AS #1
20 PRINT #1,"one"
30 LOAD "b.bas",R
RUN
LIST
5 MERGE "b.bas":PRINT "never"
RUN
LIST
OPEN "x.txt" FOR INPUT AS #1:INPUT #1,a$,b$:PRINT a$;b$:CLOSE
''', 'loaded\n100 PRINT #1,"two":CLOSE:PRINT "loaded"\n'
        '5 MERGE "b.bas":PRINT "never"\n'
        '100 PRINT #1,"two":CLOSE:PRINT "loaded"\n'
        '100 PRINT #1,"two":CLOSE:PRINT "loaded"\nonetwo\n'),
    ('FILES, CSRLIN, LPRINT, LPOS, FRE', r'''
OPEN "only.txt" FOR OUTPUT AS #1:CLOSE
FILES "only.txt"
PRINT "x";:FILES "only.txt"
FILES
FILES "nothing"
LOCATE 5,1:PRINT CSRLIN:PRINT CSRLIN
LPRINT "to paper";:PRINT LPOS(0)
LPRINT USING "##";7
PRINT FRE(0)>1000,FRE(-1)>1000
''', 'only.txt\nx\nonly.txt\nonly.txt\nerror 53: File not found\n'
        '\033[5;1H 5 \n 6 \n 9 \n-1            -1 \n[printer]to paper 7\n'),
]


def main():
    tool = os.path.abspath(sys.argv[1])
    bad = 0
    for name, typed, want in SESSIONS:
        with tempfile.TemporaryDirectory() as d:
            r = subprocess.run([tool, '--printer', '../' + os.path.basename(d) + '.prn'], cwd=d, input=typed[1:] + 'SYSTEM\n',
                               stdout=subprocess.PIPE, stderr=subprocess.STDOUT,
                               universal_newlines=True, timeout=60)
        got = r.stdout
        printed = d + '.prn'                     # outside: FILES lists d
        if os.path.exists(printed):
            with open(printed) as f:
                got += '[printer]' + f.read()
            os.remove(printed)
        got = got.replace('MUIBasic5, direct mode. SYSTEM leaves.\n', '')
        got = got.replace('Ok\n', '')
        if got != want or r.returncode:
            bad += 1
            print('%s: exit code %d\n--- wanted\n%s--- got\n%s'
                  % (name, r.returncode, want, got))
    bad += keys(tool)
    print('direct mode: %d good, %d wrong' % (len(SESSIONS) + 1 - bad, bad))
    return 1 if bad else 0


if __name__ == '__main__':
    sys.exit(main())
