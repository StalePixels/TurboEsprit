"""The dashboard: 320 x 104, under the street. All flat colours, drawn at its size.

usage: dash.py OUT_FOLDER [LOOK.png]

dash.bin: the picture by columns, then the wheel's middle turned to the left and
to the right. It uses the palette from index PANEL on; the colours are in COLOURS."""
import math
import sys

from PIL import Image, ImageDraw

from colours import PANEL
from space import rgb

W, H = 320, 104
NAMES = ('black deep dark mid soft tan tan2 tan3 tan4 rim rim2 rim3 face tick red white glass wood wood2 '
         'arrow_left arrow_right low_fuel hot fault chrome chrome2 lcd lcd2 key key2 line badge badge2 needle').split()
COLOURS = dict(zip(NAMES, ('000 001 111 112 223 321 432 543 654 111 222 444 001 667 700 777 013 310 420 '
                           '020 020 200 200 210 666 444 030 141 333 555 000 040 760 740').split()))
I = {n: PANEL + k for k, n in enumerate(NAMES)}
CX, CY = 160, 88                # the middle of the wheel
DIALS = {'revs': (138, 46, 18), 'speed': (182, 46, 18), 'fuel': (81, 44, 13), 'heat': (239, 44, 13)}


def ring(d, x, y, r1, r2, c, a1=0, a2=360):
    d.pieslice((x - r1, y - r1, x + r1, y + r1), a1, a2, fill=c)


def spot(a, r):
    a = math.radians(a)
    return math.cos(a) * r, math.sin(a) * r


def dial(d, x, y, r, marks, red_from, sweep=(140, 400)):
    d.ellipse((x - r - 2, y - r - 2, x + r + 2, y + r + 2), fill=I['chrome2'])
    d.ellipse((x - r - 1, y - r - 1, x + r + 1, y + r + 1), fill=I['black'])
    d.ellipse((x - r, y - r, x + r, y + r), fill=I['face'])
    a0, a1 = sweep
    for k in range(marks):
        a = a0 + (a1 - a0) * k / (marks - 1)
        c = I['red'] if k >= red_from else I['tick']
        big = k % 2 == 0
        p, q = spot(a, r - 1), spot(a, r - (3 if big and r > 15 else 2))
        d.line((x + p[0], y + p[1], x + q[0], y + q[1]), fill=c)


DIGITS = {'0': '757', '1': '262', '2': '727', '3': '737', '4': '571', '5': '747', '6': '447', '7': '711', '8': '777', '9': '771'}
SMALL = {'0': (7, 5, 5, 5, 7), '1': (2, 6, 2, 2, 7), '2': (7, 1, 7, 4, 7), '3': (7, 1, 7, 1, 7), '4': (5, 5, 7, 1, 1), '5': (7, 4, 7, 1, 7),
         '6': (7, 4, 7, 5, 7), '7': (7, 1, 2, 2, 2), '8': (7, 5, 7, 5, 7), '9': (7, 5, 7, 1, 7), 'E': (7, 4, 6, 4, 7), 'F': (7, 4, 6, 4, 4),
         'C': (7, 4, 4, 4, 7), 'H': (5, 5, 7, 5, 5), 'M': (5, 7, 7, 5, 5), 'P': (7, 5, 7, 4, 4), 'R': (6, 5, 6, 5, 5), 'X': (5, 5, 2, 5, 5)}


def small(im, s, x, y, c):
    for ch in s:
        for v, row in enumerate(SMALL.get(ch, (0,) * 5)):
            for u in range(3):
                if row >> (2 - u) & 1:
                    im.putpixel((x + u, y + v), c)
        x += 4


def arrow(d, x, y, way, c):
    d.polygon([(x - 6 * way, y), (x, y - 5), (x, y + 5)], fill=c)
    d.rectangle((min(x, x + 5 * way), y - 2, max(x, x + 5 * way), y + 2), fill=c)


def panel():
    im = Image.new('P', (W, H), I['black'])
    d = ImageDraw.Draw(im)
    # the shelf under the windscreen
    d.rectangle((0, 0, W, 3), fill=I['deep'])
    d.rectangle((0, 3, W, 9), fill=I['dark'])
    d.rectangle((0, 3, W, 3), fill=I['soft'])
    for x in range(14, 74, 4):
        d.rectangle((x, 5, x + 2, 6), fill=I['black'])
        d.rectangle((W - x - 3, 5, W - x - 1, 6), fill=I['black'])
    # leather to both sides
    for m in (0, 1):
        def q(*p):
            return [((W - 1 - x) if m else x, y) for x, y in p]
        d.polygon(q((0, 10), (64, 10), (58, 103), (0, 103)), fill=I['tan'])
        d.polygon(q((0, 10), (64, 10), (63, 14), (0, 14)), fill=I['tan3'])
        d.polygon(q((0, 15), (62, 15), (62, 17), (0, 17)), fill=I['tan2'])
        d.line(q((0, 19), (61, 19)), fill=I['line'])
        for x in range(0, 60, 3):
            d.point(q((x, 20)), fill=I['tan4'])
        d.polygon(q((0, 82), (59, 82), (58, 103), (0, 103)), fill=I['tan2'])
        d.line(q((0, 82), (59, 82)), fill=I['tan4'])
        d.line(q((0, 81), (59, 81)), fill=I['line'])
    # left: an air vent and the radio
    d.rectangle((8, 26, 52, 46), fill=I['black'])
    d.rectangle((9, 27, 51, 45), fill=I['dark'])
    for y in range(29, 45, 4):
        d.rectangle((11, y, 49, y + 1), fill=I['black'])
        d.line((11, y + 2, 49, y + 2), fill=I['soft'])
    d.rectangle((29, 28, 31, 44), fill=I['mid'])
    d.rectangle((8, 52, 52, 76), fill=I['black'])
    d.rectangle((9, 53, 51, 75), fill=I['dark'])
    d.rectangle((17, 55, 43, 62), fill=I['lcd'])
    small(im, '98', 20, 56, I['lcd2'])
    small(im, '5', 30, 56, I['lcd2'])
    im.putpixel((28, 60), I['lcd2'])
    for x in (12, 48):
        d.ellipse((x - 2, 56, x + 2, 60), fill=I['chrome2'])
        d.point((x, 57), fill=I['white'])
    for k in range(6):
        d.rectangle((12 + k * 6, 67, 16 + k * 6, 71), fill=I['key'])
        d.line((12 + k * 6, 67, 16 + k * 6, 67), fill=I['key2'])
    # right: a vent and switches
    d.rectangle((267, 26, 311, 46), fill=I['black'])
    d.rectangle((268, 27, 310, 45), fill=I['dark'])
    for y in range(29, 45, 4):
        d.rectangle((270, y, 308, y + 1), fill=I['black'])
        d.line((270, y + 2, 308, y + 2), fill=I['soft'])
    d.rectangle((288, 28, 290, 44), fill=I['mid'])
    d.rectangle((267, 52, 311, 76), fill=I['black'])
    d.rectangle((268, 53, 310, 75), fill=I['dark'])
    for k in range(4):
        x = 271 + k * 10
        d.rectangle((x, 57, x + 7, 71), fill=I['key'])
        d.rectangle((x, 57, x + 7, 63), fill=I['key2'])
        d.line((x, 57, x + 7, 57), fill=I['chrome'])
        d.rectangle((x + 2, 66, x + 5, 67), fill=I['red'] if k == 1 else I['tick'])
    # the box of the instruments
    d.polygon([(66, 10), (254, 10), (262, 103), (58, 103)], fill=I['deep'])
    d.polygon([(66, 10), (254, 10), (254, 12), (66, 12)], fill=I['mid'])
    d.line((66, 10, 58, 103), fill=I['mid'])
    d.line((254, 10, 262, 103), fill=I['mid'])
    dial(d, *DIALS['revs'], 9, 7)
    dial(d, *DIALS['speed'], 11, 99)
    dial(d, *DIALS['fuel'], 5, 99, (200, 340))
    dial(d, *DIALS['heat'], 5, 4, (200, 340))
    x, y, r = DIALS['revs']
    for k in (0, 4, 8):
        p = spot(140 + 260 * k / 8, r - 7)
        small(im, str(k), round(x + p[0]) - 1, round(y + p[1]) - 2, I['red'] if k == 8 else I['tick'])
    small(im, 'RPM', x - 5, y + 9, I['chrome2'])
    x, y, r = DIALS['speed']
    for k in (0, 4, 8):
        p = spot(140 + 260 * k / 10, r - 7)
        s = str(k * 15)
        small(im, s, round(x + p[0]) - 2 * len(s) + 1, round(y + p[1]) - 2, I['tick'])
    small(im, 'MPH', x - 5, y + 9, I['chrome2'])
    for name, a, b in (('fuel', 'E', 'F'), ('heat', 'C', 'H')):
        x, y, r = DIALS[name]
        small(im, a, x - 9, y + 3, I['red'] if name == 'fuel' else I['tick'])
        small(im, b, x + 7, y + 3, I['red'] if name == 'heat' else I['tick'])
    # warning lights
    arrow(d, 82, 22, 1, I['arrow_left'])
    arrow(d, 238, 22, -1, I['arrow_right'])
    d.rectangle((156, 61, 164, 65), fill=I['fault'])
    d.rectangle((70, 62, 80, 66), fill=I['low_fuel'])
    d.rectangle((240, 62, 250, 66), fill=I['hot'])
    return im


def wheel(im, turn):
    """The rim, and spokes turned by some degrees."""
    for r in range(65, 75):
        c = 'black' if r in (65, 74) else 'rim3' if r == 71 else 'rim2' if r in (70, 72) else 'rim'
        for a in range(0, 1440):
            x, y = spot(a / 4, r)
            x, y = round(CX + x), round(CY + y)
            if 0 <= y < H:
                im.putpixel((x, y), I[c])
    middle(im, turn)
    return im


def middle(im, turn):
    d = ImageDraw.Draw(im)
    for a in (180, 0, 90):
        a += turn
        n = spot(a + 90, 1)
        p, q = spot(a, 12), spot(a, 64)
        for w, c in ((8, 'black'), (7, 'chrome2'), (5, 'chrome')):
            d.polygon([(CX + p[0] + n[0] * w, CY + p[1] + n[1] * w), (CX + q[0] + n[0] * (w - 2), CY + q[1] + n[1] * (w - 2)),
                       (CX + q[0] - n[0] * (w - 2), CY + q[1] - n[1] * (w - 2)), (CX + p[0] - n[0] * w, CY + p[1] - n[1] * w)], fill=I[c])
        for r in (27, 38, 49):
            x, y = spot(a, r)
            d.ellipse((CX + x - 2, CY + y - 2, CX + x + 2, CY + y + 2), fill=I['black'])
    for r, c in ((20, 'black'), (19, 'rim2'), (17, 'rim'), (10, 'black'), (9, 'badge2'), (8, 'badge')):
        d.ellipse((CX - r, CY - r, CX + r, CY + r), fill=I[c])
    for x, y in ((-3, 0), (3, 0), (0, -3)):
        p = spot(turn, x)
        q = spot(turn + 90, y)
        x, y = CX + p[0] + q[0], CY + p[1] + q[1]
        d.ellipse((x - 2, y - 2, x + 2, y + 2), fill=I['badge2'])


# the part of the picture that changes when the wheel turns
BOX = (94, 66, 227, 104)


def columns(im, box):
    x0, y0, x1, y1 = box
    q = im.load()
    return bytes(q[x, y] for x in range(x0, x1) for y in range(y0, y1))


def build():
    out = []
    for turn in (0, -28, 28):
        out.append(wheel(panel(), turn))
    return out


if __name__ == '__main__':
    pictures = build()
    data = columns(pictures[0], (0, 0, W, H))
    for im in pictures:
        data += columns(im, BOX)
    with open(sys.argv[1] + '/dash.bin', 'wb') as f:
        f.write(data)
    print('dash', len(data))
    if len(sys.argv) > 2:
        pal = [0] * 768
        for n, c in COLOURS.items():
            pal[I[n] * 3:I[n] * 3 + 3] = rgb(c)
        s = Image.new('RGB', (W, 2 * H + 4))
        for k in (0, 2):
            pictures[k].putpalette(pal)
            s.paste(pictures[k].convert('RGB'), (0, (k // 2) * (H + 4)))
        s.resize((960, 6 * H + 12), 0).save(sys.argv[2])
