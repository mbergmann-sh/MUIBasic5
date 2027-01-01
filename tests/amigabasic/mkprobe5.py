#!/usr/bin/env python3
"""Writes say1.bas and dev1.bas: SAY, TRANSLATE$ and the devices SCRN:, KYBD: and
COM1: in the original. Every line of the result is written at once."""
import os

here = os.path.dirname(os.path.abspath(__file__))
HEAD = """ON ERROR GOTO fail
GOTO main
fail:e=ERR:RESUME NEXT
SUB note(t$) STATIC
OPEN "%s.out" FOR APPEND AS #9:PRINT #9,t$:CLOSE #9
END SUB
main:
OPEN "%s.out" FOR OUTPUT AS #9:CLOSE #9
"""


def write(name, lines):
    with open(os.path.join(here, name + '.bas'), 'w', newline='\n') as f:
        f.write(HEAD % (name, name) + '\n'.join(lines) + '\nSYSTEM\n')


def step(what, line, show=''):
    return 'e=0:%s:note "%s"+STR$(e)%s' % (line, what, show)


say = ['DIM m%(8),short%(7),s(8),l&(8),big%(20)',
       'FOR i=0 TO 8:READ u(i),lo(i),hi(i):m%(i)=u(i):big%(i)=u(i):NEXT',
       'DATA 110,65,320,0,0,1,150,40,400,0,0,1,22200,5000,28000,64,0,64,10,0,11,0,0,1,0,0,2']
for t in 'one', 'hello world', '', '123', 'What is 3.5?', 'AmigaBASIC':
    say.append(step('translate ' + t, 'a$="":a$=TRANSLATE$("%s")' % t, '+" "+a$'))
say += ['t=TIMER', step('text', 'SAY "AA1"'), 'note "time"+STR$(INT(TIMER-t))',
        step('empty', 'SAY ""'), step('no phonemes', 'SAY "12"'), step('wrong', 'SAY "QQ#X"'),
        step('array', 'SAY "AA1",m%'), step('longer', 'SAY "AA1",big%'),
        step('short', 'SAY "AA1",short%'), step('single', 'SAY "AA1",s'), step('long', 'SAY "AA1",l&'),
        'FOR i=0 TO 8']
for v in 'lo(i)', 'hi(i)', 'lo(i)-1', 'hi(i)+1':
    say.append('e=0:m%%(i)=%s:SAY "AA1",m%%:note STR$(i)+" %s"+STR$(e)' % (v, v))
say += ['m%(i)=u(i):NEXT', 'm%(7)=1', 'a$=TRANSLATE$("this is a long sentence, it takes some time")']
for control in 0, 1, 2:
    say += ['m%%(8)=%d:t=TIMER' % control, step('alongside %d' % control, 'SAY a$,m%:SAY a$,m%'),
            'note "time"+STR$(INT(TIMER-t))', 't=TIMER:WHILE TIMER<t+9:WEND']
say += ['SAY a$,m%:SOUND 440,5:note "sound meanwhile"+STR$(e)']
write('say1', say)

dev = []
for name in 'SCRN:', 'scrn:', 'KYBD:', 'COM1:', 'COM1:9600,n,8,1':
    for mode in '', ' FOR INPUT', ' FOR OUTPUT', ' FOR APPEND':
        dev += ['x=-9:y=-9:z=-9',
                step('open %s%s' % (name, mode), 'OPEN "%s"%s AS 1' % (name, mode)),
                step('  loc', 'x=LOC(1)', '+STR$(x)'), step('  lof', 'y=LOF(1)', '+STR$(y)'),
                step('  close', 'CLOSE 1')]
for p in '300', '110', '19200', '123', '0', '9600,e', '9600,o', '9600,x', '9600,n,7', '9600,n,5', \
         '9600,n,9', '9600,n,8,2', '9600,n,8,3', '9600,,,', ',n,8,1', '9600,N,8,1', 'abc', '9600,n,8,1,1', '1200,e,7,1':
    dev += [step('com1 ' + p, 'OPEN "COM1:%s" AS 1' % p), 'CLOSE 1']
dev += [step('open', 'OPEN "SCRN:" FOR OUTPUT AS 1'), step('print', 'PRINT #1,"abc";'),
        'p=POS(0):note "pos"+STR$(p)', step('print', 'PRINT #1,1,2'), 'CLOSE 1',
        step('open', 'OPEN "COM1:9600,n,8,1" AS 1'), step('send', 'PRINT #1,"abc";'),
        step('loc', 'x=LOC(1)', '+STR$(x)'), step('field', 'FIELD #1,10 AS a$'), step('get', 'GET #1,1'),
        'CLOSE 1',
        step('two', 'OPEN "COM1:" AS 1:OPEN "COM1:" AS 2'), 'CLOSE',
        step('width scrn', 'WIDTH "SCRN:",40'), step('width com1', 'WIDTH "COM1:",40'),
        step('kill', 'KILL "SCRN:"'),
        step('lpt1', 'OPEN "LPT1:" FOR INPUT AS 1'), 'CLOSE 1',
        step('lpt1 bin', 'OPEN "LPT1:BIN" FOR OUTPUT AS 1'), step('lof', 'y=LOF(1)', '+STR$(y)'), 'CLOSE 1',
        step('com1 eof', 'OPEN "COM1:" FOR INPUT AS 1:x=EOF(1)', '+STR$(x)'), 'CLOSE 1',
        step('kybd eof', 'OPEN "KYBD:" FOR INPUT AS 1:x=EOF(1)', '+STR$(x)'), 'CLOSE 1']
write('dev1', dev)
