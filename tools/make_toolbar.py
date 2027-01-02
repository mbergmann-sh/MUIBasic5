#!/usr/bin/env python3
"""Draw the pictures of the toolbar and write them as C data (ARGB).

Usage: make_toolbar.py ide/src/toolbar_images.h [preview.png]     (needs Pillow)
"""
import sys
from PIL import Image, ImageDraw

SIZE, S = 20, 8                       # pixels, supersampling
INK, PAPER, BLUE, LIGHT = (40, 44, 60), (255, 255, 255), (46, 98, 176), (150, 190, 240)
GREEN, RED, GOLD, GREY = (40, 150, 70), (196, 52, 44), (236, 176, 48), (130, 136, 150)


class Pen:
    def __init__(self):
        self.im = Image.new('RGBA', (SIZE * S, SIZE * S), (0, 0, 0, 0))
        self.d = ImageDraw.Draw(self.im)

    def poly(self, points, fill, edge=INK, width=1):
        p = [(x * S, y * S) for x, y in points]
        self.d.polygon(p, fill=fill)
        if edge:
            self.d.line(p + [p[0], p[1]], fill=edge, width=int(width * S), joint='curve')

    def line(self, points, fill=INK, width=1.0):
        self.d.line([(x * S, y * S) for x, y in points], fill=fill, width=int(width * S),
                    joint='curve')

    def disc(self, x, y, r, fill, edge=None, width=1.0):
        self.d.ellipse([(x - r) * S, (y - r) * S, (x + r) * S, (y + r) * S], fill=fill,
                       outline=edge, width=int(width * S))

    def arc(self, x, y, r, a, b, fill, width):
        self.d.arc([(x - r) * S, (y - r) * S, (x + r) * S, (y + r) * S], a, b, fill=fill,
                   width=int(width * S))


def sheet(p, x=3, y=1, w=13, h=17, fold=4):
    p.poly([(x, y), (x + w - fold, y), (x + w, y + fold), (x + w, y + h), (x, y + h)], PAPER)
    p.poly([(x + w - fold, y), (x + w - fold, y + fold), (x + w, y + fold)], LIGHT)


def new(p):
    sheet(p)
    p.poly([(12.5, 10), (15.5, 10), (15.5, 12.5), (18, 12.5), (18, 15.5), (15.5, 15.5),
            (15.5, 18), (12.5, 18), (12.5, 15.5), (10, 15.5), (10, 12.5), (12.5, 12.5)],
           GREEN, PAPER, 0.5)


def open_(p):
    p.poly([(1.5, 4), (7, 4), (9, 6), (16, 6), (16, 16.5), (1.5, 16.5)], (200, 140, 30))
    p.poly([(4.5, 9), (19, 9), (16, 16.5), (1.5, 16.5)], GOLD)


def save(p):
    p.poly([(2, 2), (16, 2), (18, 4), (18, 18), (2, 18)], BLUE)
    p.poly([(5.5, 2), (14, 2), (14, 7.5), (5.5, 7.5)], (205, 210, 220), None)
    p.poly([(11, 3), (12.8, 3), (12.8, 6.5), (11, 6.5)], BLUE, None)
    p.poly([(4.5, 10), (15.5, 10), (15.5, 17.4), (4.5, 17.4)], PAPER, None)
    for y in (12, 14, 16):
        p.line([(6, y), (14, y)], GREY, 0.8)


def undo(p, way=1):
    f = (lambda x: x) if way > 0 else (lambda x: SIZE - x)
    a = (200, 360 + 70) if way > 0 else (110, 340)
    p.arc(10 + 0.5 * way, 11, 6.5, a[0], a[1], BLUE, 2.6)
    p.poly([(f(0.8), 9.5), (f(8.3), 10.5), (f(3.2), 3.6)], BLUE, None)


def redo(p):
    undo(p, -1)


def cut(p):
    p.line([(5.5, 2), (12.5, 13)], GREY, 2)
    p.line([(14.5, 2), (7.5, 13)], GREY, 2)
    p.disc(10, 9, 0.9, INK)
    p.disc(5.8, 15, 2.9, None, RED, 1.7)
    p.disc(14.2, 15, 2.9, None, RED, 1.7)


def copy(p):
    sheet(p, 2, 1, 10, 13, 3)
    sheet(p, 8, 6, 10, 13, 3)
    for y in (11.5, 13.5, 15.5):
        p.line([(10, y), (16, y)], BLUE, 0.8)


def paste(p):
    p.poly([(2, 3), (15, 3), (15, 18), (2, 18)], (176, 120, 60))
    p.poly([(5.5, 1.3), (11.5, 1.3), (11.5, 4.6), (5.5, 4.6)], GREY)
    sheet(p, 7.5, 7, 10.5, 12, 3)
    for y in (12, 14, 16):
        p.line([(9.5, y), (16, y)], BLUE, 0.8)


def find(p):
    p.line([(12, 12), (17.5, 17.5)], (150, 90, 30), 3.2)
    p.disc(8, 8, 5.9, (214, 232, 252), INK, 1.7)
    p.arc(8, 8, 3.6, 180, 270, PAPER, 1.2)


def build(p):
    p.poly([(2, 15), (10, 7), (13, 10), (5, 18)], (176, 120, 60))
    p.poly([(7, 4.5), (11, 1.5), (18.5, 9), (15.5, 13), (12.5, 10), (10, 7.5)], GREY)


def run(p):
    p.poly([(4.5, 2), (17.5, 10), (4.5, 18)], (64, 186, 96), (20, 90, 44), 1.2)


def help_(p):
    p.disc(10, 10, 8.6, BLUE, INK, 1)
    p.arc(10, 7.6, 3, 180, 405, PAPER, 2)
    p.line([(11.6, 9.3), (10, 11), (10, 12.6)], PAPER, 2)
    p.disc(10, 15.2, 1.25, PAPER)


PICTURES = [('NEW', new), ('OPEN', open_), ('SAVE', save), ('UNDO', undo), ('REDO', redo),
            ('CUT', cut), ('COPY', copy), ('PASTE', paste), ('FIND', find), ('BUILD', build),
            ('RUN', run), ('HELP', help_)]


def main():
    images = []
    for name, draw in PICTURES:
        pen = Pen()
        draw(pen)
        images.append(pen.im.resize((SIZE, SIZE), Image.LANCZOS))
    with open(sys.argv[1], 'w', newline='\n') as f:
        f.write('/* Written by tools/make_toolbar.py. Do not edit. */\n'
                'enum { %s, PICTURES };\n#define PICTURE_SIZE %d\n\n'
                'static const ULONG picture[PICTURES][PICTURE_SIZE * PICTURE_SIZE] = {\n'
                % (', '.join('PIC_' + n for n, _ in PICTURES), SIZE))
        for (name, _), im in zip(PICTURES, images):
            f.write('{ /* %s */\n' % name)
            data = ['0x%02x%02x%02x%02x' % (a, r, g, b) if a else '0' for r, g, b, a in im.getdata()]
            for i in range(0, len(data), 10):
                f.write(','.join(data[i:i + 10]) + ',\n')
            f.write('},\n')
        f.write('};\n')
    if len(sys.argv) > 2:
        big = Image.new('RGB', ((SIZE + 6) * len(images), SIZE + 6), (170, 170, 170))
        for i, im in enumerate(images):
            big.paste(im, (i * (SIZE + 6) + 3, 3), im)
        big.resize((big.width * 4, big.height * 4), Image.NEAREST).save(sys.argv[2])


main()
