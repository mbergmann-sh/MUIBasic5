#!/usr/bin/env python3
"""compat/matrix.csv has to list every reserved word, with the right dialects."""
import csv
import re
import sys

words = {}
for m in re.finditer(r'^WORD\((\w+), "([^"]+)", ([^)]+)\)',
                     open('core/include/mb5_words.def').read(), re.M):
    words[m[2]] = ('yes' if 'MB5_AMIGABASIC' in m[3] else 'no',
                   'yes' if 'MB5_ACE' in m[3] else 'no')
rows = {r['word']: (r['amigabasic'], r['ace']) for r in csv.DictReader(open('compat/matrix.csv'))}
wrong = [w for w in sorted(set(words) | set(rows)) if words.get(w) != rows.get(w)]
print('matrix: %d words, %d wrong %s' % (len(rows), len(wrong), ' '.join(wrong)))
for column in ('interpreter', 'compiler'):
    state = [r[column] for r in csv.DictReader(open('compat/matrix.csv')) if r['word'] in words]
    print('  %s: %s' % (column, ', '.join('%s %d' % (s, state.count(s)) for s in sorted(set(state)))))
sys.exit(bool(wrong))
