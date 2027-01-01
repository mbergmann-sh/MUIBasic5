#!/usr/bin/env python3
"""mb5 --bmap: python3 tests/core/fd.py TOOL [FILE.fd FILE.bmap]...
Without pairs a small file of its own; a pair has to give exactly that .bmap."""
import os, subprocess, sys, tempfile

tool = os.path.abspath(sys.argv[1])
good = wrong = 0


def check(what, ok, said=''):
    global good, wrong
    good, wrong = good + bool(ok), wrong + (not ok)
    if not ok:
        print('fd: %s is wrong %s' % (what, said))


def convert(d, *names):
    r = subprocess.run([tool, '--bmap'] + list(names), cwd=d, capture_output=True, text=True, timeout=20)
    return r.returncode, r.stdout + r.stderr


def read(path):
    with open(path, 'rb') as f:
        return f.read()


SAMPLE = b"""* a comment
##base _TestBase
##bias 30
##public
One(a,b)(D0/D1)
Two(a , b)( a0, d2 )
##private
Hidden()()
##public
Three()
##bias 300
Wait(signals)(d0)\r
Bad(a)(A5)
Long(a)(d0-d1/a0)
tAn(x)(d0)
All(a,b,c,d,e,f,g,h,i,j,k,l,m)(d0/d1/d2/d3/d4/d5/d6/d7/a0/a1/a2/a3/a4)
##end
after the end
"""
WANTED = (b'One\0\xff\xe2\1\2\0' b'Two\0\xff\xdc\x09\3\0' b'Hidden\0\xff\xd6\0' b'Three\0\xff\xd0\0'
          b'xWait\0\xfe\xd4\1\0' b'xtAn\0\xfe\xc2\1\0'
          b'All\0\xfe\xbc\1\2\3\4\5\6\7\x08\x09\x0a\x0b\x0c\x0d\0')

with tempfile.TemporaryDirectory() as d:
    def write(name, text):
        with open(os.path.join(d, name), 'wb') as f:
            f.write(text)

    write('test_lib.fd', SAMPLE)
    code, said = convert(d, 'test_lib.fd')
    check('exit code', code == 0, said)
    check('.bmap', code == 0 and read(os.path.join(d, 'test.bmap')) == WANTED)
    check('message', 'registers: Bad\n' in said and 'registers: Long\n' in said and '7 routines' in said, said)
    write('cr.fd', SAMPLE.replace(b'\r', b'').replace(b'\n', b'\r'))
    convert(d, 'cr.fd', 'x.bmap')
    check('file with CR', read(os.path.join(d, 'x.bmap')) == WANTED)
    for text in b'One(a)(d9)\n', b'One(a)(d0\n', b'One\n', b'##bias x\n', b'print "hello"\n':
        write('bad.fd', b'* first\n' + text)
        code, said = convert(d, 'bad.fd')
        check(repr(text), code == 20 and 'bad.fd:2:' in said and not os.path.exists(os.path.join(d, 'bad.bmap')), said)
    write('empty.fd', b'')
    check('empty file', convert(d, 'empty.fd')[0] == 20)
    check('missing file', convert(d, 'none.fd')[0] == 20)
    check('name of the source as target', convert(d, 'test_lib.fd', 'test_lib.fd')[0] == 20 and
          read(os.path.join(d, 'test_lib.fd')) == SAMPLE)
    for fd, bmap in zip(sys.argv[2::2], sys.argv[3::2]):
        code, said = convert(d, os.path.abspath(fd), 'pair.bmap')
        check(fd, code == 0 and read(os.path.join(d, 'pair.bmap')) == read(bmap), said)
print('fd: %d good, %d wrong' % (good, wrong))
sys.exit(wrong != 0)
