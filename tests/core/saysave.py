#!/usr/bin/env python3
"""SAYSAVE: the two files and the errors. On a PC the letters are the samples.
python3 tests/core/saysave.py TOOL"""
import os, subprocess, sys, tempfile, wave

tool = os.path.abspath(sys.argv[1])
good = wrong = 0


def check(what, want, got):
    global good, wrong
    good, wrong = good + (want == got), wrong + (want != got)
    if want != got:
        print('saysave: %s: wanted %r, got %r' % (what, want, got))


def svx(path):
    """rate and samples; every length has to be right"""
    with open(path, 'rb') as f:
        d = f.read()
    n = lambda at, size=4: int.from_bytes(d[at:at + size], 'big')
    assert d[:4] == b'FORM' and d[8:16] == b'8SVXVHDR' and n(4) == len(d) - 8 and n(16) == 20
    assert n(20) == n(44) and (n(24), n(28)) == (0, 0) and d[34:36] == b'\1\0' and n(36) == 65536
    assert d[40:44] == b'BODY' and len(d) == 48 + n(44) + n(44) % 2
    return n(32, 2), d[48:48 + n(44)]


def wav(path):
    with wave.open(path) as w:
        assert (w.getnchannels(), w.getsampwidth()) == (1, 1)
        assert os.path.getsize(path) == 44 + w.getnframes() + w.getnframes() % 2
        return w.getframerate(), bytes(x ^ 128 for x in w.readframes(w.getnframes()))


with tempfile.TemporaryDirectory() as d:
    def run(text, keys=b'', dialect='mb5'):
        with open(os.path.join(d, 'x.bas'), 'w') as f:
            f.write(text)
        r = subprocess.run([tool, '--dialect', dialect, '--run', 'x.bas'], cwd=d, input=keys,
                           capture_output=True, timeout=20)
        return (r.stdout + r.stderr).decode('latin-1')

    def files():
        return sorted(x for x in os.listdir(d) if x != 'x.bas')

    def both(name):
        return svx(os.path.join(d, name + '.8svx')), wav(os.path.join(d, name + '.wav'))

    check('name', '', run('SAYSAVE TRANSLATE$("Zappa"), "a"\n'))
    check('name: files', ['a.8svx', 'a.wav'], files())
    check('name: sound', ((22200, b'Zappa'),) * 2, both('a'))
    check('endings', '', run('SAYSAVE "AA1B","b.WAV":SAYSAVE "AA","c.8svx":SAYSAVE "AA","d.x"\n'))
    check('endings: files', ['a', 'b', 'c', 'd.x'], sorted({x[:x.rindex('.')] for x in files()}))
    check('endings: sound', ((22200, b'AA1B'),) * 2, both('b'))
    check('settings', '', run('DIM m%(8):FOR i=0 TO 8:READ m%(i):NEXT\n'
                              'DATA 110,0,150,0,10000,32,10,0,0\nSAYSAVE "dd","e",m%\n'))
    check('settings: sound', ((10000, b'22'),) * 2, both('e'))
    check('requester', '[Save speech as (.8svx and .wav)]\n', run('SAYSAVE "AA1"\n', b'f\n'))
    check('requester: sound', ((22200, b'AA1'),) * 2, both('f'))
    before = files()
    check('no file', '[Save speech as (.8svx and .wav)]\n', run('SAYSAVE "AA1"\n', b'\n'))
    check('no file: files', before, files())
    run('DIM m%(8):FOR i=0 TO 8:READ m%(i):NEXT\nDATA 110,0,150,0,9000,64,10,0,0\n'
        'SAYSAVE "AA",,m%\n', b'g\n')
    check('requester and settings', ((9000, b'AA'),) * 2, both('g'))
    check('errors', ' 64  53  5 \n',
          run('ON ERROR GOTO f\nDIM s%(7)\nSAYSAVE "A",""\nSAYSAVE "A","no/no"\nSAYSAVE "A","h",s%\n'
              'PRINT\nSYSTEM\nf:PRINT ERR;:RESUME NEXT\n'))
    check('errors: files', False, 'h.wav' in files())
    check('AmigaBASIC: no word', ' 3 \n', run('saysave=3:PRINT saysave\n', dialect='amigabasic'))
    check('ACE: no word', ' 3\n', run('saysave=3:PRINT saysave\n', dialect='ace').replace(' \n', '\n'))
print('saysave: %d good, %d wrong' % (good, wrong))
sys.exit(bool(wrong))
