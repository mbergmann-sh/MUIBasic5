#!/usr/bin/env python3
"""The preprocessor for ACE programs: text, messages, and #include.

  pre.py TOOL

What the texts become was compared with YAP, the preprocessor of ACE 3.0.1;
docs/DECISIONS.md names the differences.
"""
import os
import subprocess
import sys
import tempfile

# program, what --pre prints without blank lines; or the message
TEXTS = [
    ('#define ONE 1\nx=ONE:y=one:PRINT "ONE";ONES;a.ONE\n', 'x=1:y=one:PRINT "ONE";ONES;a.ONE\n'),
    ('#define TWO (ONE+1)\n#define ONE 1\nx=TWO\n', 'x=(1+1)\n'),
    ('#define MAC(x,y) x*(y)\nq=MAC(3, f(1,2))\n', 'q=3*(f(1,2))\n'),
    ('#define MAC(x) x\nq=MAC(1,2)\n', 'wrong number of arguments'),
    ('#define A A\nq=A\n', 'q=A\n'),
    ('#define A 1 /* one */\nq=A\n', 'q=1\n'),
    ('#define A 1\nq=A\n#undef A\nq=A\n', 'q=1\nq=A\n'),
    ('#define A 1\n#ifdef A\nx\n#else\ny\n#endif\n#ifndef A\n#ifdef A\na\n#else\nb\n#endif\n#else\nz\n#endif\n', 'x\nz\n'),
    ('#ifdef A\n', '#ifdef without #endif'),
    ('#endif\n', '#endif without #ifdef'),
    ('#else\n', '#else without #ifdef'),
    ('#nothing\n', 'unknown line'),
    ('a { b { c } d } e\n{ x\ny } z\n', 'a   e\n z\n'),
    ('x=a{\n}b\n', 'x=a b\n'),
    ('a="{ /* " \' rest\nREM rest\nb // rest\n', 'a="{ /* "\nb\n'),
    ('#define SET(a,b) a = b \\\n: PRINT a\nSET(x,5)\n', 'x = 5 : PRINT x\n'),
    ('#include "nothing.h"\n', 'file not found nothing.h'),
    ('#include nothing\n', 'file name expected'),
    ('x=&HA:y=1E5\n#define HA 2\n#define E5 3\nx=&HA:y=1E5\n', 'x=&HA:y=1E5\nx=&HA:y=1E5\n'),
]
FILES = {
    'main.b': '#include "sub/one.h"\n#include "sub/one.h"\n#include <two.h>\n'
              'PRINT ONE;TWO\nPRINT fromtwo&\nx=1/0\n',
    'sub/one.h': '#define ONE 1\n#include "near.h"\n',
    'sub/near.h': 'PRINT "near"\n',
    'inc/two.h': '#define TWO 2\n\n\nfromtwo&=22\n',
    'bad.b': '#include "sub/bad.h"\n',
    'sub/bad.h': '\n\nPRINT 1\nx=1/0\n',
    'wrong.b': '#include "sub/wrong.h"\n',
    'sub/wrong.h': '\nPRINT )\n',
}


def main():
    tool = os.path.abspath(sys.argv[1])
    good = bad = 0

    def check(what, got, want):
        nonlocal good, bad
        if want in got if want[-1] != '\n' else want == got:
            good += 1
        else:
            bad += 1
            print('%s\n  got  %r\n  want %r' % (what, got, want))

    with tempfile.TemporaryDirectory() as d:
        def run(*words):
            r = subprocess.run([tool] + list(words), cwd=d, stdin=subprocess.DEVNULL,
                               stdout=subprocess.PIPE, stderr=subprocess.STDOUT, timeout=30)
            return r.stdout.decode('latin-1')

        for name, text in FILES.items():
            os.makedirs(os.path.dirname(os.path.join(d, name)), exist_ok=True)
            with open(os.path.join(d, name), 'w', newline='\n') as f:
                f.write(text)
        for text, want in TEXTS:
            with open(os.path.join(d, 't.b'), 'w', newline='\n') as f:
                f.write(text)
            got = ''.join(l for l in run('--pre', 't.b').splitlines(True) if l.strip())
            check(text, got, want)
        out = run('-I', 'inc', '--run', 'main.b')
        for want in ('near', ' 1  2 ', ' 22 ', 'main.b:6: error 11'):
            check('files', out, want)
        check('once', str(out.count('near')), '1')
        check('place of an error at run time', run('--run', 'bad.b'), 'sub/bad.h:4: error 11')
        check('place of a syntax error', run('--check', 'wrong.b'), 'sub/wrong.h:2:')
        with open(os.path.join(d, 't.b'), 'w') as f:
            f.write('PRINT ABC\n')
        check('-D', run('-D', 'ABC=7', '--pre', 't.b').lstrip('\n'), 'PRINT 7\n')
        with open(os.path.join(d, 'args.b'), 'w') as f:
            f.write('PRINT ARGCOUNT; ARG$(0); "|"; ARG$(1); "|"; ARG$(2); "|"; ARG$(3); "|"\n')
        check('ARG$', run('--run', 'args.b', 'one', 'two words'), ' 2 args.b|one|two words||')
        check('no ARG$', run('--run', 'args.b'), ' 0 args.b||||')
        # the source is never overwritten, whatever the target is called
        for to in ('t.b', './t.b', 'bad.b'):
            with open(os.path.join(d, to), 'rb') as f:
                before = f.read()
            check('target ' + to, run('--compile', 't.b', to), 'is not overwritten')
            with open(os.path.join(d, to), 'rb') as f:
                check('still there', str(f.read() == before), 'True')
        for words, want in (
                (('--cpu', '68040', '--fpu', '--compile', 't.b'),
                 'example: ... --compile t.b t'),
                (('--compile',), 'program text is missing after --compile'),
                (('--tok', 't.b'), '--tok t.b t.tok'),
                (('--run',), 'example: mb5 --run program.bas')):
            check('missing name', run(*words), want)
        for text, want in (
                ('OPTION DIALECT MB5\nSELECT CASE 7\nCASE 7: PRINT "seven"\nEND SELECT\n', 'seven'),
                ('REM first\n  option dialect ace : PRINT LPAD$("x",3,".")\n', '..x')):
            with open(os.path.join(d, 'dialect.bas'), 'w') as f:
                f.write(text)
            check('option dialect', run('--run', 'dialect.bas'), want)
    print('preprocessor and command line: %d good, %d wrong' % (good, bad))
    return 1 if bad else 0


if __name__ == '__main__':
    sys.exit(main())
