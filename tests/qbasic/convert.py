#!/usr/bin/env python3
"""The converter for programs of QBasic: tests/qbasic/NAME.bas becomes NAME.want,
and its notes are NAME.notes. What the new program prints is NAME.expected.
   python3 tests/qbasic/convert.py build/mb5.host"""
import glob, os, subprocess, sys, tempfile

tool, good, wrong = os.path.abspath(sys.argv[1]), 0, 0
here = os.path.dirname(os.path.abspath(__file__))


def compare(name, want, got):
    global good, wrong
    want, got = ([line.rstrip() for line in t.rstrip(b'\n').split(b'\n')] for t in (want, got))
    for n in range(max(len(want), len(got))):
        a, b = (x[n] if n < len(x) else None for x in (want, got))
        if a == b:
            good += 1
        else:
            wrong += 1
            print('%s:%d: wanted %r, got %r' % (name, n + 1, a, b))


def read(path):
    with open(path, 'rb') as f:
        return f.read()


with tempfile.TemporaryDirectory() as scratch:
    for path in sorted(glob.glob(here + '/*.bas')):
        name = os.path.basename(path)[:-4]
        to = os.path.join(scratch, name + '.bas')
        done = subprocess.run([tool, '--qbasic', name + '.bas', to], cwd=here,
                              stdout=subprocess.PIPE, stderr=subprocess.STDOUT, timeout=60)
        compare(name + '.notes', read(os.path.join(here, name + '.notes')), done.stdout)
        compare(name + '.want', read(os.path.join(here, name + '.want')), read(to))
        done = subprocess.run([tool, '--run', to], stdin=subprocess.DEVNULL,
                              stdout=subprocess.PIPE, stderr=subprocess.STDOUT, timeout=60)
        compare(name + '.expected', read(os.path.join(here, name + '.expected')),
                done.stdout.replace(to.encode(), b'TO'))
        again = subprocess.run([tool, '--qbasic', path, to], stdout=subprocess.PIPE,
                               stderr=subprocess.STDOUT, timeout=60)
        if again.returncode != 20:
            wrong += 1
            print('%s: an existing program was overwritten' % name)
    for data, code in ((b'\xfc\0\1\0', 10), (b'\0\0\3\xf3\0\0', 10), (b'PRINT 1\r\n\x1a\0\0', 0)):
        path, to = (os.path.join(scratch, n) for n in ('file', 'new%d' % len(data)))
        with open(path, 'wb') as f:
            f.write(data)
        done = subprocess.run([tool, '--qbasic', path, to], stdout=subprocess.PIPE,
                              stderr=subprocess.STDOUT, timeout=60)
        if done.returncode == code and os.path.exists(to) == (code == 0):
            good += 1
        else:
            wrong += 1
            print('%r: returned %d, wanted %d' % (data, done.returncode, code))

    # A text with REM $DIALECT QBASIC runs as it is, and its lines keep their numbers.
    source = (b"' a program\r\nREM $DIALECT QBASIC\r\nDECLARE SUB show (n%)\r\n"
              b"total% = 1 + _\r\n   2\r\nDEF SEG = 0\r\nIF total% = 3 THEN show total%\r\n"
              b"PRINT PEEK(1)\r\nhandle = 4: PRINT handle\r\nERROR 5\r\n"
              b"SUB show (n%)\r\nPRINT n%\r\nEND SUB\r\n")
    path = os.path.join(scratch, 'stay.bas')
    with open(path, 'wb') as f:
        f.write(source)
    done = subprocess.run([tool, '--run', path], stdin=subprocess.DEVNULL,
                          stdout=subprocess.PIPE, stderr=subprocess.PIPE, timeout=60)
    compare('stay', b' 3\n 0\n 4', done.stdout)
    compare('stay, error', b'stay.bas:10: error 5: Illegal function call',
            done.stderr.replace(os.path.join(scratch, '').encode(), b''))
    for option in ([], ['--dialect', 'amigabasic']):        # the text knows better
        done = subprocess.run([tool] + option + ['--check', path], stdout=subprocess.PIPE)
        compare('stay ' + ' '.join(option), b'', done.stdout)
    compare('source stays', source, read(path))
print('qbasic: %d good, %d wrong' % (good, wrong))
sys.exit(wrong != 0)
