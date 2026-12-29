"""The picture behind the menus: the street at dusk, filling the screen, with our car.

usage: menu.py OUT_FOLDER [LOOK.png]      menu.bin: 320 columns of 256, then 256 colours"""
import sys

from PIL import Image

import colours as C
import look
import models
import space
from space import nine, rgb

# the same street, larger
for m in (space, look):
    m.VIEW, m.HORIZON, m.SCALE = 256, 96, space.SCALE * 1.75
look.row = lambda s: look.HORIZON + space.EYE * s
BOX = (24, 16, 296, 220)        # where the text is


def picture():
    left = [2, 3, 2, 1, 4, 2, 3, 2, 0, 2, 4, 3, 1, 2, 4, 1, 2]
    right = [2, 1, 2, 4, 3, 1, 2, 2, 0, 3, 1, 4, 2, 3, 1, 2, 2]
    im = look.street(C.DUSK, 2, 66.4, left, right, 20, 0)
    pal = C.palette(C.DUSK, 5, 9)
    names = []
    px = [[pal[im.getpixel((x, y))] for x in range(320)] for y in range(256)]
    body = models.palette('esprit')
    for model, colours, yaw, xc, s, x0, y0 in ((models.saloon(), models.palette('magenta'), 180, 10, 4.2, 214, 180), (models.esprit(), body, 0, -8, 6.6, 118, 268)):
        p, ax, ay = models.draw(model, yaw, xc, s)
        for y, r in enumerate(p):
            for x, c in enumerate(r):
                u, v = x0 + x - ax, y0 + y - ay
                if c != models.CLEAR and 0 <= u < 320 and 0 <= v < 256:
                    px[v][u] = colours[c]
    x1, y1, x2, y2 = BOX
    for y in range(256):
        for x in range(320):
            if x1 <= x < x2 and y1 <= y < y2:
                r, g, b = (int(v) for v in px[y][x])
                edge = x in (x1, x2 - 1) or y in (y1, y2 - 1)
                px[y][x] = '750' if edge else '%d%d%d' % (r // 4, g // 4, min(7, b // 3 + 1))
    table = {}
    for row in px:
        for c in row:
            table.setdefault(c, None)
    for n, c in enumerate(table):
        table[c] = n if n < 227 else n + 1
    assert len(table) < 256, len(table)
    data = bytes(table[px[y][x]] for x in range(320) for y in range(256))
    p = ['000'] * 256
    for c, n in table.items():
        p[n] = c
    p[227] = '707'
    return data, p


if __name__ == '__main__':
    data, p = picture()
    with open(sys.argv[1] + '/menu.bin', 'wb') as f:
        f.write(data + b''.join(nine(c) for c in p))
    print('menu', len(set(p)), 'colours')
    if len(sys.argv) > 2:
        im = Image.new('RGB', (320, 256))
        for x in range(320):
            for y in range(256):
                im.putpixel((x, y), rgb(p[data[x * 256 + y]]))
        im.resize((960, 768), 0).save(sys.argv[2])
