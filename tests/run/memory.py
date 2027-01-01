#!/usr/bin/env python3
"""PEEK, POKE, VARPTR and SADD: only programs for the Amiga have addresses that
fit into a LONG, so the interpreter runs in vamos here too.

  memory.py DIRECTORY     with mb5 and the mb5rt files
"""
import os
import shutil
import subprocess
import sys
import tempfile

import compiled

NAME = compiled.ROOT + '/tests/emu/memory'


def main():
    directory = os.path.abspath(sys.argv[1])
    with open(NAME + '.expected', 'rb') as f:
        want = f.read()
    wrong = 0
    for options, cpu in [(None, '68020')] + compiled.TARGETS:
        with tempfile.TemporaryDirectory() as d:
            shutil.copy(NAME + '.bas', d)
            for name in os.listdir(directory):
                if name == 'mb5' or name.startswith('mb5rt.'):
                    shutil.copy(os.path.join(directory, name), d)

            def vamos(cpu, *words):
                return compiled.run([compiled.VAMOS, '-C', cpu, '-V', 'root:' + d,
                                     '--'] + list(words), d)
            if options is None:
                code, text = vamos(cpu, 'mb5', '--run', 'memory.bas')
            else:
                code, text = vamos('68020', 'mb5', *options, '--runtime', 'root:',
                                   '--compile', 'memory.bas', 'memory')
                if not code:
                    code, text = vamos(cpu, 'memory')
            try:
                with open(d + '/memory.out', 'rb') as f:
                    got = f.read()
            except OSError:
                got = b''
            if code or got != want:
                wrong += 1
                print(options or 'interpreter', code, text.decode('latin-1')[-300:])
                for n, (a, b) in enumerate(zip(want.split(b'\n'), got.split(b'\n')), 1):
                    if a != b:
                        print('  line %d: want %r, got %r' % (n, a, b))
    print('memory: %d good, %d wrong' % (1 + len(compiled.TARGETS) - wrong, wrong))
    return 1 if wrong else 0


if __name__ == '__main__':
    sys.exit(main())
