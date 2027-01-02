#!/usr/bin/env python3
"""For tests/emu/idemanual.script: the manual with another page first, as MultiView
always begins with MAIN.   pages.py TO_DIRECTORY"""
import os
import sys
sys.path.insert(0, os.path.join(os.path.dirname(os.path.abspath(__file__)), '..', '..', '..', 'tools'))
import make_guide

os.chdir(os.path.join(os.path.dirname(os.path.abspath(__file__)), '..', '..', '..'))
os.makedirs(sys.argv[1], exist_ok=True)
text = make_guide.guide('deutsch')
for node in 'commands', 'preprocessor', 'cmd_GADGET', 'errors':
    new = text.replace('"MAIN"', '"START"').replace('"%s"' % node, '"MAIN"')
    with open(os.path.join(sys.argv[1], node + '.guide'), 'wb') as f:
        f.write(new.encode('latin1'))
for node, _, lines in make_guide.pages('deutsch'):
    for i, line in enumerate(lines):
        if node == 'examples' and line == '%program' and lines[i + 1].startswith('  WINDOW'):
            end = lines.index('', i)
            with open(os.path.join(sys.argv[1], 'circles.bas'), 'wb') as f:
                f.write(('\n'.join(s[2:] for s in lines[i + 1:end]) + '\n').encode('latin1'))
