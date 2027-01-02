"""Makes what mkprobe.py left open, as small programs: one that hangs does not
stop the others (tools/run-amigabasic.ps1 -Alone).

boxes: sides of a box with a line pattern, scroll: when text moves up, limits:
where windows fit, off/slow/sleep/zero/insub: events, closed: without a window."""
import os

HERE = os.path.dirname(os.path.abspath(__file__))


def write(name, lines):
    text = ["' Made by tests/amigabasic/mkprobe2.py.", 'ON ERROR GOTO fail',
            'OPEN "%s.out" FOR OUTPUT AS #1' % name] + lines
    assert all(len(line) < 250 for line in text)
    with open('%s/%s.bas' % (HERE, name), 'w', newline='\n') as f:
        f.write('\n'.join(text) + '\n')


END = ['CLOSE #1', 'SYSTEM']
FAIL = ['fail:e%=ERR:RESUME NEXT']
FLUSH = 'CLOSE #1:OPEN "%s.out" FOR APPEND AS #1'

# Dots 0, 2 and 5 of 16: every row of dots tells where the pattern began.
boxes = [(2, 5, 20, 20), (2, 5, 21, 20), (2, 5, 20, 21), (2, 5, 35, 40), (3, 4, 50, 12),
         (20, 20, 2, 5), (20, 5, 2, 20), (2, 20, 20, 5), (10, 10, 11, 40), (0, 0, 16, 16)]
b = []
for x1, y1, x2, y2 in boxes:
    l, r, o, u = min(x1, x2), max(x1, x2), min(y1, y2), max(y1, y2)
    b += ['CLS:PATTERN &HA400:LINE (%d,%d)-(%d,%d),1,b:PATTERN &HFFFF' % (x1, y1, x2, y2),
          'PRINT #1,"box %d %d %d %d"' % (x1, y1, x2, y2)]
    for a, c, d, e in ((l, o, r, 0), (l, u, r, 0), (l, o, u, 1), (r, o, u, 1)):
        p = 'POINT(%d,i%%)' % a if e else 'POINT(i%%,%d)' % c
        b.append('FOR i%%=%d TO %d:PRINT #1,CHR$(46-3*(%s>0));:NEXT:PRINT #1,' % (c if e else a, d, p))
write('boxes', b + END + FAIL)

s = []
for how in ('WINDOW 1', 'WINDOW 2,"a",(20,40)-(220,120),15', 'WINDOW 3,"b",(20,40)-(220,120),31',
            'WINDOW 4,"c",(20,40)-(220,123),15'):
    s += [how + ':CLS:PRINT #1,WINDOW(1);WINDOW(3)',
          'FOR i%=1 TO 30:CLS:LOCATE i%,1:PSET (190,60),3:a%=WINDOW(5):PRINT "x"',
          'k%=-1:FOR j%=0 TO 60:IF POINT(190,j%)=3 THEN k%=j%',
          'NEXT:PRINT #1,i%;a%;WINDOW(5);CSRLIN;k%:NEXT',
          'CLS:FOR i%=1 TO 30:PRINT i%:PRINT #1,WINDOW(5);:NEXT:PRINT #1,', FLUSH % 'scroll']
write('scroll', s + END + FAIL)

w = []
for x1, y1, x2, y2, kind in [(0, 0, 617, 186, 31), (0, 0, 617, 187, 31), (0, 1, 617, 187, 31),
                             (0, 20, 617, 206, 15), (0, 20, 617, 206, 0), (0, 20, 600, 206, 31),
                             (0, 20, 617, 100, 31), (0, 0, 617, 242, 15), (0, 0, 617, 243, 15),
                             (0, 0, 617, 242, 31), (0, 60, 300, 242, 31), (0, 60, 300, 400, 15),
                             (0, 60, 300, 498, 15), (0, 60, 300, 499, 15), (0, 1, 617, 100, 15),
                             (1, 0, 617, 100, 15), (1, 0, 618, 100, 15)]:
    w += ['e%%=0:WINDOW 2,"a",(%d,%d)-(%d,%d),%d' % (x1, y1, x2, y2, kind),
          'PRINT #1,"(%d,%d)-(%d,%d),%d =>";e%%;WINDOW(1);WINDOW(2);WINDOW(3)' % (x1, y1, x2, y2, kind),
          'WINDOW CLOSE 2']
write('limits', w + END + FAIL)

tick = ['tick:n%=n%+1:RETURN']
write('off', ['ON TIMER(1) GOSUB tick:TIMER OFF:z=TIMER:WHILE TIMER<z+2.2:WEND:TIMER ON:a=1:a=2',
              'PRINT #1,"off forgets";n%', 'a$="":FOR i%=1 TO 5:z=TIMER:WHILE TIMER=z:WEND:a$=a$+STR$(TIMER-z):NEXT',
              'PRINT #1,"steps of TIMER";a$'] + END + tick + FAIL)
write('slow', ['ON TIMER(1) GOSUB slow:TIMER ON:z=TIMER:WHILE TIMER<z+4.6:WEND:TIMER OFF',
               'PRINT #1,"slow routine";n%;INT((TIMER-z)*10)/10'] + END +
      ['slow:n%=n%+1:q=TIMER:WHILE TIMER<q+1.4:WEND:RETURN'] + FAIL)
write('insub', ['ON TIMER(1) GOSUB tick:TIMER ON:d!=TIMER:CALL wait2(d!):PRINT #1,"in a sub";n%',
                'a=1:a=2:PRINT #1,"behind it";n%:TIMER OFF'] + END + tick +
      ['SUB wait2(s!) STATIC', 'WHILE TIMER<s!+2.3:WEND', 'END SUB'] + FAIL)
write('zero', ['ON TIMER(1) GOSUB tick:TIMER ON:ON TIMER(1) GOSUB 0', 'z=TIMER:WHILE TIMER<z+1.5:WEND',
               'PRINT #1,"gosub 0";n%;e%:TIMER OFF'] + END + tick + FAIL)
write('sleep', ['ON TIMER(1) GOSUB tick:TIMER ON:z=TIMER:PRINT #1,"before"', FLUSH % 'sleep',
                'SLEEP:PRINT #1,"sleep";n%;INT((TIMER-z)*10)/10'] + END + tick + FAIL)
write('closed', ['WINDOW CLOSE 1:PRINT #1,"closed";e%;WINDOW(0);WINDOW(1);WINDOW(2)', FLUSH % 'closed',
                 'e%=0:PRINT "x":PRINT #1,"PRINT";e%', FLUSH % 'closed',
                 'e%=0:PSET (1,1):PRINT #1,"PSET";e%', FLUSH % 'closed',
                 'e%=0:WINDOW 1:PRINT #1,"WINDOW 1";e%;WINDOW(1);WINDOW(2);WINDOW(3)'] + END + FAIL)
