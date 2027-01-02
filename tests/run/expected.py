#!/usr/bin/env python3
"""Programs of ACE and MB5 in the interpreter: PROGRAM.b has to print PROGRAM.b.expected.
   python3 tests/run/expected.py build/mb5.host"""
import glob, os, subprocess, sys

tool, good, wrong = os.path.abspath(sys.argv[1]), 0, 0
here = os.path.dirname(os.path.abspath(__file__))
for path in sorted(glob.glob(here + '/*.b')) + sorted(glob.glob(here + '/mb5/*.bas')):
    if os.path.basename(path) in ('library.b', 'known.b'):  # tests/run/library.py
        continue
    got = subprocess.run([tool, '--dialect', 'ace' if path.endswith('.b') else 'mb5',
                          '--run', path], capture_output=True,
                         encoding='latin-1', timeout=60)
    got = (got.stdout + got.stderr).rstrip('\n').split('\n')
    with open(path + '.expected', encoding='latin-1') as f:
        want = f.read().rstrip('\n').split('\n')
    for n in range(max(len(got), len(want))):
        a, b = (x[n].rstrip() if n < len(x) else None for x in (want, got))
        if a == b:
            good += 1
        else:
            wrong += 1
            print('%s:%d: wanted %r, got %r' % (os.path.basename(path), n + 1, a, b))
print('expected: %d good, %d wrong' % (good, wrong))
sys.exit(wrong != 0)
