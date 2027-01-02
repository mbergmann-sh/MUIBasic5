#!/usr/bin/env python3
"""ASSEM, EXTERNAL and REM #using.

  machine.py TOOL              messages and what needs no processor, on the PC
  machine.py TOOL BUILD        also tests/run/machine/calls.b, compiled and run in vamos
"""
import os
import shutil
import subprocess
import sys
import tempfile

tool = os.path.abspath(sys.argv[1])
here = os.path.dirname(os.path.abspath(__file__))
objects = os.path.join(here, '..', 'core', 'objects')

# program, dialect, a part of what it prints
TEXTS = [
    ('ASSEM\n nop\n foo.l d2\nEND ASSEM\n', 'ace', 'p.b:3:0: machine code: the assembler does not know this: foo'),
    ('#define A 1\n\n\nASSEM\n\n move.l #\nEND ASSEM\n', 'ace', 'p.b:6:0: machine code: an operand is missing'),
    ('ASSEM\n jsr _nothere\nEND ASSEM\n', 'ace', 'p.b:2:0: machine code: nobody has this name: _nothere'),
    ('ASSEM\nl: nop\nEND ASSEM\nASSEM\nl: nop\nEND ASSEM\n', 'ace', 'p.b:5:0: machine code: this name exists already: l'),
    ('EXTERNAL LONGINT x\nx=1\n', 'ace', 'machine code: nobody has this name: _x'),
    ('DECLARE SUB x(a) EXTERNAL\nx(1)\n', 'ace', 'machine code: nobody has this name: _SUB_x'),
    ('ASSEM\n nop\n', 'ace', 'block without end: ASSEM'),
    ('REM #using no.o\n', 'ace', 'p.b:1: cannot read no.o'),
    ('REM #using p.b\n', 'ace', 'machine code: '),
    ('REM #using no.o\nPRINT 7\n', 'amigabasic', ' 7 '),
    ('ASSEM=3:EXTERNAL=4:PRINT ASSEM;EXTERNAL\n', 'amigabasic', ' 3  4 '),
    ('PRINT 1\nASSEM\n move.b #\'T\',d0 ; { and "\nEND ASSEM\nPRINT 2\n', 'ace', ' 1 '),
    ('ON ERROR GOTO 10\nASSEM\n nop\nEND ASSEM\n10 PRINT ERR\n', 'mb5', ' 73 '),
    # a SUB of this program is meant, and the underscore may be missing
    ('DECLARE SUB x(a) EXTERNAL\nx(1)\nSUB x(a)\nPRINT a;"here"\nEND SUB\n', 'ace', ' 1 here'),
    ('REM #using three.lib\nEXTERNAL FUNCTION third\nEXTERNAL LONGINT _shared\n_shared=70000:_shared=_shared+1\n'
     'PRINT _shared;@third<>0;@_third=@third\n', 'mb5', ' 70001 -1 -1 '),
    ('COMMON SHORTINT One\nOne=3\nPRINT One;PEEKW(@One)\nEND\nASSEM\n xdef _Two\n add.w _One,d0\nEND ASSEM\n', 'ace', ' 3  3 '),
]
good = wrong = 0


def compare(what, want, got):
    global good, wrong
    if want == got:
        good += 1
    else:
        wrong += 1
        print('%s: wanted %r, got %r' % (what, want, got))


with tempfile.TemporaryDirectory() as place:
    with open(os.path.join(objects, 'three.lib'), 'rb') as f:
        library = f.read()
    with open(os.path.join(place, 'three.lib'), 'wb') as f:
        f.write(library)
    for text, dialect, want in TEXTS:
        with open(os.path.join(place, 'p.b'), 'w', encoding='latin-1') as f:
            f.write(text)
        done = subprocess.run([tool, '--dialect', dialect, '--run', 'p.b'], cwd=place,
                              stdin=subprocess.DEVNULL, stdout=subprocess.PIPE,
                              stderr=subprocess.STDOUT, encoding='latin-1', timeout=60)
        compare(repr(text), want, want if want in done.stdout else done.stdout)

if len(sys.argv) > 2:
    build = os.path.abspath(sys.argv[2])
    vamos = os.environ.get('VAMOS', os.path.expanduser('~/amitools-venv/bin/vamos'))
    place = os.path.join(build, 'machine')
    os.makedirs(place, exist_ok=True)
    with open(os.path.join(here, 'machine', 'calls.expected'), encoding='latin-1') as f:
        want = [s.rstrip() for s in f]
    for name in 'calls.o', 'inc.o':
        shutil.copy(os.path.join(objects, name), place)
    path = os.path.join(place, 'machine.out')
    for cpu in '68000', '68020':
        for level in '-O0', '-O1', '-O2':
            subprocess.run([tool, '--dialect', 'ace', '--runtime', os.path.join(build, 'vamos'),
                            '--cpu', cpu, level, '--compile',
                            os.path.join(here, 'machine', 'calls.b'), 'calls'],
                           cwd=place, check=True, timeout=60)
            if os.path.exists(path):
                os.remove(path)
            done = subprocess.run([vamos, '-C', cpu, '--', 'calls'], cwd=place,
                                  stdin=subprocess.DEVNULL, stdout=subprocess.PIPE,
                                  stderr=subprocess.STDOUT, encoding='latin-1', timeout=60)
            got = []
            if os.path.exists(path):
                with open(path, encoding='latin-1') as f:
                    got = [s.rstrip() for s in f]
            for i in range(max(len(want), len(got))):
                compare('%s %s line %d' % (cpu, level, i + 1), want[i] if i < len(want) else None,
                        got[i] if i < len(got) else done.stdout)
print('machine: %d good, %d wrong' % (good, wrong))
sys.exit(wrong != 0)
