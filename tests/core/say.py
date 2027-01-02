#!/usr/bin/env python3
"""SAY and TRANSLATE$: which arguments are taken. python3 tests/core/say.py TOOL"""
import os, subprocess, sys, tempfile

tool = os.path.abspath(sys.argv[1])
PROGRAM = """DIM m%(8),short%(7),s(8)
FOR i=0 TO 8:READ u%(i),lo%(i),hi%(i):m%(i)=u%(i):NEXT
DATA 110,65,320,0,0,1,150,40,400,0,0,1,22200,5000,28000,64,0,64,10,0,11,0,0,1,0,0,2
ON ERROR GOTO fail
e=0:SAY "AA1":PRINT "text";e
e=0:SAY "AA1",m%:PRINT "array";e
e=0:SAY "AA1",m%(0):PRINT "element";e
e=0:SAY "AA1",short%:PRINT "short";e
e=0:SAY "AA1",s:PRINT "single";e
FOR i=0 TO 8
m%(i)=lo%(i):e=0:SAY "AA1",m%:PRINT i;e;
m%(i)=hi%(i):e=0:SAY "AA1",m%:PRINT e;
m%(i)=lo%(i)-1:e=0:SAY "AA1",m%:PRINT e;
m%(i)=hi%(i)+1:e=0:SAY "AA1",m%:PRINT e
m%(i)=u%(i):NEXT
e=0:a$=TRANSLATE$("one")+"/"+TRANSLATE$(""):PRINT a$;e
SYSTEM
fail:e=ERR:RESUME NEXT
"""
RANGES = ['%d 0 0 5 5' % i for i in range(9)]
RANGES[2] = '2 0 0 0 5'                          # measured
RANGES[8] = '8 0 0 5 0'
WANTED = ['text 0', 'array 0', 'element 0', 'short 5', 'single 13'] + \
         RANGES + ['one/ 0']
with tempfile.TemporaryDirectory() as d:
    with open(os.path.join(d, 'say.bas'), 'w') as f:
        f.write(PROGRAM)
    r = subprocess.run([tool, '--dialect', 'amigabasic', '--run', 'say.bas'], cwd=d,
                       capture_output=True, text=True, timeout=20)
got = [' '.join(x.split()) for x in (r.stdout + r.stderr).splitlines()]
wrong = [(a, b) for a, b in zip(WANTED + [''] * (len(got) - len(WANTED)), got + [''] * (len(WANTED) - len(got))) if a != b]
for w in wrong:
    print('say: wanted %r, got %r' % w)
print('say: %d good, %d wrong' % (len(WANTED) - len(wrong), len(wrong)))
sys.exit(bool(wrong))
