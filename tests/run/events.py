#!/usr/bin/env python3
"""Events in compiled programs: events.py TOOL RUNTIME

RUNTIME is build/vamos (make vamos-runtime). There the byte of the signals always
says that something waits, in the bit the runtime for the Amiga uses, and the
timer needs no device."""
import os
import shutil
import subprocess
import sys
import tempfile

ROOT = os.path.dirname(os.path.dirname(os.path.dirname(os.path.abspath(__file__))))
VAMOS = os.environ.get('VAMOS', os.path.expanduser('~/amitools-venv/bin/vamos'))
tool, runtime = map(os.path.abspath, sys.argv[1:3])
wrong = 0
with open(os.path.join(ROOT, 'tests/emu/events.expected')) as f:
    want = f.read()
for cpu in '68000', '68020':
    for level in '-O0', '-O1':
        with tempfile.TemporaryDirectory() as d:
            shutil.copy(os.path.join(ROOT, 'tests/emu/events.bas'), d)
            subprocess.run([tool, '--runtime', runtime, '--cpu', cpu, level, '--compile',
                            'events.bas', 'events'], cwd=d, check=True)
            try:
                subprocess.run([VAMOS, '-C', cpu, '--', 'events'], cwd=d, timeout=60,
                               stdin=subprocess.DEVNULL)
                with open(os.path.join(d, 'events.out')) as f:
                    got = f.read()
            except (subprocess.TimeoutExpired, FileNotFoundError) as e:
                got = str(e)
        if got != want:
            wrong += 1
            print(cpu, level, 'wrong:')
            print(got)
print('compiled events: %d good, %d wrong' % (4 - wrong, wrong))
sys.exit(wrong > 0)
