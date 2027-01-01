#!/usr/bin/env python3
"""Copies of the programs of the Extras disk for tests, as text. Those that ask for
file names get fixed ones and end with SYSTEM, so that they run alone.
   python3 tools/extras-copies.py local/basic TO build/mb5.host"""
import os, re, shutil, subprocess, sys

source, to, tool = sys.argv[1:4]


def text(name):
    return subprocess.run([tool, '--list', os.path.join(source, name)], capture_output=True,
                          check=True).stdout.decode('latin-1')


def copy(name, new, *changes):
    t = text(name)
    for old, other in changes:
        t, n = re.subn(old, lambda m: other, t, count=1, flags=re.M)
        assert n, (name, old)
    with open(os.path.join(to, new + '.bas'), 'w', encoding='latin-1', newline='\n') as f:
        f.write(t)


END = (r'^ *END$', 'SYSTEM')
copy('SaveILBM', 'xsave', (r'^INPUT "FileSpec.*$', 'ILBMname$="demo.ilbm"'), END)
copy('LoadILBM-SaveACBM', 'xconv', (r'^INPUT "   IFF.*$', 'ILBMname$="demo.ilbm"'),
     (r'^INPUT "   ACBM.*$', 'ACBMname$="demo.acbm"'), END)
copy('LoadACBM', 'xload', (r'^INPUT "   ACBM.*$', 'ACBMname$="demo.acbm"'),
     (END[0], 'OPEN "xload.out" FOR OUTPUT AS 1:PRINT #1,"error: ";loadError$:CLOSE 1\nSYSTEM'))
copy('ConvertFD', 'xfd', (r'^  INPUT "Enter name of .fd.*$', '  fdFilename$="dos_lib.fd"'),
     (r'^  INPUT "Enter name of .bmap.*$', '  bmapFilename$="made.bmap"'), END)
for name in 'Library', 'BitPlanes', 'Screen', 'Music', 'ScreenPrint', 'Picture', 'ObjEdit', 'Speech', 'Terminal', 'Picture2':
    copy(name, name)
for name in 'dos', 'exec', 'graphics':
    shutil.copy(os.path.join(source, name + '.bmap'), to)
shutil.copy(os.path.join(source, 'FD1.3', 'dos_lib.fd'), to)
