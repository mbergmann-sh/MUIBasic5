#!/usr/bin/env python3
"""Compiled programs have to write the same files as the interpreter.

  compiled.py TOOL RUNTIME [-t] [PROGRAM...]

TOOL is the command line tool for this computer, RUNTIME the directory with the
mb5rt files. Every program of tests/run and some of tests/amigabasic is
interpreted here, compiled for every target and run in vamos (from amitools,
found in PATH or with the variable VAMOS). compare.py compares the interpreter
with the original. -t prints the times.
"""
import glob
import os
import shutil
import subprocess
import sys
import tempfile
import time

ROOT = os.path.dirname(os.path.dirname(os.path.dirname(os.path.abspath(__file__))))
VAMOS = os.environ.get('VAMOS', os.path.expanduser('~/amitools-venv/bin/vamos'))
# options of the compiler, processor of vamos
TARGETS = [(['--cpu', '68000', '-O0'], '68000'),
           (['--cpu', '68020', '-O0'], '68020'),
           (['--cpu', '68000', '-O1'], '68000'),
           (['--cpu', '68020', '-O1'], '68020')]
# need the text of a program while it runs (CHAIN MERGE)
SKIP = {'chain1', 'chain2', 'chain3', 'chain4', 'chain5'}
# programs that are started by another one
MORE = {'link1': ['link2', 'link3', 'link4']}
SKIP.update(*MORE.values())


def results(directory, source):
    """All files a program has written, and its messages."""
    found = {}
    for name in sorted(os.listdir(directory)):
        path = os.path.join(directory, name)
        if os.path.isfile(path) and name not in source:
            with open(path, 'rb') as f:
                found[name] = f.read()
    return found


def run(command, directory):
    done = subprocess.run(command, cwd=directory, stdin=subprocess.DEVNULL,
                          stdout=subprocess.PIPE, stderr=subprocess.STDOUT,
                          timeout=60)
    text = done.stdout
    try:                                         # vamos prints latin-1 as UTF-8
        text = text.decode('utf-8').encode('latin-1')
    except UnicodeError:
        pass
    return done.returncode, text


def difference(want, got):
    for name in sorted(set(want) | set(got)):
        a, b = want.get(name), got.get(name)
        if a is None or b is None:
            return '%s: only from the %s' % (name, 'compiled program' if a is None
                                             else 'interpreter')
        if a != b:
            for n, (x, y) in enumerate(zip(a.split(b'\n'), b.split(b'\n')), 1):
                if x != y:
                    return '%s:%d: %r, compiled %r' % (name, n, x, y)
            return '%s: %d bytes, compiled %d' % (name, len(a), len(b))
    return None


def main():
    words = [w for w in sys.argv[1:] if w != '-t']
    tool, runtime = os.path.abspath(words[0]), os.path.abspath(words[1])
    programs = words[2:] or sorted(glob.glob(ROOT + '/tests/run/*.bas')) + [
        ROOT + '/tests/amigabasic/%s.bas' % n for n in ('first', 'arith', 'format')] + [
        ROOT + '/tests/emu/functions.bas', ROOT + '/tests/emu/whole.bas', ROOT + '/tests/emu/real.bas',
        ROOT + '/tests/emu/rest.bas'] + [p for p in sorted(glob.glob(ROOT + '/tests/run/*.b'))
                                         if not p.endswith(('library.b', 'known.b'))] + sorted(
                                             glob.glob(ROOT + '/tests/run/mb5/*.bas'))
    good = wrong = 0
    for path in programs:
        name = os.path.basename(path)
        if name[:-4] in SKIP:
            continue
        dialect = ['--dialect', 'ace'] if name.endswith('.b') else \
                  ['--dialect', 'mb5'] if '/mb5/' in path else []
        with open(path, 'rb') as f:
            text = f.read()
        more = MORE.get(name[:-4], [])
        source = {name}.union(m + '.bas' for m in more)
        with tempfile.TemporaryDirectory() as d:
            with open(os.path.join(d, name), 'wb') as f:
                f.write(text)
            for m in more:
                shutil.copy(os.path.join(os.path.dirname(path), m + '.bas'), d)
            code, said = run([tool] + dialect + ['--run', name], d)
            want = results(d, source)
            want['(screen)'], want['(exit code)'] = said, b'%d' % code
        for options, cpu in TARGETS:
            with tempfile.TemporaryDirectory() as d:
                with open(os.path.join(d, name), 'wb') as f:
                    f.write(text)
                code, said = run([tool] + dialect + ['--runtime', runtime] + options +
                                 ['--compile', name, 'program'], d)
                warnings = said          # the interpreter prints them, too
                for m in more:
                    shutil.copy(os.path.join(os.path.dirname(path), m + '.bas'), d)
                    run([tool, '--runtime', runtime] + options +
                        ['--compile', m + '.bas', m], d)
                if code:
                    problem = 'does not compile: %r' % said
                else:
                    start = time.time()
                    code, said = run([VAMOS, '-C', cpu, '-V', 'root:' + d, '--',
                                      'program'], d)
                    if '-t' in sys.argv:
                        print('%-10s %s %.2f s' % (name, ' '.join(options),
                                                   time.time() - start))
                    got = results(d, source.union(more, {'program'}))
                    # messages name the program, not its text
                    got['(screen)'] = warnings + said
                    got['(exit code)'] = b'%d' % code
                    got['(screen)'] = warnings + said.replace(
                        b'program:', name.encode() + b':')
                    problem = difference(want, got)
            if problem:
                wrong += 1
                print('%s %s: %s' % (name, ' '.join(options), problem))
            else:
                good += 1
    print('compiled: %d good, %d wrong' % (good, wrong))
    return 1 if wrong else 0


if __name__ == '__main__':
    sys.exit(main())
