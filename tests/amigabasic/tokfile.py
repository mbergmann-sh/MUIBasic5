#!/usr/bin/env python3
"""Prototype: read tokenised AmigaBASIC programs (M1, point 3).

The format and the token table come only from comparing files: programs saved by
the original both ways, SAVE "x" and SAVE "x",A (see words.bas, forms.bas,
subs.bas, self.bas). The AmigaBASIC program itself was never examined.
The format is described in docs/TOKENFORMAT.md.

  tokfile.py list FILE              print the program as text
  tokfile.py check FILE.tok FILE.asc  compare with the text saved by AmigaBASIC
  tokfile.py resave FILE NAME OUT   add a first line that saves NAME as text
"""
import struct
import sys

TOKENS = {
    0x80: 'ABS', 0x81: 'ASC', 0x82: 'ATN', 0x83: 'CALL', 0x84: 'CDBL', 0x85: 'CHR$', 0x86: 'CINT',
    0x87: 'CLOSE', 0x88: 'COMMON', 0x89: 'COS', 0x8a: 'CVD', 0x8b: 'CVI', 0x8c: 'CVS',
    0x8d: 'DATA', 0x8e: 'ELSE', 0x8f: 'EOF', 0x90: 'EXP', 0x91: 'FIELD', 0x92: 'FIX', 0x93: 'FN',
    0x94: 'FOR', 0x95: 'GET', 0x96: 'GOSUB', 0x97: 'GOTO', 0x98: 'IF', 0x99: 'INKEY$',
    0x9a: 'INPUT', 0x9b: 'INT', 0x9c: 'LEFT$', 0x9d: 'LEN', 0x9e: 'LET', 0x9f: 'LINE',
    0xa1: 'LOC', 0xa2: 'LOF', 0xa3: 'LOG', 0xa4: 'LSET', 0xa5: 'MID$', 0xa6: 'MKD$', 0xa7: 'MKI$',
    0xa8: 'MKS$', 0xa9: 'NEXT', 0xaa: 'ON', 0xab: 'OPEN', 0xac: 'PRINT', 0xad: 'PUT',
    0xae: 'READ', 0xaf: 'REM', 0xb0: 'RETURN', 0xb1: 'RIGHT$', 0xb2: 'RND', 0xb3: 'RSET',
    0xb4: 'SGN', 0xb5: 'SIN', 0xb6: 'SPACE$', 0xb7: 'SQR', 0xb8: 'STR$', 0xb9: 'STRING$',
    0xba: 'TAN', 0xbc: 'VAL', 0xbd: 'WEND', 0xbe: 'WHILE', 0xbf: 'WRITE', 0xc0: 'ELSEIF',
    0xc1: 'CLNG', 0xc2: 'CVL', 0xc3: 'MKL$', 0xc4: 'AREA', 0xe3: 'STATIC', 0xe4: 'USING',
    0xe5: 'TO', 0xe6: 'THEN', 0xe7: 'NOT', 0xe8: "'", 0xe9: '>', 0xea: '=', 0xeb: '<', 0xec: '+',
    0xed: '-', 0xee: '*', 0xef: '/', 0xf0: '^', 0xf1: 'AND', 0xf2: 'OR', 0xf3: 'XOR', 0xf4: 'EQV',
    0xf5: 'IMP', 0xf6: 'MOD', 0xf7: '\\', 0xf881: 'CHAIN', 0xf882: 'CLEAR', 0xf883: 'CLS',
    0xf884: 'CONT', 0xf885: 'CSNG', 0xf886: 'DATE$', 0xf887: 'DEFINT', 0xf888: 'DEFSNG',
    0xf889: 'DEFDBL', 0xf88a: 'DEFSTR', 0xf88b: 'DEF', 0xf88c: 'DELETE', 0xf88d: 'DIM',
    0xf88f: 'END', 0xf890: 'ERASE', 0xf891: 'ERL', 0xf892: 'ERROR', 0xf893: 'ERR',
    0xf894: 'FILES', 0xf895: 'FRE', 0xf896: 'HEX$', 0xf897: 'INSTR', 0xf898: 'KILL',
    0xf899: 'LIST', 0xf89a: 'LLIST', 0xf89b: 'LOAD', 0xf89c: 'LPOS', 0xf89d: 'LPRINT',
    0xf89e: 'MERGE', 0xf89f: 'NAME', 0xf8a0: 'NEW', 0xf8a1: 'OCT$', 0xf8a2: 'OPTION',
    0xf8a3: 'PEEK', 0xf8a4: 'POKE', 0xf8a5: 'POS', 0xf8a6: 'RANDOMIZE', 0xf8a8: 'RESTORE',
    0xf8a9: 'RESUME', 0xf8aa: 'RUN', 0xf8ab: 'SAVE', 0xf8ad: 'STOP', 0xf8ae: 'SWAP',
    0xf8af: 'SYSTEM', 0xf8b0: 'TIME', 0xf8b1: 'TRON', 0xf8b2: 'TROFF', 0xf8b3: 'VARPTR',
    0xf8b4: 'WIDTH', 0xf8b5: 'BEEP', 0xf8b6: 'CIRCLE', 0xf8b8: 'MOUSE', 0xf8b9: 'POINT',
    0xf8ba: 'PRESET', 0xf8bb: 'PSET', 0xf8bc: 'RESET', 0xf8bd: 'TIMER', 0xf8be: 'SUB',
    0xf8bf: 'EXIT', 0xf8c0: 'SOUND', 0xf8c2: 'MENU', 0xf8c3: 'WINDOW', 0xf8c5: 'LOCATE',
    0xf8c6: 'CSRLIN', 0xf8c7: 'LBOUND', 0xf8c8: 'UBOUND', 0xf8c9: 'SHARED', 0xf8ca: 'UCASE$',
    0xf8cb: 'SCROLL', 0xf8cc: 'LIBRARY', 0xf8d2: 'PAINT', 0xf8d3: 'SCREEN', 0xf8d4: 'DECLARE',
    0xf8d5: 'FUNCTION', 0xf8d6: 'DEFLNG', 0xf8d7: 'SADD', 0xf8d8: 'AREAFILL', 0xf8d9: 'COLOR',
    0xf8da: 'PATTERN', 0xf8db: 'PALETTE', 0xf8dc: 'SLEEP', 0xf8dd: 'CHDIR', 0xf8de: 'STRIG',
    0xf8df: 'STICK', 0xf9f4: 'OFF', 0xf9f5: 'BREAK', 0xf9f6: 'WAIT', 0xf9f8: 'TAB',
    0xf9f9: 'STEP', 0xf9fa: 'SPC', 0xf9fb: 'OUTPUT', 0xf9fc: 'BASE', 0xf9fd: 'AS',
    0xf9fe: 'APPEND', 0xf9ff: 'ALL', 0xfa80: 'WAVE', 0xfa81: 'POKEW', 0xfa82: 'POKEL',
    0xfa83: 'PEEKW', 0xfa84: 'PEEKL', 0xfa85: 'SAY', 0xfa86: 'TRANSLATE$', 0xfa87: 'OBJECT.SHAPE',
    0xfa88: 'OBJECT.PRIORITY', 0xfa89: 'OBJECT.X', 0xfa8a: 'OBJECT.Y', 0xfa8b: 'OBJECT.VX',
    0xfa8c: 'OBJECT.VY', 0xfa8d: 'OBJECT.AX', 0xfa8e: 'OBJECT.AY', 0xfa8f: 'OBJECT.CLIP',
    0xfa90: 'OBJECT.PLANES', 0xfa91: 'OBJECT.HIT', 0xfa92: 'OBJECT.ON', 0xfa93: 'OBJECT.OFF',
    0xfa94: 'OBJECT.START', 0xfa95: 'OBJECT.STOP', 0xfa96: 'OBJECT.CLOSE', 0xfa97: 'COLLISION',
    0xfbff: 'PTAB',
}
REM, DATA, QUOTE, WHILE = 0xAF, 0x8D, 0xE8, 0xBE


def split(data):
    """-> lines (flag, indent, number or None, tokens), names"""
    if data[0] != 0xF5:
        raise ValueError('not a tokenised AmigaBASIC program')
    p, lines = 1, []
    while True:
        size = struct.unpack_from('>H', data, p)[0]
        numbered, size = size >> 15, size & 0x7FFF
        if size == 0:
            break
        rec = data[p:p + size]
        if len(rec) != size or rec[-1] != 0:
            raise ValueError('damaged line at offset %d' % p)
        num = struct.unpack_from('>H', rec, 3)[0] if numbered else None
        lines.append((rec[2], num, rec[5 if numbered else 3:-1]))
        p += size
    p += 3
    p += 1 - (p & 1)    # the names begin at an odd offset
    names = []
    while p < len(data):
        n = data[p]
        names.append(data[p + 1:p + 1 + n].decode('latin-1'))
        p += 1 + n
    return lines, names


def real(value, digits, letter, mark):
    """A floating point constant the way LIST shows it."""
    if value == 0:
        return '0' + mark
    mant, exp = ('%.*e' % (digits - 1, value)).split('e')
    exp = int(exp)
    num = mant.replace('.', '').rstrip('0')
    if 0 <= exp < digits:
        whole = num[:exp + 1].ljust(exp + 1, '0')
        frac = num[exp + 1:]
        if frac:
            return whole + '.' + frac + ('' if mark == '!' else mark)
        return whole + mark
    if exp < 0 and len(num) - exp - 1 <= digits:
        return '.' + '0' * (-exp - 1) + num + ('' if mark == '!' else mark)
    return num[0] + ('.' + num[1:] if num[1:] else '') + '%s%+03d' % (letter, exp)


def text(tok, names):
    out, p, last = '', 0, ''
    name = lambda at: names[struct.unpack_from('>H', tok, at)[0]]
    while p < len(tok):
        c = tok[p]
        # LIST separates a number and a word even if the program did not
        kind = 'number' if 0x0B <= c <= 0x1F else ''
        if c >= 0x80 and TOKENS.get(c if c < 0xF8 else c << 8 | tok[p + 1], "'")[0].isalpha():
            kind = 'word'
        if {kind, last} == {'number', 'word'}:
            out += ' '
        last = kind
        if c == 0x22:                                   # string
            e = tok.find(b'"', p + 1)
            e = len(tok) if e < 0 else e + 1
            out += tok[p:e].decode('latin-1'); p = e
        elif c == 0x01: out += name(p + 1); p += 3      # variable, SUB
        elif c == 0x02: out += name(p + 1); p += 3      # label definition
        elif c == 0x03: out += name(p + 2); p += 4      # label reference
        elif c == 0x08: p += 4                          # address used by block IF
        elif c == 0x0B: out += '&O%o' % struct.unpack_from('>H', tok, p + 1); p += 3
        elif c == 0x0C: out += '&H%X' % struct.unpack_from('>H', tok, p + 1); p += 3
        elif c == 0x0E: out += str(int.from_bytes(tok[p + 1:p + 4], 'big')); p += 4
        elif c == 0x0F: out += str(tok[p + 1]); p += 2
        elif 0x11 <= c <= 0x1A: out += str(c - 0x11); p += 1
        elif c == 0x1C: out += str(struct.unpack_from('>h', tok, p + 1)[0]); p += 3
        elif c == 0x1D: out += real(struct.unpack_from('>f', tok, p + 1)[0], 7, 'E', '!'); p += 5
        elif c == 0x1E: out += str(struct.unpack_from('>i', tok, p + 1)[0]) + '&'; p += 5
        elif c == 0x1F: out += real(struct.unpack_from('>d', tok, p + 1)[0], 16, 'D', '#'); p += 9
        elif c == 0x3A and tok[p + 1:p + 3] == bytes((REM, QUOTE)):   # :REM' is '
            return out + "'" + tok[p + 3:].decode('latin-1')
        elif c == 0x3A and tok[p + 1:p + 2] == b'\x8e': p += 1         # :ELSE is ELSE
        elif 0x20 <= c < 0x7F: out += chr(c); p += 1
        elif c >= 0x80:
            n = 2 if c >= 0xF8 else 1
            code = int.from_bytes(tok[p:p + n], 'big')
            if code not in TOKENS:
                raise ValueError('unknown token %X after %r' % (code, out))
            out += TOKENS[code]; p += n
            if code == REM:
                return out + tok[p:].decode('latin-1')
            if code == DATA:                            # plain text up to the colon
                quoted = False
                while p < len(tok) and (quoted or tok[p] != 0x3A):
                    quoted ^= tok[p] == 0x22
                    out += chr(tok[p]); p += 1
            if code == WHILE and tok[p:p + 1] == b'\xec': p += 1       # WHILE+ is WHILE
        else:
            raise ValueError('unknown code %02X after %r' % (c, out))
    return out


def listing(data):
    lines, names = split(data)
    return [('' if num is None else '%d ' % num) + ' ' * ind + text(tok, names)
            for ind, num, tok in lines]


def resave(data, name):
    """Insert SAVE "name",A:SYSTEM as first line."""
    lines, names = split(data)
    table = b''.join(bytes((len(n),)) + n.encode('latin-1') for n in names + ['A'])
    tok = (b'\xf8\xab "' + name.encode('latin-1') + b'",\x01' + struct.pack('>H', len(names))
           + b':\xf8\xaf')
    out = b'\xf5'
    for ind, num, t in [(0, None, tok)] + lines:
        head = b'' if num is None else struct.pack('>H', num)
        out += struct.pack('>HB', (0 if num is None else 0x8000) | (len(head) + len(t) + 4), ind)
        out += head + t + b'\0'
    out += b'\0\0\0'
    return out + b'\0' * (1 - (len(out) & 1)) + table


def main(argv):
    data = open(argv[2], 'rb').read()
    if argv[1] == 'list':
        sys.stdout.buffer.write(('\n'.join(listing(data)) + '\n').encode('latin-1'))
    elif argv[1] == 'check':
        mine = listing(data)
        orig = open(argv[3], encoding='latin-1', newline='').read().split('\n')
        # SAVE "x",A loses these four characters in REM and DATA; the file has them
        lost = dict.fromkeys((0xF8, 0xFA, 0xFC, 0xFE))
        mine = [a if a == b or a.translate(lost) != b else b for a, b in zip(mine, orig)] \
            + mine[len(orig):]
        if orig and orig[-1] == '':
            orig.pop()
        bad = [(i + 1, a, b) for i, (a, b) in enumerate(zip(mine, orig)) if a != b]
        for i, a, b in bad[:20]:
            print('  line %d\n    here     %r\n    original %r' % (i, a, b))
        print('%s: %d lines, %d different%s' % (argv[2], len(orig), len(bad),
              '' if len(mine) == len(orig) else ', LINE COUNT %d' % len(mine)))
        return 1 if bad or len(mine) != len(orig) else 0
    elif argv[1] == 'resave':
        open(argv[4], 'wb').write(resave(data, argv[3]))
    return 0


if __name__ == '__main__':
    sys.exit(main(sys.argv))
