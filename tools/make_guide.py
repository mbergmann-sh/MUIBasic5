#!/usr/bin/env python3
"""MUIBasic5 - the manual as an AmigaGuide file.

  python tools/make_guide.py            writes ide/help/MUIBasic5.english.guide and .deutsch.guide
  python tools/make_guide.py --check    only says whether they are up to date

Made of ide/help/manual.LANGUAGE.txt (UTF-8), of ide/help/commands.LANGUAGE, which the
IDE uses, too, and of the run-time errors in core/src/mb5_vm.c. Form of the manual:

  === node | title        a new page
  # text                  a heading
  * text                  an item of a list
  two spaces              the line stays as it is, in a fixed font
  %program                the lines behind it are a whole program;
                          tests/ide/check_guide.py lets mb5 look at it
  %errors                 the list of errors
  [[node|label]]          a link
  anything else           a paragraph, broken into lines here
"""
import os
import re
import sys

WIDTH = 74
TEXTS = {
    'english': {'contents': 'Contents', 'commands': 'All commands from A to Z',
                'intro': 'Click a word. The Help key in the editor shows the same.', 'form': 'Syntax'},
    'deutsch': {'contents': 'Inhalt', 'commands': 'Alle Befehle von A bis Z',
                'intro': 'Klicken Sie auf ein Wort. Die Help-Taste im Editor zeigt dasselbe.',
                'form': 'Schreibweise'},
}
LINK = re.compile(r'\[\[([^|\]]+)\|([^\]]+)\]\]')


def escape(text):
    return text.replace('\\', '\\\\').replace('@', '\\@')


def finish(line):
    """A line of text with links; everything else is escaped."""
    out, at = '', 0
    for m in LINK.finditer(line):
        out += escape(line[at:m.start()])
        out += '@{"%s" link "%s"}' % (m[2].replace('\0', ' '), m[1])
        at = m.end()
    return out + escape(line[at:])


def wrap(text, first='', rest=''):
    """Lines of at most WIDTH characters; a link counts as its label and stays whole."""
    text = LINK.sub(lambda m: '[[%s|%s]]' % (m[1], m[2].replace(' ', '\0')), text)
    lines, line, length = [], first, len(first)
    for word in text.split(' '):
        size = len(LINK.sub(lambda m: m[2], word))
        if length > len(first if not lines else rest) and length + 1 + size > WIDTH:
            lines.append(line)
            line, length = rest, len(rest)
        elif length > len(first if not lines else rest):
            line += ' '
            length += 1
        line += word
        length += size
    return [finish(s) for s in lines + [line]]


def errors():
    with open('core/src/mb5_vm.c', encoding='utf-8') as f:
        part = f.read().split('const char *mb5_runtime_text(')[1]
    return re.findall(r'\{(\d+), "([^"]*)"\}', part[:part.index('};')])


def commands(language):
    """[(word, [forms], text)]"""
    with open('ide/help/commands.' + language, encoding='latin1') as f:
        parts = f.read().split('\n@')
    out = []
    for part in parts:
        lines = part.lstrip('@').rstrip('\n').split('\n')
        out.append((lines[0], [s[1:] for s in lines[1:] if s.startswith('>')],
                    [s for s in lines[1:] if not s.startswith('>')]))
    return out


def node_name(word):
    return 'cmd_' + word.replace('$', '_S').replace('.', '_')


def pages(language):
    """[(node, title, [lines])] of the written part"""
    out = []
    with open('ide/help/manual.%s.txt' % language, encoding='utf-8') as f:
        for line in f.read().split('\n'):
            if line.startswith('=== '):
                node, title = line[4:].split(' | ', 1)
                out.append((node, title, []))
            else:
                out[-1][2].append(line)
    return out


def body(lines):
    out = []
    for line in lines:
        if line.startswith('  '):
            out.append(escape(line))
        elif line.startswith('# '):
            out += ([''] if out and out[-1] else []) + ['@{b}' + finish(line[2:]) + '@{ub}']
        elif line.startswith('* '):
            out += wrap(line[2:], '* ', '  ')
        elif line == '%program':
            if out and out[-1]:
                out.append('')
        elif line == '%errors':
            out += [''] + ['  %3s  %s' % e for e in errors()] + ['']
        elif line:
            out += wrap(line)
        elif out and out[-1]:
            out.append('')
    while out and not out[-1]:
        out.pop()
    return out


def guide(language):
    t = TEXTS[language]
    out = ['@database MUIBasic5.guide', '@author "Michael Bergmann"',
           '@(c) "Copyright 2027 Michael Bergmann"', '@width %d' % WIDTH, '']

    def node(name, title, lines, toc='MAIN'):
        out.append('@node "%s" "%s"' % (name, title.replace('"', "'")))
        if name != 'MAIN':
            out.append('@toc "%s"' % toc)
        out.extend([''] + ['@{b}' + escape(title) + '@{ub}', ''] + lines + [''])
        out.extend(['@endnode', ''])

    for name, title, lines in pages(language):
        node(name, title, body(lines))
    words = commands(language)
    lines, row, column = wrap(t['intro']) + [''], '', 0
    letter = ''
    for word, _, _ in words:
        if word[0] != letter or column == 4:
            if row:
                lines.append(row.rstrip())
            if word[0] != letter:
                if letter:
                    lines.append('')
                letter = word[0]
            row, column = '', 0
        row += '@{"%s" link "%s"}%s' % (word, node_name(word), ' ' * (18 - len(word)))
        column += 1
    node('commands', t['commands'], lines + [row.rstrip()])
    for word, forms, text in words:
        lines = ['@{b}' + t['form'] + '@{ub}']
        for s in forms:
            lines += wrap(s, '  ', '      ')
        lines.append('')
        for s in text:
            lines += wrap(s)
        node(node_name(word), word, lines, 'commands')
    return '\n'.join(out).rstrip('\n') + '\n'


def main():
    os.chdir(os.path.join(os.path.dirname(os.path.abspath(__file__)), '..'))
    old = 0
    for language in TEXTS:
        name = 'ide/help/MUIBasic5.%s.guide' % language
        new = guide(language).encode('latin1')
        there = b''
        if os.path.exists(name):
            with open(name, 'rb') as f:
                there = f.read().replace(b'\r\n', b'\n')
        if there == new:
            continue
        old += 1
        if '--check' in sys.argv:
            print('%s is old, run python tools/make_guide.py' % name)
        else:
            with open(name, 'wb') as f:
                f.write(new)
            print('%s: %d bytes' % (name, len(new)))
    return '--check' in sys.argv and old


if __name__ == '__main__':
    sys.exit(bool(main()))
