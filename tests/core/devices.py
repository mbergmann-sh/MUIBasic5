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
    def run(text, keys=b'', dialect='amigabasic'):
        with open(os.path.join(d, 'x.bas'), 'w') as f:
            f.write(text)
        r = subprocess.run([tool, '--printer', 'printed', '--dialect', dialect, '--run', 'x.bas'],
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
    # SERIAL of ACE: the same port, its numbers and a buffer without type
    check('serial', ' 0  5 Hel0 lo\n 9600  78  8  1  7  0  0  0  512 \n 0  304 \n', run(
        'SERIAL OPEN #1,0,9600,"N81":SERIAL WRITE #1,"Hello you",5:STRING b SIZE 80\n'
        'PRINT ERR;SERIAL(1,0);:SERIAL READ #1,b,3:PRINT b;\n'
        'ADDRESS m:m=ALLOC(20):SERIAL READ #1,b,2:PRINT USING "#";ERR;:PRINT " ";b\n'
        'FOR i=2 TO 10:PRINT SERIAL(1,i);:NEXT:PRINT\n'
        'SERIAL CLOSE #1:PRINT ERR;:SERIAL CLOSE #1:PRINT ERR\n', dialect='ace'))
    check('screen', 'one  two\n', run('OPEN "scrn:" FOR OUTPUT AS 1:PRINT "one";:PRINT #1," ";:PRINT " two"\n'))
    # requesters of ACE, here in the terminal
    check('requesters', '[Quit?] <Yes> <No>\n-1 [Quit?] <Yes> <No>\n 0 [Done] <OK>\n'
          '[Number] \n 42 [Word] \nhello[File] \nram:x\n'.replace('] \n', ']\n'), run(
        'PRINT MSGBOX("Quit?","Yes","No");:PRINT MSGBOX("Quit?","Yes","No");\n'
        'MSGBOX "Done","OK"\nPRINT INPUTBOX("Number",,"7");:PRINT INPUTBOX$("Word","Title","",20,10);\n'
        'PRINT FILEBOX$("File","ram:")\n', b'Yes\nNo\n\n42.9\nhello\nram:x\n', 'ace'))
    check('request, default', '[Number]\n 7 \n', run('PRINT INPUTBOX("Number",,"7")\n', dialect='ace'))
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
