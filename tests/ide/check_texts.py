"""MUIBasic5 - do the texts of the IDE belong together?

python tests/ide/check_texts.py

 - catalogue: .cd, .ct and the generated header have the same texts, and both
   languages use the same % fields and the same number of buttons
 - help: every word that works (compat/matrix.csv) is in both lists
 - the texts for errors are those of core/src/mb5_parse.c
"""
import csv
import os
import re
import sys

os.chdir(os.path.join(os.path.dirname(os.path.abspath(__file__)), '..', '..'))
wrong = []


def read(name, encoding='latin1'):
    with open(name, encoding=encoding) as f:
        return f.read()


cd = re.findall(r'^(MSG_\w+) \((\d+)//\)\n(.*)$', read('ide/locale/MUIBasic5.cd'), re.M)
ct = re.findall(r'^(MSG_\w+)\n(.*)$', read('ide/locale/deutsch.ct'), re.M)
header = dict(re.findall(r'^#define (MSG_\w+) (\d+)$', read('ide/include/mb5_strings.h'), re.M))
texts = dict(re.findall(r'^#define (MSG_\w+)_STR "(.*)"$', read('ide/include/mb5_strings.h'), re.M))
german = dict(ct)
if [n for n, _, _ in cd] != [n for n, _ in ct]:
    wrong.append('the .cd and the .ct do not have the same names')
for name, number, text in cd:
    if header.get(name) != number or texts.get(name) != text:
        wrong.append('%s: the header is old, run make locale' % name)
    other = german.get(name, '')
    if re.findall(r'%\w+', text) != re.findall(r'%\w+', other):
        wrong.append('%s: other %% fields in German' % name)
    if text.count('|') != other.count('|'):
        wrong.append('%s: other number of buttons in German' % name)

for name, text in [(n, t) for n, _, t in cd] + ct:       # buttons of one question
    keys = [k.lower() for k in re.findall(r'_(.)', text)]
    if name.endswith('_GADS') and len(keys) != len(set(keys)):
        wrong.append('%s: two buttons with the same key' % name)

source = read('core/src/mb5_parse.c', 'utf-8')
listed = source[source.index('const char *mb5_error_text('):]
errors = re.findall(r'"([^"]*)"', listed[:listed.index('};')])
if errors != [text for name, _, text in cd if name.startswith('MSG_E_')]:
    wrong.append('MSG_E_...: not the texts of mb5_error_text()')
listed = read('core/src/mb5_qbasic.c', 'utf-8').split('const char *mb5_q_text(')[1]
if re.findall(r'"([^"]*)"', listed[:listed.index('};')]) != \
        [text for name, _, text in cd if name.startswith('MSG_Q_')]:
    wrong.append('MSG_Q_...: not the texts of mb5_q_text()')

with open('compat/matrix.csv', newline='') as f:
    works = {r['word'] for r in csv.DictReader(f) if r['interpreter'] != 'open'}
for name in ('ide/help/commands.english', 'ide/help/commands.deutsch'):
    there = re.findall(r'^@(.*)\n>', read(name), re.M)
    for word in sorted(works - set(there)):
        wrong.append('%s: %s is missing' % (name, word))
    for word in sorted(set(there) - works):
        wrong.append('%s: %s does not work yet' % (name, word))
    if there != sorted(there):
        wrong.append('%s: not in order' % name)

for w in wrong:
    print('texts:', w)
print('texts: %d in the catalogue, %d words, %d wrong' % (len(cd), len(works), len(wrong)))
sys.exit(bool(wrong))
