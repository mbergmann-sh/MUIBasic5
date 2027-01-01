#!/usr/bin/env python3
"""Writes ptab1.bas and tab1.bas (PTAB, TAB and SPC in the original) and seed1.bas, which stops at the
question of RANDOMIZE; the screenshot of the timeout shows it."""
import os

here = os.path.dirname(os.path.abspath(__file__))
HEAD = """ON ERROR GOTO fail
GOTO main
fail:e=ERR:RESUME NEXT
main:
OPEN "ptab1.out" FOR OUTPUT AS #1
"""
steps = ['PRINT PTAB(50);', 'PRINT PTAB(50);"ab";', 'PRINT "abcdefghij";PTAB(20);', 'PRINT "abcdefghij";PTAB(20);"x";',
         'PRINT PTAB(0);', 'PRINT PTAB(7);', 'PRINT PTAB(8);', 'PRINT PTAB(50);TAB(10);', 'PRINT PTAB(50);TAB(3);"x";',
         'PRINT PTAB(50),', 'PRINT PTAB(50),"x";', 'PRINT PTAB(50);SPC(2);', 'PRINT "ab";PTAB(50.6);', 'PRINT PTAB(-1);',
         'PRINT PTAB(32767);', 'PRINT PTAB(32768&);', 'PRINT PTAB(700);', 'PRINT PTAB(700);"x";', 'PRINT PTAB(50)',
         'PRINT PTAB(600);"abcdef";', 'PRINT #1,"[";PTAB(50);"]";', 'PRINT USING "##";PTAB(50);5;', 'a$=PTAB(50)',
         'WIDTH 20:PRINT PTAB(300);"ab";', 'WIDTH 255:PRINT "ab";']
lines = []
for s in steps:
    lines += ['CLS:e=0:' + s, 'p=POS(0):x=WINDOW(4):y=WINDOW(5)',
              'PRINT #1,"%s =>";e;p;x;y' % s.replace('"', "'")]
with open(os.path.join(here, 'ptab1.bas'), 'w', newline='\n') as f:
    f.write(HEAD + '\n'.join(lines) + '\nCLOSE #1\nSYSTEM\n')
lines = []
for s in ('PRINT "ab";TAB(10)', 'PRINT "ab";SPC(3)', 'PRINT "ab";TAB(10);', 'PRINT TAB(10)', 'PRINT "ab" SPC(3)',
          'PRINT #2,"ab";TAB(10)', 'PRINT #2,"ab";SPC(3)', 'PRINT #2,"end"'):
    lines += ['CLS:e=0:' + s, 'p=POS(0):y=CSRLIN:PRINT #1,"%s =>";e;p;y' % s.replace('"', "'")]
with open(os.path.join(here, 'tab1.bas'), 'w', newline='\n') as f:
    f.write(HEAD.replace('ptab1', 'tab1') + 'OPEN "tab2.out" FOR OUTPUT AS #2\n' + '\n'.join(lines) + '\nCLOSE\nSYSTEM\n')
with open(os.path.join(here, 'seed1.bas'), 'w', newline='\n') as f:
    f.write('PRINT "before"\nRANDOMIZE\nPRINT "after"\n')
