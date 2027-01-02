#!/usr/bin/env python3
"""MUIBasic5 - is the manual in order?

python3 tests/ide/check_guide.py TOOL

 - the .guide files are those that tools/make_guide.py makes
 - every link leads to a page, every page is reached, no page is there twice
 - both languages have the same pages and the same number of programs
 - lines fit into 76 characters
 - mb5 (TOOL) finds no mistake in the programs
"""
import os
import re
import subprocess
import sys
import tempfile

tool = os.path.abspath(sys.argv[1])
os.chdir(os.path.join(os.path.dirname(os.path.abspath(__file__)), '..', '..'))
sys.path.insert(0, 'tools')
import make_guide

wrong = []
done = subprocess.run([sys.executable, 'tools/make_guide.py', '--check'], stdout=subprocess.PIPE, text=True)
if done.returncode:
    wrong.append(done.stdout.strip())

names, programs = {}, {}
for language in make_guide.TEXTS:
    text = make_guide.guide(language)
    nodes = re.findall(r'^@node "([^"]+)"', text, re.M)
    links = set(re.findall(r'@\{"[^"]*" link "([^"]+)"\}', text))
    names[language] = nodes
    for n in set(nodes):
        if nodes.count(n) > 1:
            wrong.append('%s: %s is there twice' % (language, n))
    wrong += ['%s: nothing leads to %s' % (language, n) for n in nodes if n not in links | {'MAIN'}]
    wrong += ['%s: there is no %s' % (language, n) for n in links - set(nodes)]
    for line in text.split('\n'):
        plain = re.sub(r'@\{"([^"]*)" link "[^"]+"\}|@\{u?b\}', lambda m: m[1] or '', line)
        if not line.startswith('@node') and len(plain.replace('\\\\', '\\').replace('\\@', '@')) > 76:
            wrong.append('%s: too long: %s' % (language, plain))
    found = []
    for node, _, lines in make_guide.pages(language):
        for i, line in enumerate(lines):
            if line == '%program':
                end = i + 1
                while end < len(lines) and (lines[end].startswith('  ') or not lines[end]):
                    end += 1
                found.append((node, '\n'.join(s[2:] for s in lines[i + 1:end]) + '\n'))
    programs[language] = found
if names['english'] != names['deutsch']:
    wrong.append('the pages differ: %s' % sorted(set(names['english']) ^ set(names['deutsch'])))
if [n for n, _ in programs['english']] != [n for n, _ in programs['deutsch']]:
    wrong.append('the programs differ')

with tempfile.TemporaryDirectory() as place:
    path = os.path.join(place, 'p.bas')
    for language in programs:
        for node, text in programs[language]:
            with open(path, 'w', encoding='latin1') as f:
                f.write(text)
            done = subprocess.run([tool, '--check', path], stdin=subprocess.DEVNULL,
                                  stdout=subprocess.PIPE, stderr=subprocess.STDOUT, encoding='latin1')
            if done.returncode:
                wrong.append('%s, %s: %s' % (language, node, done.stdout.strip()))

for w in wrong:
    print('guide:', w)
print('guide: %d pages, %d programs, %d wrong' % (
    sum(map(len, names.values())), sum(map(len, programs.values())), len(wrong)))
sys.exit(bool(wrong))
