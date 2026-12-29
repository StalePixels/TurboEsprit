#!/usr/bin/env python3
"""Paints the loading screen over the original's lines.

usage: loading.py ORIGINAL.tzx OUT.png [LOOK.png]

The shapes come from the player's file: areas between its lines get a material
each, by a point inside them. This program has points and colours only."""
import sys

from PIL import Image, ImageDraw

SCREEN = 2015                       # where the screen is in the file
HULL = [(114, 89), (160, 90), (194, 92), (215, 98), (234, 105), (240, 119), (239, 127), (234, 134), (227, 147), (219, 147), (207, 142),
        (148, 149), (140, 159), (130, 159), (124, 154), (109, 155), (78, 157), (24, 143), (17, 132), (18, 123), (48, 111), (83, 104)]
# a point in an area, and what it is
AREAS = {
    'glass': [(120, 95), (140, 100), (156, 99), (176, 99), (198, 99), (150, 108), (112, 104)],
    'bonnet': [(60, 112), (90, 116), (40, 118), (75, 124), (100, 112), (130, 113), (110, 121)],
    'side': [(170, 113), (170, 130), (140, 118), (210, 113), (205, 124), (228, 115), (100, 135), (84, 137), (100, 146), (192, 128), (222, 107), (200, 107)],
    'front': [(40, 131), (30, 134), (60, 137), (50, 141)],
    'lamp': [(23, 130), (62, 139), (67, 139)],
    'light': [(130, 146), (218, 134)],
}
sky = '003 103 203 303 403 503 512 522 532 642 652 763'.split()
road = '211 211 222 222 222 111 111 111'.split()
RAMPS = {
    'glass': '013 024 135 246'.split(), 'bonnet': '776 774 772 760'.split(), 'side': '760 750 740 630'.split(),
    'front': '740 630 520 410'.split(), 'lamp': '777 776 666 555'.split(), 'light': '777 666 555 444'.split(),
    'line': '100 100 100 100'.split(), 'tyre': '000 111 111 222'.split(), 'shine': '357 467 467 577'.split(),
    'gold': '777 774 760 750 630'.split(), 'blue': '777 467 257 147 036'.split(), 'red': '700 600 500'.split(), 'white': '777 666 555'.split(),
}


def rgb(c):
    return tuple((int(v) * 255 + 3) // 7 for v in c)


class Picture:
    def __init__(self):
        self.im = Image.new('P', (256, 192))
        self.colours = {}

    def index(self, c):
        if c not in self.colours:
            n = len(self.colours)
            self.colours[c] = n if n < 227 else n + 1
        return self.colours[c]

    def put(self, x, y, c):
        self.im.putpixel((x, y), self.index(c))


def ramp(name, y, top, low):
    r = RAMPS[name]
    return r[min(len(r) - 1, max(0, (y - top) * len(r) // max(1, low - top)))]


def main(tape, out, look=None):
    s = open(tape, 'rb').read()[SCREEN:SCREEN + 6912]
    lit, ink = [[0] * 256 for _ in range(192)], [[0] * 256 for _ in range(192)]
    for y in range(192):
        for x in range(256):
            bit = s[(y & 192) << 5 | (y & 7) << 8 | (y & 56) << 2 | x >> 3] >> (7 - (x & 7)) & 1
            a = s[6144 + (y >> 3) * 32 + (x >> 3)]
            c = a & 7 if bit else a >> 3 & 7
            lit[y][x], ink[y][x] = 1 if c else 0, c
    mask = Image.new('1', (256, 192))
    ImageDraw.Draw(mask).polygon(HULL, fill=1)
    hull = mask.load()
    p = Picture()
    # behind the car: the evening, a town and the road
    town = [0] * 256
    for k, x in enumerate(range(0, 256, 9)):
        for u in range(x, min(256, x + 9)):
            town[u] = 101 - (k * 7 % 5) * 3 - (k * 5 % 3) * 2
    for y in range(192):
        for x in range(256):
            if y < 104:
                c = sky[min(11, y * 12 // 104)]
                if y >= town[x]:
                    c = '760' if (x * 5 + y * 3) % 23 == 0 and y < 102 and x % 9 not in (0, 8) else '102'
            else:
                c = road[min(7, (y - 104) * 8 // 88)]
                if y in (110, 111) or (y in (182, 183) and False):
                    c = '432'
            p.put(x, y, c)
    # the areas of the car
    area = {}
    for name, points in AREAS.items():
        for q in points:
            todo = [q] if lit[q[1]][q[0]] else []
            while todo:
                x, y = todo.pop()
                if (x, y) in area or not (0 <= x < 256 and 84 <= y < 162) or not lit[y][x]:
                    continue
                area[x, y] = name
                todo += [(x + 1, y), (x - 1, y), (x, y + 1), (x, y - 1)]
    for y in range(84, 166):
        for x in range(8, 246):
            around = sum(lit[y + v][x + u] for u, v in ((1, 0), (-1, 0), (0, 1), (0, -1)))
            mixed = around >= 3 if not lit[y][x] else around <= 1
            if not hull[x, y]:
                if y > 128 and (lit[y][x] or mixed) and x > 24:
                    p.put(x, y, '000')          # its shadow
                elif lit[y][x] and y < 128:
                    p.put(x, y, '760')
                continue
            if x < 118 and 90 < y < 107 and mixed and y > 90 + (112 - x) // 3:
                p.put(x, y, ramp('shine', y, 90, 108))      # the light on the windscreen, dots in the original
                continue
            if not lit[y][x]:
                p.put(x, y, '100')
                continue
            wheel = [((x - a) / (r * .52)) ** 2 + ((y - b) / r) ** 2 for a, b, r in ((132, 145, 9.5), (218, 133, 9))]
            if (x > 122 and x < 146 and y > 126 and wheel[0] > 1) or (x > 212 and x < 230 and y > 120 and wheel[1] > 1):
                p.put(x, y, '222' if (y < 134 if x < 146 else y < 124) else '111')      # rubber
                continue
            name = area.get((x, y))
            if name is None:
                if x > 120 and x < 146 and y > 126:
                    name = 'light'
                elif x > 212 and y > 120:
                    name = 'light'
                elif y < 108 and x < 125:
                    name = 'shine'
                elif x < 78 and y > 124:
                    name = 'lamp'
                else:
                    name = 'side'
            top, low = {'glass': (88, 112), 'bonnet': (104, 130), 'side': (106, 150), 'front': (128, 150), 'lamp': (126, 142), 'light': (126, 156), 'shine': (90, 108)}[name]
            p.put(x, y, ramp(name, y, top, low))
    # the letters
    for y in list(range(0, 52)) + list(range(182, 192)) + list(range(150, 180)):
        for x in range(256):
            if not lit[y][x] or (y >= 150 and y < 180 and x > 26):
                continue
            c = ink[y][x]
            name = {6: 'gold', 5: 'blue', 2: 'red', 7: 'gold' if y < 52 else 'white', 4: 'white', 1: 'blue', 3: 'red'}[c]
            p.put(x, y, ramp(name, y, 0, 50) if y < 52 else RAMPS[name][0])
    for y in range(0, 190):                     # a dark edge to the right and below
        for x in range(1, 256):
            if (y < 52 or y >= 183) and not lit[y][x] and y and (lit[y][x - 1] or lit[y - 1][x]):
                p.put(x, y, '001')
    pal = [0] * 768
    for c, n in p.colours.items():
        pal[3 * n:3 * n + 3] = rgb(c)
    pal[681:684] = (255, 0, 255)
    p.im.putpalette(pal)
    p.im.save(out)
    if look:
        p.im.convert('RGB').resize((1024, 768), 0).save(look)


main(*sys.argv[1:])
