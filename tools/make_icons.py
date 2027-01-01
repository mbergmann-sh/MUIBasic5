#!/usr/bin/env python3
"""Draw the MUIBasic5 icons and write Amiga .info files in NewIcons format.

Each .info holds a 4-colour planar image for systems without NewIcons support
and two palette images (normal, selected) in the IM1=/IM2= tool types.
Usage: make_icons.py <output directory>      (needs Pillow)
"""
import os, struct, sys
from PIL import Image, ImageChops, ImageDraw, ImageFont

W, H, S = 52, 46, 8                 # icon size, supersampling factor
COLORS = 64                         # including colour 0 = transparent
GREY = (149, 149, 149)              # Workbench background, for edge blending
SHADOW = (84, 84, 88)
SHADOW_OFFSET = (2, 2)              # short shadow, light from top left
INK = (22, 24, 34)
FONT = "/usr/share/fonts/truetype/dejavu/DejaVuSans-Bold.ttf"


class Pen:
    """Draws in icon pixels on a supersampled canvas."""
    def __init__(self):
        self.im = Image.new("RGBA", (W * S, H * S), (0, 0, 0, 0))
        self.d = ImageDraw.Draw(self.im)

    def poly(self, pts, fill):
        self.d.polygon([(x * S, y * S) for x, y in pts], fill=fill)

    def box(self, x0, y0, x1, y1, fill):
        self.d.rectangle((x0 * S, y0 * S, x1 * S - 1, y1 * S - 1), fill=fill)

    def grad(self, pts, top, bottom):
        mask = Image.new("L", self.im.size, 0)
        ImageDraw.Draw(mask).polygon([(x * S, y * S) for x, y in pts], fill=255)
        ys = [p[1] for p in pts]
        y0, y1 = min(ys) * S, max(ys) * S
        g = Image.new("RGBA", self.im.size)
        gd = ImageDraw.Draw(g)
        for y in range(int(y0), int(y1) + 1):
            t = (y - y0) / max(1, y1 - y0)
            c = tuple(round(a + (b - a) * t) for a, b in zip(top, bottom))
            gd.line((0, y, W * S, y), fill=c + (255,))
        self.im.paste(g, (0, 0), mask)

    def five(self, cx, cy, size, top, bottom, edge=INK, width=1.3):
        f = ImageFont.truetype(FONT, int(size * S))
        m = Image.new("L", self.im.size, 0)
        o = Image.new("L", self.im.size, 0)
        ImageDraw.Draw(m).text((cx * S, cy * S), "5", 255, font=f, anchor="mm")
        ImageDraw.Draw(o).text((cx * S, cy * S), "5", 255, font=f, anchor="mm",
                               stroke_width=int(width * S), stroke_fill=255)
        self.im.paste(edge + (255,), (0, 0), o)
        box = m.getbbox()
        g = Image.new("RGBA", self.im.size)
        gd = ImageDraw.Draw(g)
        for y in range(box[1], box[3]):
            t = (y - box[1]) / (box[3] - box[1])
            c = tuple(round(a + (b - a) * t) for a, b in zip(top, bottom))
            gd.line((0, y, W * S, y), fill=c + (255,))
        self.im.paste(g, (0, 0), m)
        # thin highlight on the upper left edge of the digit
        hl = ImageChops.subtract(m, ImageChops.offset(m, int(.8 * S), int(.8 * S)))
        self.im.paste((255, 250, 205, 255), (0, 0), hl)


def rect(x0, y0, x1, y1):
    return [(x0, y0), (x1, y0), (x1, y1), (x0, y1)]


def code_lines(p, x, y, step, active):
    """Coloured bars that read as highlighted source code."""
    yel, wht, grn, cya, pnk = ((255, 214, 72), (238, 240, 250), (104, 226, 120),
                               (98, 206, 255), (255, 132, 150))
    rows = [[(0, 6, yel), (7, 14, wht)], [(3, 8, cya), (9, 19, grn)],
            [(3, 11, wht), (12, 16, pnk)], [(3, 7, cya), (8, 13, wht)],
            [(0, 5, yel)]]
    for i, row in enumerate(rows):
        if active and i == 2:
            p.box(x - 1, y + i * step - 1, x + 21, y + i * step + 3, (52, 92, 190))
        for a, b, c in row:
            p.box(x + a, y + i * step, x + b, y + i * step + 2, c)


def program(selected):
    p = Pen()
    p.box(2, 2, 42, 38, INK)
    p.grad(rect(3, 3, 41, 37), (222, 224, 232), (168, 172, 186))
    p.box(3, 3, 41, 4, (250, 250, 255)); p.box(3, 3, 4, 37, (250, 250, 255))
    p.box(40, 4, 41, 37, (112, 116, 132)); p.box(4, 36, 41, 37, (112, 116, 132))
    a, b = ((92, 168, 255), (36, 96, 214)) if selected else ((116, 146, 204), (62, 88, 152))
    p.grad(rect(5, 5, 39, 11), a, b)
    p.box(6, 6, 10, 10, (236, 238, 246)); p.box(7, 7, 9, 9, INK)
    p.box(30, 6, 33, 10, (236, 238, 246)); p.box(35, 6, 38, 10, (236, 238, 246))
    p.box(12, 7, 24, 9, (238, 242, 255))
    p.box(5, 12, 39, 35, INK)
    top = (30, 46, 104) if selected else (26, 32, 62)
    p.grad(rect(6, 13, 39, 35), top, (14, 18, 40))
    code_lines(p, 8, 15, 4, selected)
    if selected:
        p.five(38, 30, 31, (255, 246, 150), (255, 148, 20))
    else:
        p.five(38, 30, 31, (255, 226, 96), (226, 104, 20))
    return p


def front(p, x0, y0, x1, y1, bright):
    """Drawer front with label and handle."""
    hi, lo = ((150, 180, 232), (70, 100, 170)) if bright else ((132, 160, 212), (62, 88, 150))
    p.box(x0, y0, x1, y1, INK)
    p.grad(rect(x0 + 1, y0 + 1, x1 - 1, y1 - 1), hi, lo)
    p.box(x0 + 1, y0 + 1, x1 - 1, y0 + 2, (206, 222, 250))
    p.box(x0 + 1, y0 + 1, x0 + 2, y1 - 1, (206, 222, 250))
    p.box(x1 - 2, y0 + 2, x1 - 1, y1 - 1, (42, 60, 110))
    p.box(x0 + 2, y1 - 2, x1 - 1, y1 - 1, (42, 60, 110))
    cx = (x0 + x1) / 2
    hy = y1 - 7
    p.box(cx - 7, hy, cx + 7, hy + 4, INK)
    p.grad(rect(cx - 6, hy + 1, cx + 6, hy + 3), (252, 252, 255), (150, 156, 172))


def sheet(p, x, y):
    p.box(x, y, x + 22, y + 20, INK)
    p.box(x + 1, y + 1, x + 21, y + 20, (246, 246, 250))
    for i, (w, c) in enumerate([(9, (40, 84, 200)), (15, (30, 140, 60)), (12, (190, 60, 60))]):
        p.box(x + 3, y + 3 + i * 3, x + 3 + w, y + 4 + i * 3, c)


def drawer(selected):
    p = Pen()
    if selected:
        # open: cabinet behind, drawer pulled towards the viewer
        p.poly([(8, 9), (42, 9), (46, 23), (4, 23)], INK)
        p.poly([(9.2, 10), (40.8, 10), (44.6, 22), (5.4, 22)], (34, 42, 74))
        sheet(p, 17, 5); sheet(p, 9, 2)
        front(p, 2, 19, 48, 42, True)
        p.five(25, 27.6, 15, (255, 246, 150), (255, 148, 20), width=1)
    else:
        p.poly([(8, 9), (42, 9), (47, 17), (3, 17)], INK)
        p.poly([(8.8, 10), (41.2, 10), (45.2, 16), (4.8, 16)], (184, 204, 240))
        front(p, 3, 16, 47, 40, False)
        p.five(25, 25, 16, (255, 226, 96), (226, 104, 20), width=1)
    return p


def finish(p):
    """Scale down, harden the outline, add the short shadow."""
    small = p.im.resize((W, H), Image.BOX)
    mask = small.getchannel("A").point(lambda a: 255 if a >= 128 else 0)
    flat = Image.new("RGBA", (W, H), GREY + (255,))
    flat.alpha_composite(small)
    out = Image.new("RGBA", (W, H), (0, 0, 0, 0))
    sh = Image.new("L", (W, H), 0)
    sh.paste(mask, SHADOW_OFFSET)
    out.paste(SHADOW + (255,), (0, 0), sh)
    out.paste(flat, (0, 0), mask)
    return out


def quantise(img):
    """Return (palette, pixels); colour 0 is transparent."""
    q = img.convert("RGB").quantize(COLORS - 1, method=Image.Quantize.MEDIANCUT,
                                    dither=Image.Dither.NONE)
    used = sorted(set(v for v, a in zip(q.tobytes(), img.getchannel("A").tobytes()) if a))
    raw = q.getpalette()
    remap = {v: i + 1 for i, v in enumerate(used)}
    pal = [GREY] + [tuple(raw[v * 3:v * 3 + 3]) for v in used]
    return pal, [remap[v] if a else 0
                 for v, a in zip(q.tobytes(), img.getchannel("A").tobytes())]


# --- NewIcons tool types --------------------------------------------------

def encode(values, bits, room):
    """Pack values into 7-bit text lines; every line starts on a value."""
    per_line = room * 7 // bits
    lines = []
    for i in range(0, len(values), per_line):
        s = "".join(format(v, "0%db" % bits) for v in values[i:i + per_line])
        s += "0" * (-len(s) % 7)
        line = bytearray()
        for k in range(0, len(s), 7):
            v = int(s[k:k + 7], 2)
            line.append(v + 0x20 if v < 0x50 else v - 0x50 + 0xA1)
        lines.append(bytes(line))
    return lines


def newicon(tag, pal, px):
    n = len(pal)
    head = bytes([ord("B"), 0x21 + W, 0x21 + H, 0x21 + (n >> 6), 0x21 + (n & 63)])
    rgb = [c for col in pal for c in col]
    first = (120 - 5) * 7 // 8
    lines = [head + encode(rgb[:first], 8, 115)[0]]
    lines += encode(rgb[first:], 8, 120)
    lines += encode(px, max(1, (n - 1).bit_length()), 120)
    return [tag + l for l in lines]


# --- .info file -----------------------------------------------------------

def planar(img):
    """Four standard Workbench 2+ pens: 0 grey, 1 black, 2 white, 3 blue."""
    pens = [GREY, (0, 0, 0), (255, 255, 255), (59, 103, 162)]
    rgb, al = img.convert("RGB"), img.getchannel("A")
    row = (W + 15) // 16 * 2
    planes = [bytearray(row * H) for _ in range(2)]
    for y in range(H):
        for x in range(W):
            if not al.getpixel((x, y)):
                continue
            c = rgb.getpixel((x, y))
            v = min(range(4), key=lambda i: sum((a - b) ** 2 for a, b in zip(c, pens[i])))
            for b in range(2):
                if v >> b & 1:
                    planes[b][y * row + x // 8] |= 0x80 >> (x & 7)
    return struct.pack(">5hIBBI", 0, 0, W, H, 2, 1, 3, 0, 0) + bytes(planes[0] + planes[1])


def info(images, kind, stack=0):
    WBDRAWER, NO_POS = 2, 0x80000000
    is_drawer = kind == WBDRAWER
    tools = [b" ", b"*** DON'T EDIT THE FOLLOWING LINES!! ***"]
    for tag, im in zip((b"IM1=", b"IM2="), images):
        tools += newicon(tag, *quantise(im))
    assert max(map(len, tools)) <= 127
    out = struct.pack(">HH", 0xE310, 1)
    out += struct.pack(">I4h3H5IHI", 0, 0, 0, W, H + 1, 0x0006, 0x0003, 1,
                       1, 1, 0, 0, 0, 0, 1)
    out += struct.pack(">BBIIIIIII", kind, 0, 0, 1, NO_POS, NO_POS,
                       1 if is_drawer else 0, 0, stack)
    assert len(out) == 78
    if is_drawer:
        dd = struct.pack(">4hBB2I5I2h2HH", 40, 30, 420, 180, 255, 255, 0, 0x0240027F,
                         0, 0, 0, 0, 0, 90, 40, 65535, 65535, 1)
        dd += struct.pack(">ii", 0, 0)        # view origin
        assert len(dd) == 56
        out += dd
    out += planar(images[0]) + planar(images[1])
    out += struct.pack(">I", (len(tools) + 1) * 4)
    for t in tools:
        out += struct.pack(">I", len(t) + 1) + t + b"\0"
    if is_drawer:
        out += struct.pack(">IH", 0, 0)       # DrawerData2: default view
    return out


def main(dest):
    os.makedirs(os.path.join(dest, "MUIBasic5"), exist_ok=True)
    sets = {"program": [finish(program(s)) for s in (0, 1)],
            "drawer": [finish(drawer(s)) for s in (0, 1)]}
    with open(os.path.join(dest, "MUIBasic5.info"), "wb") as f:
        f.write(info(sets["drawer"], 2))
    with open(os.path.join(dest, "MUIBasic5", "MUIBasic5.info"), "wb") as f:
        f.write(info(sets["program"], 3, 65536))
    z = 5
    sheet_ = Image.new("RGB", (4 * (W * z + 30) + 30, H * z + H + 80), GREY)
    for i, im in enumerate(sets["drawer"] + sets["program"]):
        x = 30 + i * (W * z + 30)
        big = im.resize((W * z, H * z), Image.NEAREST)
        sheet_.paste(big, (x, 25), big)
        sheet_.paste(im, (x + W * z // 2 - W // 2, H * z + 50), im)
    sheet_.save(os.path.join(dest, "preview.png"))


if __name__ == "__main__":
    main(sys.argv[1] if len(sys.argv) > 1 else ".")
