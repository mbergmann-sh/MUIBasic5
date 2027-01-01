#!/usr/bin/env python3
"""Events in the interpreter: events.py TOOL

tests/emu/events.bas for the timer, and Ctrl-C with and without ON BREAK."""
import os
import signal
import subprocess
import sys
import tempfile
import time

ROOT = os.path.dirname(os.path.dirname(os.path.dirname(os.path.abspath(__file__))))
TOOL = os.path.abspath(sys.argv[1])
wrong = good = 0


def check(name, want, got):
    global wrong, good
    if want == got:
        good += 1
    else:
        wrong += 1
        print('%s: wanted %r, got %r' % (name, want, got))


with tempfile.TemporaryDirectory() as d:
    subprocess.run([TOOL, '--run', os.path.join(ROOT, 'tests/emu/events.bas')],
                   cwd=d, stdin=subprocess.DEVNULL, timeout=60)
    with open(os.path.join(ROOT, 'tests/emu/events.expected')) as f, \
            open(os.path.join(d, 'events.out')) as g:
        for want, got in zip(f.read().split('\n'), g.read().split('\n')):
            check('events.bas', want, got)
    for name, text, times, want in (
            ('ON BREAK', 'ON BREAK GOSUB b:BREAK ON\nwhile 1:wend\n'
             'b:n=n+1:PRINT "b";n:IF n<2 THEN RETURN\nSYSTEM\n', 2, (0, b'b 1 \nb 2 \n')),
            ('BREAK OFF', 'ON BREAK GOSUB b\nWHILE 1:WEND\nb:PRINT "b":RETURN\n', 1,
             (5, b'')),
            ('GOSUB 0', 'ON BREAK GOSUB b:BREAK ON:ON BREAK GOSUB 0\nWHILE 1:WEND\n'
             'b:PRINT "b":RETURN\n', 1, (5, b''))):
        path = os.path.join(d, 'p.bas')
        with open(path, 'w') as f:
            f.write(text)
        p = subprocess.Popen([TOOL, '--run', path], cwd=d, stdin=subprocess.DEVNULL,
                             stdout=subprocess.PIPE, stderr=subprocess.DEVNULL)
        for _ in range(times):
            time.sleep(0.5)
            p.send_signal(signal.SIGINT)
        try:
            out = p.communicate(timeout=10)[0]
        except subprocess.TimeoutExpired:
            p.kill()
            out = b'does not end'
        check(name, want, (p.returncode, out))
print('events: %d good, %d wrong' % (good, wrong))
sys.exit(wrong > 0)
