#!/usr/bin/env python3
"""Writes lib1.bas to lib5.bas and sound2.bas: LIBRARY, CALL of machine code and
the queue of SOUND in the original. All but lib2 need graphics.bmap and exec.bmap
of the Extras disk. Each step closes the file, so that a crash leaves what was
measured before."""
import os

HERE = os.path.dirname(os.path.abspath(__file__))
HEAD = """' Made by tests/amigabasic/mkprobe4.py.
%sON ERROR GOTO fail
OPEN "%s.out" FOR OUTPUT AS #1
"""
TAIL = """CLOSE #1
SYSTEM
fail:e%=ERR:RESUME NEXT
"""


def write(name, steps, before=''):
    text = HEAD % (before, name)
    for step in steps:
        code, show = step if isinstance(step, tuple) else (step, '')
        text += 'e%%=0:%s\nPRINT #1,"%s =>";e%%%s\nCLOSE #1:OPEN "%s.out" FOR APPEND AS #1\n' % (
            code, code.replace('"', "'"), ';' + show if show else '', name)
    with open(os.path.join(HERE, name + '.bas'), 'w', newline='\n') as f:
        f.write(text + TAIL)


AT = 'POINT(10,20)'
move = 'DECLARE FUNCTION ReadPixel&() LIBRARY\nDECLARE FUNCTION FindTask&() LIBRARY\n'
write('lib1', [
    ('x&=FindTask&(0)', 'x&'),                  # before LIBRARY
    'CALL Move(WINDOW(8),1,1)',
    'LIBRARY "nothing.library"', 'LIBRARY "graphics"', 'LIBRARY "graphics.library"',
    'LIBRARY "exec.library"', 'LIBRARY "exec.library"',
    ('a&=Move&', 'a&<>0'), ('b!=Move', 'b!<>0'),
    ('r&=WINDOW(8)', 'r&<>0'),
    ('PSET (10,20),2:CALL Move&(r&,10,20)', 'PEEKW(r&+36);PEEKW(r&+38)'),
    ('CALL Move&(r&,11&,21&)', 'PEEKW(r&+36);PEEKW(r&+38)'),
    ('i%=12:j%=-22:CALL Move&(r&,i%,j%)', 'PEEKW(r&+36);PEEKW(r&+38)'),
    ('Move& r&,13,23', 'PEEKW(r&+36);PEEKW(r&+38)'),
    ('Move r&,14,24', 'PEEKW(r&+36);PEEKW(r&+38)'),
    ('CALL Move(r&,15,25)', 'PEEKW(r&+36);PEEKW(r&+38)'),
    ('CALL Move#(r&,16,26)', 'PEEKW(r&+36);PEEKW(r&+38)'),
    ('CALL Move%(r&,17,27)', 'PEEKW(r&+36);PEEKW(r&+38)'),
    ('CALL MOVE&(r&,18,28)', 'PEEKW(r&+36);PEEKW(r&+38)'),
    ('CALL Move&(r&,19!,29)', 'PEEKW(r&+36);PEEKW(r&+38)'),
    ('CALL Move&(r&,19.5,29)', 'PEEKW(r&+36);PEEKW(r&+38)'),
    ('CALL Move&(r&,19#,29)', 'PEEKW(r&+36);PEEKW(r&+38)'),
    ('CALL Move&(r&,"a",29)', 'PEEKW(r&+36);PEEKW(r&+38)'),
    ('CALL Move&(r&,40000,5)', 'PEEKW(r&+36);PEEKW(r&+38)'),
    ('CALL Move&(r&,(3+4),5)', 'PEEKW(r&+36);PEEKW(r&+38)'),
    ('x&=ReadPixel&(r&,10,20)', 'x&'), ('x&=ReadPixel&(r&,-10,20)', 'x&'),
    ('t&=FindTask&(0)', 't&<>0;t&>32767'),
    ('PRINT FindTask&(0)=t&;', ''),
    ('ReadPixel& r&,10,20', ''), ('CALL ReadPixel&(r&,10,20)', ''),
    'CALL Nothing&(1)', 'Nothing& 1',
    'LIBRARY CLOSE',
    ('a&=Move&', 'a&<>0'),
    ('CALL Move&(WINDOW(8),1,1)', ''),
    ('x&=FindTask&(0)', 'x&'),
    'LIBRARY CLOSE',
], move)
# The type of a function, each with a declaration of its own.
types = ['LIBRARY "exec.library"', ('DECLARE FUNCTION FindTask&() LIBRARY:t&=FindTask&(0)', 't&<>0')]
for c, show in (('%', 'x%;PEEKW(VARPTR(t&)+2)'), ('!', 'x!;t&'), ('#', 'x#;t&'), ('$', 'x$')):
    types += [('DECLARE FUNCTION FindTask%s() LIBRARY' % c, ''),
              ('x%s=FindTask%s(0)' % (c, c), show)]
types += ['DECLARE FUNCTION FindTask() LIBRARY', ('x=FindTask(0)', 'x;t&'),
          'DECLARE FUNCTION Nowhere&() LIBRARY', ('y&=Nowhere&(1)', 'y&'),
          'DECLARE FUNCTION AvailMem&(a&,b) LIBRARY', ('y&=AvailMem&(2)', 'y&>1000')]
write('lib4', types)
# Many libraries, names that are variables.
bmap = ('OPEN "%s.bmap" FOR OUTPUT AS #2:PRINT #2,"My%s";CHR$(0);CHR$(255);CHR$(226);CHR$(0);:'
        'CLOSE #2:LIBRARY "%s.library"')
at = 'PEEKW(r&+36);PEEKW(r&+38)'
write('lib3', ['LIBRARY "graphics.library"', 'LIBRARY "exec.library"', 'Draw&=5',
               ('y&=Draw&', 'y&')] +
      [(bmap % (n, n, n), '') for n in ('intuition', 'dos', 'layers', 'icon', 'diskfont')])
# Too many and too few arguments. The last one has stopped AmigaBASIC.
write('lib5', ['LIBRARY "graphics.library"', 'r&=WINDOW(8)',
               ('CALL Move&(r&,10,20,30)', at), ('CALL Move&(r&,10)', at)], 'PRINT "x"\n')
code = [0x206F, 4, 0x20AF, 8, 0x4E75]           # move.l 4(sp),a0  move.l 8(sp),(a0)  rts
fill = ':'.join('c%%(%d)=%d' % (i, w - 65536 if w > 32767 else w) for i, w in enumerate(code))
write('lib2', [
    (fill, 'c%(4)'),
    ('a&=VARPTR(c%(0)):CALL a&(VARPTR(r&),1234567&)', 'r&'),
    ('r&=0:a&=VARPTR(c%(0)):CALL a&(VARPTR(r&),5)', 'r&'),
    ('r&=0:a&=VARPTR(c%(0)):CALL a&(VARPTR(r&),-5)', 'r&'),
    ('r&=0:a&=VARPTR(c%(0)):i%=-7:CALL a&(VARPTR(r&),i%)', 'r&'),
    ('r&=0:a&=VARPTR(c%(0)):a& VARPTR(r&),6', 'r&'),
    ('r&=0:a&=VARPTR(c%(0)):CALL a&(VARPTR(r&),7!)', 'r&'),
    ('r&=0:a&=VARPTR(c%(0)):CALL a&(VARPTR(r&),"a")', 'r&'),
    ('r&=0:s!=VARPTR(c%(0)):CALL s!(VARPTR(r&),8)', 'r&'),
    ('r&=0:d#=VARPTR(c%(0)):CALL d#(VARPTR(r&),9)', 'r&'),
    ('k%=5:CALL k%(1)', ''),
    ('b&=VARPTR(c%(4)):CALL b&', ''), ('CALL b&(1,2,3)', ''), ('b&', ''),
    ('q&=0:CALL q&(1)', ''),
], 'DIM c%(10)\nr&=0:a&=0:i%=0:s!=0:d#=0:k%=0:b&=0:q&=0:e%=0\n')
count = ('z=TIMER:n%%=0:WHILE TIMER<z+.5 AND n%%<200:%s:n%%=n%%+1:WEND')
write('sound2', [
    ('SOUND 0,1', ''), ('SOUND 1,1', ''), ('SOUND 10,1', ''), ('SOUND -1,1', ''),
    ('SOUND 20000,1', ''), ('SOUND 32767,1', ''), ('SOUND 40000,1', ''), ('SOUND 70000,1', ''),
    ('SOUND 440,77.4', ''), ('SOUND 440,77.6', ''), ('SOUND 440,1,255.4', ''),
    ('SOUND 440,1,,3.4', ''), ('SOUND 440,1,,3.6', ''), ('SOUND RESUME', ''),
    (count % 'SOUND 440,18.2,0,1', 'n%'), (count % 'SOUND 440,18.2,0,2', 'n%'),
    ('SOUND WAIT:FOR i%=1 TO 300:SOUND 440,.1,0,3:NEXT', 'i%'), ('SOUND RESUME', ''),
], 'z=0:n%=0:i%=0:e%=0\n')
