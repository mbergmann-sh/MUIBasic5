#!/usr/bin/env python3
"""SCRN:, KYBD:, LPT1: and COM1: as measured with dev1.bas; COM1: gives back what
is sent on a PC. python3 tests/core/devices.py TOOL"""
import os, re, subprocess, sys, tempfile

tool = os.path.abspath(sys.argv[1])
here = os.path.dirname(os.path.abspath(__file__))
good = wrong = 0


def check(what, want, got):
    global good, wrong
    good, wrong = good + (want == got), wrong + (want != got)
    if want != got:
        print('devices: %s: wanted %r, got %r' % (what, want, got))


with tempfile.TemporaryDirectory() as d:
    def run(text, keys=b''):
        with open(os.path.join(d, 'x.bas'), 'w') as f:
            f.write(text)
        r = subprocess.run([tool, '--printer', 'printed', '--dialect', 'amigabasic', '--run', 'x.bas'],
                           cwd=d, input=keys, capture_output=True, timeout=20)
        return (r.stdout + r.stderr).decode('latin-1')

    with open(os.path.join(here, '../amigabasic/dev1.bas')) as f:
        program = f.read()
    with open(os.path.join(here, '../amigabasic/original/dev1.out'), encoding='latin-1') as f:
        original = f.read().split('\n')
    run(program)
    with open(os.path.join(d, 'dev1.out'), encoding='latin-1') as f:
        ours = f.read().split('\n')
    for i, line in enumerate(original):          # it stopped after the last one
        if line:
            # what was sent comes back here
            check('line %d' % (i + 1), line, re.sub('^ *loc 0 1$', 'loc 0 0', ours[i]) if original[i - 1] == 'send 0' else ours[i])
    check('loop', ' 1 abc 1 de,f 0 -1 \n', run(
        'OPEN "COM1:9600,n,8,1" AS 1:PRINT #1,"abc";:a=LOC(1):a$=INPUT$(3,1)\n'
        'PRINT #1,"de,f":b=LOC(1):LINE INPUT #1,b$:c=LOC(1)\n'
        'PRINT a;a$;b;b$;c;EOF(1)\n'))
    check('screen', 'one  two\n', run('OPEN "scrn:" FOR OUTPUT AS 1:PRINT "one";:PRINT #1," ";:PRINT " two"\n'))
    check('printer', '', run('OPEN "LPT1:" FOR OUTPUT AS 1:PRINT #1,"paper":CLOSE\n'))
    with open(os.path.join(d, 'printed')) as f:
        check('paper', 'paper\n', f.read())
    check('keys', 'a/bcd\n', run('OPEN "KYBD:" FOR INPUT AS 1:a$=INPUT$(1,1):LINE INPUT #1,b$:PRINT a$"/"b$\n', b'abcd\n'))
    check('width', 'x' * 30 + '\ny\n', run('PRINT STRING$(30,"x");:WIDTH 20:PRINT "y"\n'))
    with open(os.path.join(here, '../amigabasic/tab1.bas')) as f:
        run(f.read())
    for name in 'tab1.out', 'tab2.out':
        with open(os.path.join(here, '../amigabasic/original', name)) as f, open(os.path.join(d, name)) as g:
            check(name, f.read(), g.read())
    q = 'Random Number Seed (-32768 to 32767)? '
    check('seed', q * 3 + 'after\n', run('RANDOMIZE\nPRINT "after"\n', b'x\n70000\n5\n'))
print('devices: %d good, %d wrong' % (good, wrong))
sys.exit(wrong != 0)
