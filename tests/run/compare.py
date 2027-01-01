#!/usr/bin/env python3
"""Runs programs in our interpreter and compares what they write with what they
wrote in the original AmigaBASIC.

  compare.py PROGRAM    PROGRAM is the command line tool, build/mb5.host

Every difference has to be explained in KNOWN. tests/run/original holds the
results of the original (tools/run-amigabasic.ps1, Kickstart 1.3).
"""
import difflib
import os
import shutil
import subprocess
import sys
import tempfile

HERE = os.path.dirname(os.path.abspath(__file__))
OLD = os.path.join(HERE, '..', 'amigabasic')

LAST = 'last digits of the function'
GAP = ('the original writes a record far behind the end of a file to the '
       'wrong place; ours goes where the program wants it')
KNOWN = {
    'format': {
        'EXP(1#) => 2.718281828459046 ': ('EXP(1#) => 2.718281828459045 ', LAST),
        'ATN(1#) => .7853981633974485 ': ('ATN(1#) => .7853981633974483 ', LAST),
        'SIN(3.141593) =>-3.258465E-07 ': ('SIN(3.141593) =>-3.258414E-07 ', LAST),
        ' error 2 ': (None, 'seen once behind VAL("1E400") and RESUME NEXT'),
        ' 3000000000 ': ("VAL('3000000000') => 3000000000 ", 'same'),
    },
    'maths': {
        'sqr 1.732051  316.2278  .1  3.162277660168379 ':
            ('sqr 1.732051  316.2278  .1  3.16227766016838 ', LAST),
    },
    'misc': {
        '-2.662439E-02  .7998338 ': ('-2.662444E-02  .7998338 ', LAST),
    },
    'files': {
        ' 30  4 ': (' 40  4 ', GAP),
        ' 30 ': (' 40 ', GAP),
        '[next][third ] 3  0 ': ('[3rd ][third ] 3  0 ', GAP),
        'ne|xt|third |next': ('3r|d |third |3rd ', GAP),
        'cde\xc2\xff|': ('cde\0\0|', 'rest of a new record: chance in the original'),
    },
}
# program, file it writes, others it needs
TESTS = [(OLD, 'first'), (OLD, 'arith'), (OLD, 'format'), (OLD, 'blocks')] + [
    (HERE, t) for t in ('text', 'control', 'subs', 'files', 'maths', 'limits',
                        'logic', 'using', 'misc', 'val', 'more', 'chain')]


def read(name):
    with open(name, encoding='latin-1', newline='') as f:
        return f.read().split('\n')


def main():
    tool = os.path.abspath(sys.argv[1])
    lines = same = known = wrong = 0
    for where, test in TESTS:
        source = os.path.join(where, test + '.bas')
        if test == 'chain':
            source = os.path.join(where, 'chain1.bas')
        with tempfile.TemporaryDirectory() as d:
            for f in os.listdir(where):
                if f.startswith('chain'):
                    shutil.copy(os.path.join(where, f), d)
            shutil.copy(source, d)
            r = subprocess.run([tool, '--run', os.path.basename(source)], cwd=d,
                               stdin=subprocess.DEVNULL, timeout=120,
                               stdout=subprocess.PIPE, stderr=subprocess.PIPE)
            if r.returncode or b'Sanitizer' in r.stderr or b'runtime error' in r.stderr:
                print('%s: exit code %d\n%s' % (test, r.returncode,
                      r.stderr.decode('latin-1')))
                wrong += 1
            out = os.path.join(d, test + '.out')
            ours = read(out) if os.path.exists(out) else []
        want = []
        for line in read(os.path.join(where, 'original', test + '.out')):
            lines += 1
            if line in KNOWN.get(test, {}) and line not in ours:
                known += 1
                line = KNOWN[test][line][0]
                if line is None:
                    continue
            want.append(line)
        if want == ours:
            continue
        diff = [l for l in difflib.unified_diff(want, ours, 'original ' + test,
                                                'ours', lineterm='', n=0)]
        wrong += sum(l[0] == '+' for l in diff[2:])  or 1
        print('\n'.join(diff).encode('ascii', 'backslashreplace').decode())
    print('%d programs, %d lines: %d different on purpose, %d wrong'
          % (len(TESTS), lines, known, wrong))
    return 1 if wrong else 0


if __name__ == '__main__':
    sys.exit(main())
