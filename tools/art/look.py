"""Pictures of the street on this computer.

usage: look.py OUT.png              the cities, and some roads
       look.py --themes FOLDER      theme-NUMBER-NAME.png for each theme, with the four cities and cars"""
import math
import sys

from PIL import Image

import colours as C
import facades
import models
import themes
from space import *

COLUMNS = {}
for st, make in enumerate(facades.STYLES):
    for h, top in enumerate(facades.TOPS):
        for far in (0, 1):
            f = make(top, far)
            COLUMNS[st, h, far] = (top, facades.columns(f))


def ground(lanes, px, y, kind):
    """The colour of a ground pixel, px from the middle, y rows under the horizon. kind: 0 street, 1 junction, 2 stop line, 3 zebra."""
    s = (y + .5) / EYE
    d = distance(s)
    x = abs(px + .5) / s
    road = 8 * lanes
    band = 0 if s > 1.6 else 1 if s > .8 else 2 if s > .4 else 3
    if x >= road + 8:
        return None
    if kind == 1:
        return C.ROAD + band
    step = int(d * 2) & 15
    if x >= road:
        if x < road + max(.7, 1 / s):
            return C.KERB
        return C.SLAB + (int(d * 4) & 15)
    if kind == 3:
        return C.ZEBRA if int(x / 2.6) % 2 == 0 else C.ROAD + band
    if kind == 2:
        return C.LINE if px < 0 else C.ROAD + band
    if x > road - 1.4 and x < road - 1.4 + max(.45, .8 / s):
        return C.YELLOW
    half = max(.3, .5 / s)
    if x < half:
        return C.LINE
    for lane in range(8, road, 8):
        if abs(x - lane) < half:
            return C.DASH + step
    return C.ROAD + band


def street(city, lanes, along, left, right, cross, exits, stop=True, zebra=0):
    """left, right: heights of the 17 pieces. along: how far the block has gone by."""
    im = Image.new('P', (W, VIEW))
    q = im.load()
    pal = C.palette(city, int(along * 2) & 15, int(along * 4) & 15)
    im.putpalette([v for c in pal for v in rgb(c)])
    lens = [12] * 7 + [16, cross] + [12] * 7 + [16]
    edge = 8 * lanes + 8
    z1, z2 = 100 - along, 100 + cross - along
    end = z2 if exits & 2 else FAR
    # the ground
    for y in range(VIEW - HORIZON):
        d = distance((y + .5) / EYE)
        kind = 0
        if z1 <= d < z2:
            kind = 1
        elif stop and z1 - 1.2 <= d < z1 - .3:
            kind = 2
        elif zebra and z1 - 6 <= d < z1 - 3:
            kind = 3
        for px in range(-160, 160):
            c = ground(lanes, px, y, kind)
            if c is not None:
                q[160 + px, HORIZON + y] = c
    for px in range(160):
        s = (px + .5) / edge
        d = distance(s)
        for side in (0, 1):
            x = 159 - px if side == 0 else 160 + px
            closed = not exits & (4 if side == 0 else 1) == 0
            hts = left if side == 0 else right
            lit = C.LEFT if side == 0 else C.RIGHT
            if d >= end:                                   # the end of the street
                if exits & 2:
                    column(q, x, scale(z2), 2, 2, int((px / scale(z2)) / 1.4) % 48, C.FACE, 0)
                    continue
                g = int(row(scale(FAR)))
                for y in range(VIEW):
                    if y < g:
                        q[x, y] = C.SKY + min(11, y * 12 // HORIZON) if y < 34 + (px * 7 % 5) else C.TOWER
                continue
            at, k = along + d, 0
            pos = 0
            while k < 16 and at >= pos + lens[k]:
                pos += lens[k]
                k += 1
            if k == 8 and not closed:                       # across the side street
                s2 = scale(z2)
                u = int((px / s2 - edge) / 1.4)
                column(q, x, s2, hts[9] - 1, (hts[9] + side) % 3, u % 48, C.FACE, 0, side_road=row(s))
                continue
            u = int((at - pos) * 48 / lens[k])
            far = s < .45
            st = (hts[k] * 5 + k) % 3
            column(q, x, s, hts[k] - 1, st, min(47, u), lit + 72 if far else lit, far)
    return im


def column(q, x, s, h, st, u, base, far, side_road=0):
    top, cols = COLUMNS[st, h, 1 if far else 0]
    def yy(v):
        return min(VIEW, max(0, int(HORIZON + (EYE - v) * s + .5)))
    y = 0
    for y in range(yy(top)):
        q[x, y] = C.SKY + min(11, y * 12 // HORIZON)
    y = yy(top)
    for c, low in cols[u]:
        y2 = yy(low)
        for v in range(y, y2):
            q[x, v] = base + st * 8 + c
        y = y2
    if side_road:
        k = min(VIEW, int(HORIZON + (EYE + 6 / 1) * s))
        for v in range(y, min(VIEW, int(side_road + .5))):
            q[x, v] = C.SIDE_PAVE if v < k - 1 else C.SIDE_KERB if v == k - 1 else C.SIDE_ROAD


def with_cars(im, cars):
    """The street as RGB, with cars: a model, its paint, the degrees, units from the middle and cells away, far ones first."""
    im = im.convert('RGB')
    for model, paint, yaw, xc, d in cars:
        s = scale(d)
        p, ax, ay = models.draw(model, yaw, xc, s)
        pal = models.palette(paint)
        for y, r in enumerate(p):
            for x, c in enumerate(r):
                u, v = round(160 + xc * s) + x - ax, round(row(s)) + y - ay
                if c != models.CLEAR and 0 <= u < W and 0 <= v < VIEW:
                    im.putpixel((u, v), rgb(pal[c]))
    return im


def themes_look(folder):
    saloon, van, esprit = models.saloon(), models.van(), models.esprit()
    shots = ((3, 60, 20, [(saloon, 'silver', 0, -20, 20), (van, 'white', 180, 12, 17), (saloon, 'red', 180, 20, 10), (saloon, 'black', 0, -12, 9), (esprit, 'esprit', 0, -4, 3)]),
             (2, 84, 20, [(saloon, 'cream', 0, -12, 20), (saloon, 'magenta', 180, 4, 15), (van, 'orange', 180, 12, 9), (saloon, 'green', 0, -12, 8), (esprit, 'esprit', 0, -4, 3)]),
             (1, 74, 12, [(saloon, 'white', 0, -4, 18), (saloon, 'brown', 180, 4, 9), (esprit, 'esprit', 0, -4, 3)]),
             (3, 92, 28, [(saloon, 'silver', 0, -12, 20), (saloon, 'black', 180, 4, 15), (van, 'blue', 180, 20, 11), (saloon, 'red', 0, -12, 9), (esprit, 'esprit', 0, -4, 3)]))
    for t, (name, _, _) in enumerate(themes.THEMES):
        out = Image.new('RGB', (2 * W + 8, 2 * VIEW + 8))
        for n, (city, (lanes, along, cross, cars)) in enumerate(zip(themes.cities(t), shots)):
            im = with_cars(street(city, lanes, along + .3, L, R, cross, 0), cars)
            out.paste(im, ((n % 2) * (W + 8), (n // 2) * (VIEW + 8)))
        file = '%s/theme-%d-%s.png' % (folder, t, name.lower().replace(' ', '-'))
        out.resize((out.width * 2, out.height * 2), 0).save(file)
        print(file)


L = [2, 2, 3, 1, 4, 2, 3, 2, 0, 2, 4, 3, 1, 2, 4, 1, 2]
R = [2, 1, 2, 4, 3, 1, 2, 2, 0, 3, 1, 4, 2, 3, 1, 2, 2]

if __name__ == '__main__' and sys.argv[1] == '--themes':
    themes_look(sys.argv[2])
elif __name__ == '__main__':
    out = Image.new('RGB', (2 * W + 8, 3 * (VIEW + 6)), (60, 0, 60))
    shots = [(C.DAY, 3, 60, 20, 0), (C.DUSK, 2, 84, 20, 0), (C.RAIN, 1, 74, 12, 0), (C.NIGHT, 3, 92, 28, 0), (C.DAY, 2, 80, 20, 2), (C.DAY, 1, 30, 20, 0)]
    for n, (c, l, a, cr, ex) in enumerate(shots):
        out.paste(street(c, l, a + .3, L, R, cr, ex, zebra=n == 4).convert('RGB'), ((n % 2) * (W + 8), (n // 2) * (VIEW + 6)))
    out.resize((out.width * 2, out.height * 2), 0).save(sys.argv[1])
