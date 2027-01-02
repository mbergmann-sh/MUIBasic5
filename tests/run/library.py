#!/usr/bin/env python3
"""LIBRARY and CALL: on the PC with a stub, and with libraries in vamos.
   python3 tests/run/library.py build/mb5.host build [vamos]"""
import os, struct, subprocess, sys

tool, build = os.path.abspath(sys.argv[1]), os.path.abspath(sys.argv[2])
here = os.path.dirname(os.path.abspath(__file__))
place = os.path.join(build, 'lib')
os.makedirs(place, exist_ok=True)


def bmap(name, *routines):
    with open(os.path.join(place, name + '.bmap'), 'wb') as f:
        for routine, offset, registers in routines:
            f.write(routine.encode() + b'\0' + struct.pack('>h', offset) + bytes(registers) + b'\0')


def text(name):
    with open(os.path.join(here, name), encoding='latin-1') as f:
        return f.read()


good = wrong = 0


def compare(what, want, got):
    global good, wrong
    for w, g in zip(want + [''] * (len(got) - len(want)), got + [''] * (len(want) - len(got))):
        if w.rstrip() == g.rstrip():
            good += 1
        else:
            wrong += 1
            print('%s: wanted %r, got %r' % (what, w, g))


def clean(name):
    path = os.path.join(place, name)
    if os.path.exists(path):
        os.remove(path)


bmap('one', ('Plain', -30, [1, 2]), ('Sum', -36, [1, 2]), ('Short', -42, [1]),
     ('xOpen', -48, [9]), ('Open2', -54, []))
for n in 'two', 'three', 'four', 'five', 'six':
    bmap(n, ('Of' + n, -30, [1]))
# offsets from the .fd files of AmigaOS
bmap('exec', ('AvailMem', -216, [2]), ('AllocMem', -198, [1, 2]), ('FreeMem', -210, [10, 1]),
     ('CopyMem', -624, [9, 10, 1]), ('FindTask', -294, [10]))
bmap('dos', ('Output', -60, []), ('xWrite', -48, [1, 2, 3]), ('DateStamp', -192, [1]))

if len(sys.argv) < 4:
    for name, dialect in (('library.bas', 'amigabasic'), ('library.b', 'ace'),
                          ('known.b', 'mb5')):
        clean('library.out')
        r = subprocess.run([tool, '--dialect', dialect, '--run', os.path.join(here, name)],
                           cwd=place, capture_output=True, text=True, timeout=60)
        path = os.path.join(place, 'library.out')
        got = text(path) if os.path.exists(path) else r.stdout
        compare(name, text(name + '.expected').splitlines(), (got + r.stderr).splitlines())
else:
    vamos = os.path.expanduser('~/amitools-venv/bin/vamos')
    for cpu in '68000', '68020':
        for level in '-O0', '-O1':
            subprocess.run([tool, '--dialect', 'amigabasic', '--runtime',
                            os.path.join(build, 'vamos'), '--cpu', cpu, level, '--compile',
                            os.path.join(here, 'outside.bas'), 'outside'],
                           cwd=place, check=True, timeout=60)
            clean('outside.out')
            r = subprocess.run([vamos, '-C', cpu, '-V', 'root:' + place, '--', 'outside'], cwd=place,
                               stdin=subprocess.DEVNULL, capture_output=True, text=True, timeout=60)
            path = os.path.join(place, 'outside.out')
            got = (text(path) if os.path.exists(path) else '') + r.stdout + r.stderr
            compare(cpu + ' ' + level, text('outside.expected').splitlines(), got.splitlines())
print('library: %d good, %d wrong' % (good, wrong))
sys.exit(wrong != 0)
