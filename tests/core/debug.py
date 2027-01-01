#!/usr/bin/env python3
"""The debugger of mb5: debug.py TOOL

mb5 --debugger WHERE reads the answers of the debugger from WHERE.in, one line
for each question, and writes its questions to WHERE.out. On the Amiga both go
through a message port."""
import os
import subprocess
import sys
import tempfile

TOOL = os.path.abspath(sys.argv[1])
wrong = good = 0

PROGRAM = '''DIM f%(4)
a=1
FOR i=1 TO 3
  add i,a
NEXT
GOSUB more
PRINT a;b$
END
more:
  b$="x"+CHR$(10)+"y"
  f%(2)=7
  RETURN
SUB add(x,y) STATIC
  n=n+1
  y=y+x
END SUB
'''


def run(text, answers, name='p.bas', more=None):
    """Returns exit code, output and the questions as lists of lines."""
    with tempfile.TemporaryDirectory() as d:
        for n, t in dict({name: text}, **(more or {})).items():
            with open(os.path.join(d, n), 'w') as f:
                f.write(t)
        with open(os.path.join(d, 'w.in'), 'w') as f:
            f.write(''.join(a + '\n' for a in answers))
        p = subprocess.run([TOOL, '--debugger', 'w', '--run', name], cwd=d,
                           stdin=subprocess.DEVNULL, capture_output=True, timeout=20)
        with open(os.path.join(d, 'w.out')) as f:
            asked = [q.split('\n') for q in f.read().split('\n\n') if q]
        return p.returncode, p.stdout.decode('latin1'), asked


def check(name, want, got):
    global wrong, good
    if want == got:
        good += 1
    else:
        wrong += 1
        print('%s:\n wanted %r\n got    %r' % (name, want, got))


def places(asked):
    """Reason and line of every question."""
    return [(q[0], q[1].split()[1]) if len(q) > 1 and q[1].startswith('line ')
            else (q[0], '') for q in asked]


def having(question, start):
    return [line for line in question if line.startswith(start)]


code, out, asked = run(PROGRAM, [])
check('without answers it runs', (0, ' 7 x\ny\n'), (code, out))
check('only the first question, then nobody is there', [('start', '1')], places(asked))

code, out, asked = run(PROGRAM, ['break 5 p.bas;go', 'go', 'clear;go'])
check('breakpoint in a loop', [('start', '1'), ('breakpoint', '5'), ('breakpoint', '5'),
                               ('end', '')], places(asked))
check('values at the breakpoint', ['var - A 2', 'var - I 1'],
      sorted(having(asked[1], 'var - A ') + having(asked[1], 'var - I ')))
check('and the next time', ['var - A 4'], having(asked[2], 'var - A '))
check('array', ['var - F%(4) 0, 0, 0, 0, 0'], having(asked[1], 'var - F%'))

code, out, asked = run(PROGRAM, ['break 14 p.bas;go', 'step', 'step', 'step', 'step', 'end'])
check('steps in and out of a SUB', [('start', '1'), ('breakpoint', '14'), ('step', '15'),
                                    ('step', '16'), ('step', '5'), ('step', '4'), ('end', '')],
      places(asked))
check('calls in the SUB', ['call sub ADD 4 p.bas'], having(asked[1], 'call '))
check('variables of the SUB first',
      ['var ADD X 1', 'var ADD Y 1', 'var ADD N 0'],
      sorted(having(asked[1], 'var ADD'), key=lambda v: 'XYN'.index(v.split()[2])))
check('after them those of the program', True,
      asked[1].index('var ADD N 0') < asked[1].index('var - A 1'))
check('end stops the program', (0, ''), (code, out))

code, out, asked = run(PROGRAM, ['break 4 p.bas;go', 'clear;over', 'over', 'break 10 p.bas;go',
                                 'over', 'out', 'go'])
check('over and out', [('start', '1'), ('breakpoint', '4'), ('step', '5'), ('step', '4'),
                       ('breakpoint', '10'), ('step', '11'), ('step', '7'), ('end', '')],
      places(asked))
check('GOSUB in the calls', ['call gosub 6 p.bas'], having(asked[4], 'call '))
check('text with a line end', ['var - B$ "x.y"'], having(asked[5], 'var - B$'))
check('element of an array', ['var - F%(4) 0, 0, 7, 0, 0'], having(asked[6], 'var - F%'))

code, out, asked = run("a=1\n\n\n\nb=2\nc=3\n", ['break 2 p.bas;go', 'go'])
check('breakpoint on an empty line', [('start', '1'), ('breakpoint', '5'), ('end', '')],
      places(asked))

code, out, asked = run('a=5\nb=0\nPRINT a\\b\n', ['go', 'go'])
check('an error stops there', [('start', '1'), ('error', '3'), ('end', '')], places(asked))
check('its text', ['error 11 Division by zero'], having(asked[1], 'error '))
check('and the program has ended', 10, code)
code, out, asked = run('ON ERROR GOTO h\na=1/0\nEND\nh: RESUME NEXT\n', ['go'])
check('an error the program catches', [('start', '1'), ('end', '')], places(asked))

code, out, asked = run('a=1\nSTOP\na=2\nPRINT a\n', ['go', 'go'])
check('STOP', [('start', '1'), ('stop', '2'), ('end', '')], places(asked))
check('goes on behind it', (0, ' 2 \n'), (code, out))

code, out, asked = run('a=1\nTRON\na=2\na=3\nTROFF\na=4\n', ['go'])
check('TRON and TROFF', [('start', '1'), ('trace', '3'), ('trace', '4'), ('trace', '5'),
                         ('end', '')], places(asked))

code, out, asked = run('a=1:a=2:a=3\nb=1\n', ['break 1 p.bas;step', 'step', 'go'])
check('statements of one line', [('start', '1'), ('step', '1'), ('step', '1'), ('end', '')],
      places(asked))

code, out, asked = run('a=1\nCHAIN "q.bas"\n', ['break 2 q.bas;go', 'go'],
                       more={'q.bas': 'c=1\nd=2\n'})
check('CHAIN', [('start', '1'), ('breakpoint', '2'), ('end', '')], places(asked))
check('its file', 'line 2 q.bas', asked[1][1])

code, out, asked = run('#include "i.h"\na=1\nz=z\n', ['break 2 i.h;go', 'break 2 p.b;go', 'go'],
                       name='p.b', more={'i.h': "h=1\nk=2\n"})
check('included file', ['line 2 i.h', 'line 2 p.b'], [q[1] for q in asked[1:3]])

code, out, asked = run('DEF FNq(v)=v*v\nx=3\nPRINT FNq(x)\n', ['step', 'step', 'over', 'go'])
check('DEF FN is one step', [('start', '1'), ('step', '2'), ('step', '3'), ('end', '')],
      places(asked))

print('debug: %d good, %d wrong' % (good, wrong))
sys.exit(wrong > 0)
