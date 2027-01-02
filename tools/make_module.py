#!/usr/bin/env python3
"""Puts ide/modules/mui.bas into core/src/mb5_guimui.c, so that the GUI builder needs no
further file.    python tools/make_module.py [check]"""
import os, sys
here = os.path.dirname(os.path.dirname(os.path.abspath(__file__)))
with open(os.path.join(here, 'ide/modules/mui.bas'), encoding='latin-1') as f:
    lines = f.read().splitlines()
text = '''/* Made from ide/modules/mui.bas by tools/make_module.py; change it there. */
#include <stddef.h>
#include "mb5_gui.h"

const char *const mb5_gui_module[] = {
''' + ''.join('    "%s",\n' % l.replace('\\', '\\\\').replace('"', '\\"') for l in lines) + '''    NULL
};
'''
path = os.path.join(here, 'core/src/mb5_guimui.c')
if sys.argv[1:] == ['check']:
    with open(path, encoding='latin-1') as f:
        if f.read() != text:
            sys.exit('mb5_guimui.c is old: python tools/make_module.py')
else:
    with open(path, 'w', encoding='latin-1', newline='\n') as f:
        f.write(text)
