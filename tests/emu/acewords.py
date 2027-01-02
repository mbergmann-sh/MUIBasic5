#!/usr/bin/env python3
"""Makes build/acewords for tests/emu/acewords.script: programs, the output they must
have, and .bmap files. python3 tests/emu/acewords.py TOOL DIRECTORY-WITH-FD-FILES"""
import glob, os, shutil, subprocess, sys

tool, fd = os.path.abspath(sys.argv[1]), sys.argv[2]
root = os.path.dirname(os.path.dirname(os.path.dirname(os.path.abspath(__file__))))
to = os.path.join(root, 'build', 'acewords')
os.makedirs(to, exist_ok=True)
for path in glob.glob(to + '/*'):
    os.remove(path)
EXPECTED = {
    'hooks': ''.join(' called %d  77 \n %d  12345  4711  %d \n'.replace(' called', 'called')
                     % (i, 1000000 + i, i) for i in (1, 2, 3)),
    'tasks': 'one task: 20000 -1 \ntwo tasks: 40000 -1 \nit goes on:-1 \nremoved:-1 \n'
             'the end, one task is still there:-1 \n',
}
names = []
for path in sorted(glob.glob(root + '/tests/run/*.b')):
    name = os.path.basename(path)[:-2]
    if name in ('library', 'longs', 'callback'):       # need files, or a CALL as on a PC
        continue
    with open(path + '.expected', 'rb') as f:
        EXPECTED[name] = f.read()
    shutil.copy(path, to)
    names.append(name)
EXPECTED.pop('ports')                                  # there is a serial port here
for name in 'hooks', 'tasks', 'taskerr', 'acewin', 'acescreen':
    shutil.copy('%s/tests/emu/%s.b' % (root, name), to)
names += ['hooks', 'tasks', 'taskerr']
for name, text in EXPECTED.items():
    for end in '', 'c':
        with open('%s/%s%s.expected' % (to, name, end), 'wb') as f:
            f.write(text if isinstance(text, bytes) else text.encode('latin-1'))
for name in 'exec', 'utility':
    shutil.copy('%s/%s_lib.fd' % (fd, name), to)
    subprocess.run([tool, '--bmap', name + '_lib.fd', name + '.bmap'], cwd=to, check=True)
with open(to + '/all.script', 'w', newline='\n') as f:
    for name in names:
        f.write('Echo "%s"\n' % name)
        f.write('MB5TEST:build/mb5 --run %s.b >%s.out\n' % (name, name))
        f.write('MB5TEST:build/mb5 --cpu 68040 --fpu --compile %s.b %s_x\n' % (name, name))
        f.write('%s_x >%sc.out\n' % (name, name))
print(len(names), 'programs')
