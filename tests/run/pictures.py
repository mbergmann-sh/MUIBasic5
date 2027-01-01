#!/usr/bin/env python3
"""Compares the drawings of draw.bas dot by dot with those of AmigaBASIC.

  pictures.py FILE...     draw.out of the original is the measure

Letters look different since AmigaOS 2.0 (topaz.font), so drawings with text
are only counted. The error number and the place of the text cursor count, too.
"""
import os
import sys

HERE = os.path.dirname(os.path.abspath(__file__))
ORIGINAL = HERE + '/../amigabasic/original/draw.out'
LETTERS = ('PRINT',)


def read(name):
    with open(name, encoding='latin-1') as f:
        lines = f.read().split('\n')
    found, other, i = {}, [], 0
    while i < len(lines):
        if lines[i].startswith('== '):
            title, error, x, y = lines[i][3:].rsplit(None, 3)
            found[title] = ((error, x, y), lines[i + 1:i + 25])
            i += 25
        else:
            other.append(lines[i].strip())
            i += 1
    return found, [line for line in other if line]


def main():
    want, other = read(ORIGINAL)
    wrong = 0
    for name in sys.argv[1:]:
        got, got_other = read(name)
        bad = 0
        for title, (head, rows) in want.items():
            mine = got.get(title)
            letters = title.startswith(LETTERS)
            if mine and mine[0] == head and (letters or mine[1] == rows):
                continue
            bad += 1
            print('%s: %s' % (name, title), head, mine and mine[0])
            for a, b in zip(rows, mine[1] if mine else []):
                if a != b:
                    print('   ' + a + '   ' + b)
        for a, b in zip(other, got_other):
            if a != b:
                print('%s: %r, here %r' % (name, a, b))
        print('%s: %d drawings the same, %d different' % (name, len(want) - bad, bad))
        wrong += bad
    return wrong != 0


if __name__ == '__main__':
    sys.exit(main())
