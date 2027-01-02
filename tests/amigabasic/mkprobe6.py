#!/usr/bin/env python3
"""Writes wait1.bas, held1.bas, pal1.bas and dev2.bas: what waits after SOUND WAIT, how PALETTE rounds,
FRE, and EOF of the devices. pal1 needs the custom chips (no graphics card)."""
import os

here = os.path.dirname(os.path.abspath(__file__))
HEAD = """ON ERROR GOTO fail
GOTO main
fail:e=ERR:RESUME NEXT
SUB note(t$) STATIC
OPEN "%s.out" FOR APPEND AS #9:PRINT #9,t$:CLOSE #9
END SUB
main:
"""


def write(name, first, lines):
    with open(os.path.join(here, name + '.bas'), 'w', newline='\n') as f:
        f.write(first + HEAD % name + '\n'.join(lines) + '\nSYSTEM\n')


lines = ['note "fre"+STR$(f0)+STR$(f1)', 'DIM big(1000):note "fre with 1000 SINGLE"+STR$(FRE(0))',
         'DIM t(3,30)',
         # one voice, batches of k tones of about a sixth of a second
         'FOR v=1 TO 4 STEP 3:FOR k=1 TO 9 STEP 4',
         't0=TIMER:FOR i=0 TO 11',
         'SOUND WAIT:t(0,i)=TIMER-t0',
         'FOR j=1 TO k:FOR w=0 TO v-1:SOUND 440,3,0,w:NEXT:NEXT:t(1,i)=TIMER-t0',
         'SOUND RESUME:t(2,i)=TIMER-t0:NEXT',
         'FOR i=0 TO 11:note "voices"+STR$(v)+" tones"+STR$(k)+" round"+STR$(i)+" wait"+STR$(t(0,i))'
         '+" sound"+STR$(t(1,i))+" resume"+STR$(t(2,i)):NEXT',
         't0=TIMER:WHILE TIMER<t0+3:WEND',
         'NEXT:NEXT']
write('wait1', 'f0=FRE(0):f1=FRE(-1)\nOPEN "wait1.out" FOR OUTPUT AS #9:CLOSE #9\n', lines)

# how many fit
lines = [
         'FOR v=1 TO 4 STEP 3:e=0:n=0:SOUND WAIT',
         'WHILE e=0 AND n<400:SOUND 440,.1,0,n MOD v:n=n+1:WEND',
         'note "held, voices"+STR$(v)+" count"+STR$(n)+" error"+STR$(e)',
         'e=0:SOUND RESUME:note "resume"+STR$(e):t0=TIMER:WHILE TIMER<t0+2:WEND:NEXT']
write('held1', 'OPEN "held1.out" FOR OUTPUT AS #9:CLOSE #9\n', lines)

# colours
lines = [
         'SCREEN 1,320,200,3,1:WINDOW 2,"p",,,1',
         'c&=PEEKL(PEEKL(PEEKL(WINDOW(7)+46)+48)+4)',
         'FOR i=0 TO 32:p=i/32:PALETTE 1,p,i/33,i/35',
         'note "palette 32, 33, 35:"+STR$(i)+" "+HEX$(PEEKW(c&+2)):NEXT',
         'FOR i=0 TO 20:PALETTE 1,i/20,i/20,i/20:note "palette 20:"+STR$(i)+" "+HEX$(PEEKW(c&+2)):NEXT',
         'FOR i=0 TO 15:PALETTE 1,i/15,i/16,i/15:note "palette 15, 16:"+STR$(i)+" "+HEX$(PEEKW(c&+2)):NEXT',
         'PALETTE 1,.2,.4,.8:note "palette .2 .4 .8 "+HEX$(PEEKW(c&+2))']
write('pal1', 'OPEN "pal1.out" FOR OUTPUT AS #9:CLOSE #9\n', lines)


def step(what, line, show=''):
    return 'e=0:%s:note "%s"+STR$(e)%s' % (line, what, show)


write('dev2', 'OPEN "dev2.out" FOR OUTPUT AS #9:CLOSE #9\n', [
    step('open', 'OPEN "KYBD:" FOR INPUT AS 1'), step('eof', 'x=-9:x=EOF(1)', '+STR$(x)'), 'CLOSE 1',
    step('open', 'OPEN "COM1:9600,n,8,1" AS 1'), step('eof', 'x=-9:x=EOF(1)', '+STR$(x)'), 'CLOSE 1',
    step('open', 'OPEN "SCRN:" FOR OUTPUT AS 1'), step('eof', 'x=-9:x=EOF(1)', '+STR$(x)'), 'CLOSE 1',
    'note "closed"', step('clear', 'CLEAR ,40000'), 'OPEN "dev2.out" FOR APPEND AS #9:PRINT #9,"fre";FRE(0):CLOSE #9',
    step('width scrn', 'WIDTH "SCRN:",40')])
