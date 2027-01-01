#!/usr/bin/env python3
"""The runtime files may only hold instructions their processor really has.

  instructions.py OBJDUMP DIRECTORY

The 68040 and the 68060 lack parts of the 68881, the 68060 also the integer
multiplication and division with 64 bits; 68040.library and 68060.library
emulate them, slowly. Programs for the 68020 with FPU run there too, so the same
goes for them: on the emulated 68040 they had -0 where the code says 0.0.
Exit code 1 if there are any.
"""
import collections
import re
import subprocess
import sys

FPU = re.compile(r'^f[a-z]')
# in hardware on the 68040; condition codes are checked by their start
FP040 = re.compile(r'^f(move|movem|[sd]move|abs|[sd]abs|neg|[sd]neg|add|[sd]add|'
                   r'sub|[sd]sub|mul|[sd]mul|sgldiv|sglmul|div|[sd]div|sqrt|'
                   r'[sd]sqrt|cmp|tst|save|restore|nop)[bwlsdxp]?$')
FPCONDITION = re.compile(r'^f(b|s|db|trap)'
                         r'(f|eq|ogt|oge|olt|ole|ogl|or|un|ueq|ugt|uge|ult|ule|ne|t|'
                         r'sf|seq|gt|ge|lt|le|gl|gle|ngle|ngl|nle|nlt|nge|ngt|sne|st)'
                         r'[wlx]?$')
LONG = re.compile(r'^(mul[su]l|div[su]l)$')


def wrong(kind, name, operands):
    if FPU.match(name):
        condition = FPCONDITION.match(name)
        if condition:
            return kind[:3] == '060' and condition.group(1) != 'b'
        if kind[:3] == '060' and re.match(r'^f(int|intrz)[bwlsdxp]?$', name):
            return None
        return not FP040.match(name)
    return kind[:3] == '060' and LONG.match(name) and ':' in operands


def main():
    bad = 0
    for kind in ('020fpu', '040fpu', '060fpu'):
        text = subprocess.run([sys.argv[1], '-d', '%s/mb5rt.%s' % (sys.argv[2], kind)],
                              stdout=subprocess.PIPE, check=True).stdout
        found, where, count = collections.Counter(), {}, 0
        for line in text.decode('latin-1').splitlines():
            part = line.split('\t')
            if len(part) < 3:
                continue
            words = part[2].split(None, 1)
            if not words:
                continue
            count += 1
            operands = words[1] if len(words) > 1 else ''
            if wrong(kind, words[0], operands):
                found[words[0]] += 1
                where.setdefault(words[0], line.replace('\t', ' ').strip())
        for name, n in found.most_common():
            print('mb5rt.%s: %d x %s, first %s' % (kind, n, name, where[name]))
        print('mb5rt.%s: %d instructions, %d wrong' % (kind, count,
                                                       sum(found.values())))
        bad += len(found)
    return 1 if bad else 0


if __name__ == '__main__':
    sys.exit(main())
