#!/usr/bin/env python3
"""Writes obj1.bas to obj4.bas: what objects do in the original. Each step
closes the file, so that a crash leaves what was measured before."""
import os

HERE = os.path.dirname(os.path.abspath(__file__))
HEAD = """' Made by tests/amigabasic/mkprobe3.py.
DEFINT a-y
ON ERROR GOTO fail
OPEN "%s.out" FOR OUTPUT AS #1
WINDOW 2,"o",(20,20)-(320,140),15
"""
TAIL = """CLOSE #1
SYSTEM
fail:e=ERR:RESUME NEXT
"""


def shape(name, planes, flags=24, width=16, height=8, pick=3, more=''):
    """planes: a word for every line of a plane"""
    s = ('%s$=MKL$(0)+MKL$(0)+MKL$(2)+MKL$(%d)+MKL$(%d)+MKI$(%d)+MKI$(%d)+MKI$(0)\n'
         % (name, width, height, flags, pick))
    for p in planes:
        p = p - 65536 if p > 32767 else p
        s += 'FOR i=1 TO %d:%s$=%s$+MKI$(%d):NEXT\n' % (height, name, name, p)
    return s + more


def note(name):
    return 'CLOSE #1:OPEN "%s.out" FOR APPEND AS #1\n' % name


def wait(seconds):
    return 'z=TIMER:WHILE TIMER<z+%s:WEND\n' % seconds


def write(name, text):
    with open(os.path.join(HERE, name + '.bas'), 'w', newline='\n') as f:
        f.write(HEAD % name + text + TAIL)


FULL = 0xFFFF
UNTIL = 'z=TIMER:WHILE COLLISION(0)=0 AND TIMER<z+%s:WEND\n'

# which dots collide, and small velocities
t = shape('b', (FULL, FULL))
for n, (p, q) in enumerate(((FULL, FULL), (FULL, 0xFF00), (0xFF00, FULL),
                            (0x0F00, 0xF000), (0xF000, 0), (0, 0xF000))):
    t += shape('a', (p, q))
    t += ('OBJECT.SHAPE 1,a$:OBJECT.SHAPE 2,b$:OBJECT.X 1,30:OBJECT.Y 1,20:OBJECT.X 2,60\n'
          'OBJECT.Y 2,20:OBJECT.VX 1,10:OBJECT.ON:OBJECT.START\n' + UNTIL % 4 +
          'PRINT #1,"planes %04X %04X";OBJECT.X(1);OBJECT.X(2);COLLISION(0);COLLISION(-1);'
          'COLLISION(1);COLLISION(0);COLLISION(2);COLLISION(0)\nOBJECT.CLOSE\n' % (p, q)
          + note('obj1'))
t += 'OBJECT.SHAPE 1,b$:OBJECT.Y 1,20:OBJECT.ON\n'
for v in (5, 15, -5, -15, 1):
    t += ('OBJECT.STOP:OBJECT.X 1,100:OBJECT.VX 1,%d:OBJECT.START\n' % v + wait(2.05) +
          'PRINT #1,"v %d";OBJECT.X(1)\n' % v)
write('obj1', t + note('obj1'))

# collisions again and again
t = shape('b', (FULL, FULL)) + 'OBJECT.SHAPE 1,b$:OBJECT.SHAPE 2,1\n'
START = ('OBJECT.X 1,30:OBJECT.Y 1,20:OBJECT.X 2,60:OBJECT.Y 2,20:OBJECT.VX 1,40\n'
         'OBJECT.ON:OBJECT.START\n')
STATE = 'OBJECT.X(1);OBJECT.VX(1);OBJECT.X(2);COLLISION(0);COLLISION(1);COLLISION(2)\n'
t += START + wait(1.5) + 'PRINT #1,"first";' + STATE
t += wait(1) + 'PRINT #1,"then";' + STATE + note('obj2')
t += 'OBJECT.START 1\n' + wait(1) + 'PRINT #1,"start 1";' + STATE
t += 'OBJECT.START\n' + wait(1) + 'PRINT #1,"start";' + STATE + note('obj2')
t += START + wait(1.5) + 'PRINT #1,"second";' + STATE + note('obj2')
t += 'OBJECT.STOP:' + START + wait(1.5) + 'PRINT #1,"stop before";' + STATE
t += 'OBJECT.OFF:' + START + wait(1.5) + 'PRINT #1,"off before";' + STATE + note('obj2')
t += ('OBJECT.CLOSE:OBJECT.SHAPE 1,b$:OBJECT.SHAPE 2,1\nn=0:ON COLLISION GOSUB bump:COLLISION ON\n'
      + START + wait(3) + 'PRINT #1,"bump";n;' + STATE + note('obj2'))
t += ('OBJECT.CLOSE:OBJECT.SHAPE 1,b$:OBJECT.SHAPE 2,1\nn=0:ON COLLISION GOSUB turn\n'
      + START + 'OBJECT.VX 1,80\n' + wait(8) + 'PRINT #1,"turn";n;' + STATE + note('obj2'))
t += 'COLLISION OFF:OBJECT.CLOSE:OBJECT.SHAPE 1,b$:OBJECT.SHAPE 2,1\n'
for m in ('1,2,0:OBJECT.HIT 2,0,2', '1,2,0:OBJECT.HIT 2,2,0', '1,0,2:OBJECT.HIT 2,2,0',
          '1,2,2:OBJECT.HIT 2,2,2', '1,2,2:OBJECT.HIT 2,4,4'):
    t += ('OBJECT.CLOSE:OBJECT.SHAPE 1,b$:OBJECT.SHAPE 2,1:OBJECT.HIT %s\n' % m + START +
          wait(1.5) + 'PRINT #1,"hit %s";' % m.replace(':', ' ') + STATE + note('obj2'))
t += 'GOTO ende\nbump:n=n+1:PRINT #1," in";COLLISION(0);COLLISION(COLLISION(0)):RETURN\n'
t += ('turn:n=n+1:i=COLLISION(0):j=COLLISION(i):PRINT #1," in";i;j;OBJECT.X(1)\n'
      'OBJECT.VX 1,-OBJECT.VX(1):OBJECT.START:RETURN\nende:\n')
write('obj2', t)

# borders
t = shape('b', (FULL, FULL)) + shape('s', (FULL, 0xFF00), 25, more='s$=s$+MKI$(&HF00)+MKI$(&HF0)+MKI$(15)\n')
GO = ('OBJECT.X 1,100:OBJECT.Y 1,50:OBJECT.VX 1,%d:OBJECT.VY 1,%d:OBJECT.ON:OBJECT.START\n' +
      UNTIL % 6 + 'PRINT #1,"%s %d %d";OBJECT.X(1);OBJECT.Y(1);COLLISION(0);COLLISION(1);COLLISION(1)\n')
t += 'PRINT #1,WINDOW(2);WINDOW(3)\n'
for what, lines in (('window', 'OBJECT.SHAPE 1,b$\n'),
                    ('clip', 'OBJECT.SHAPE 1,b$:OBJECT.CLIP (60,30)-(160,90)\n'),
                    ('sprite', 'OBJECT.SHAPE 1,s$\n')):
    t += 'OBJECT.CLOSE:' + lines
    for x, y in ((70, 0), (-70, 0), (0, 70), (0, -70), (70, 70)):
        t += GO % (x, y, what, x, y) + note('obj3')
t += ('OBJECT.X 1,100:OBJECT.Y 1,50:OBJECT.VX 1,0:OBJECT.VY 1,0\n' + wait(.3) +
      'FOR i=98 TO 134:PRINT #1,POINT(i,52);:NEXT:PRINT #1,\n')
write('obj3', t + note('obj3'))

# pictures
LINE = 'FOR i=%d TO %d:PRINT #1,CHR$(48+POINT(i,%d));:NEXT:PRINT #1,\n'
t = shape('b', (FULL, 0xFF00)) + shape('c', (0, FULL))
t += 'LINE (40,10)-(90,40),2,bf\nOBJECT.SHAPE 1,b$:OBJECT.X 1,50:OBJECT.Y 1,20:OBJECT.ON\n'
t += wait(.3) + 'PRINT #1,"object"\n' + LINE % (45, 75, 22)
t += 'LINE (45,22)-(75,22),3\nPRINT #1,"line over it"\n' + LINE % (45, 75, 22)
t += wait(.3) + 'PRINT #1,"later"\n' + LINE % (45, 75, 22)
t += 'OBJECT.X 1,100\n' + wait(.3) + 'PRINT #1,"object gone"\n' + LINE % (45, 75, 22)
t += 'OBJECT.X 1,50\n' + wait(.3) + 'CLS\nPRINT #1,"CLS"\n' + LINE % (45, 75, 22)
t += wait(.3) + 'PRINT #1,"later"\n' + LINE % (45, 75, 22)
t += 'OBJECT.X 1,100\n' + wait(.3) + 'PRINT #1,"gone"\n' + LINE % (45, 75, 22) + note('obj4')
t += 'OBJECT.SHAPE 2,c$:OBJECT.X 1,50:OBJECT.X 2,58:OBJECT.Y 2,20:OBJECT.ON\n'
for p in ('', 'OBJECT.PRIORITY 1,5', 'OBJECT.PRIORITY 2,9', 'OBJECT.PRIORITY 2,-9',
          'OBJECT.PRIORITY 1,0:OBJECT.PRIORITY 2,0', 'OBJECT.PLANES 1,1,2', 'OBJECT.PLANES 1,2,1',
          'OBJECT.PLANES 1,2,0', 'OBJECT.PLANES 1,0,1', 'OBJECT.PLANES 1,3,0:OBJECT.OFF 2'):
    t += p + '\n' + wait(.3) + 'PRINT #1,"%s"\n' % p + LINE % (45, 80, 22)
t += note('obj4')
t += ('e=0:WINDOW 3,"p",(330,20)-(500,100),15:PRINT #1,"window 3";e;OBJECT.X(1);e\n'
      'e=0:OBJECT.X 1,20:PRINT #1,"X from window 3";e:e=0:OBJECT.SHAPE 1,c$:PRINT #1,"shape 1 there";e\n'
      'OBJECT.X 1,10:WINDOW OUTPUT 2:PRINT #1,"X in 2";OBJECT.X(1)\n'
      'WINDOW OUTPUT 3:PRINT #1,"X in 3";OBJECT.X(1):WINDOW OUTPUT 2\n' + note('obj4'))
t += ('WINDOW CLOSE 3:e=0:WINDOW OUTPUT 3:PRINT #1,"output closed 3";e;WINDOW(1);WINDOW(7)<>0\n'
      'e=0:PRINT "x":PRINT #1,"print";e;WINDOW(1):e=0:WINDOW OUTPUT 9\n'
      'PRINT #1,"output 9";e;WINDOW(1):WINDOW OUTPUT 2:PRINT #1,WINDOW(1)\n' + note('obj4'))
t += ('WINDOW CLOSE 2:e=0:WINDOW 2:PRINT #1,"2 again";e;OBJECT.X(1);e\n')
write('obj4', t + note('obj4'))
