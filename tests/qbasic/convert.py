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
print('qbasic: %d good, %d wrong' % (good, wrong))
sys.exit(wrong != 0)
