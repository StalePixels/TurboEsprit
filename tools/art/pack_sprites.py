"""Cuts all things of the street into sprite tiles of 16x16 with 16 colours.

usage: pack_sprites.py OUT_FOLDER [SHEET.png]

tiles.bin: 128 bytes a tile. pics.bin: a table of offsets, then for each picture
the number of its tiles and 4 bytes for each: x, y from the middle of the thing
on the ground, the number of the tile. src/view/sprites.h: the first picture of
each kind."""
import math
import os
import sys

import models
import things
from space import scale

CLEAR = 3
NEAR = 2                        # the distance of the largest size
STEP = 2.05                     # cells from one size to the next
SIZES = 27
SIZE = [scale(NEAR + STEP * n) for n in range(SIZES)]

tiles, table, pics, names = {}, [], [], []


def tile(im, x0, y0):
    out = bytearray()
    for y in range(y0, y0 + 16):
        row = [im[y][x] if 0 <= y < len(im) and 0 <= x < len(im[0]) else CLEAR for x in range(x0, x0 + 16)]
        out += bytes(row[i] << 4 | row[i + 1] for i in range(0, 16, 2))
    return bytes(out)


EMPTY = bytes([CLEAR << 4 | CLEAR]) * 128


def add(im, ax, ay):
    """The cut with the fewest tiles."""
    w, h = len(im[0]), len(im)
    best = None
    for oy in {0, -((16 - h % 16) % 16) // 2, -((16 - h % 16) % 16)}:
        for ox in {0, -((16 - w % 16) % 16) // 2, -((16 - w % 16) % 16)}:
            cut = []
            for y in range(oy, h, 16):
                for x in range(ox, w, 16):
                    t = tile(im, x, y)
                    if t != EMPTY:
                        cut.append((x - ax, y - ay, t))
            if best is None or len(cut) < len(best):
                best = cut
    pics.append([(x, y, tiles.setdefault(t, len(tiles))) for x, y, t in best])


def group(name, note=''):
    names.append((name, len(pics), note))


# yaw and place of each view of a car: the others are these in a mirror
VIEWS = [(0, 0), (0, 4), (0, 12), (0, 20), (180, 0), (180, 4), (180, 12), (180, 20)] + \
        [(yaw, xc) for yaw in (30, 60, 90, 120, 150) for xc in (-10, 10)]


def cars():
    for name, model in (('SALOON', models.in_lane(models.saloon())), ('VAN', models.in_lane(models.van())), ('SPORTS', models.in_lane(models.esprit()))):
        group(name, '%d views of %d sizes' % (len(VIEWS), SIZES))
        for yaw, xc in VIEWS:
            for s in SIZE:
                add(*models.draw(model, yaw, xc, s))


def street():
    for name, pictures in (('LAMP', [lambda s: things.lamp(s)]),
                           ('LIGHTS', [lambda s, k=k: things.lights(s, k) for k in range(4)]),
                           ('BEACON', [lambda s, k=k: things.beacon(s, k) for k in (0, 1)]),
                           ('SIGN', [things.sign]), ('HOLE', [lambda s: things.hole(s, 0), lambda s: things.hole(s, 1)]),
                           ('CONE', [things.cone]), ('PUMP', [things.pump]),
                           ('PERSON', [lambda s, w=w, f=f: things.person(s, w, f) for w in range(3) for f in (0, 1)]),
                           ('FIRE', [lambda s, n=n: things.fire(s, n) for n in range(4)]),
                           ('SPARK', [things.spark])):
        group(name, '%d of %d sizes' % (len(pictures), SIZES))
        for p in pictures:
            for s in SIZE:
                add(*p(s))


if __name__ == '__main__':
    out = sys.argv[1]
    os.makedirs(out, exist_ok=True)
    cars()
    n = len(tiles)
    street()
    # 3 bytes for where a picture is: its page from the first one, and its place in the page
    data = bytearray()
    where = bytearray()
    first = (3 * len(pics) + 8191) // 8192
    assert first == 1                   # things.c counts on it
    for p in pics:
        size = 1 + 4 * len(p)
        if len(data) % 8192 + size > 8192:
            data += bytes(-len(data) % 8192)
        at = len(data)
        where += bytes((at & 255, at >> 8 & 31, first + (at >> 13)))
        data.append(len(p))
        for x, y, t in p:
            data += bytes((x & 255, y & 255, t & 255, t >> 8))
    where += bytes(-len(where) % 8192)
    print(len(pics), 'pictures', len(tiles), 'tiles', len(tiles) * 128, 'bytes, cars', n * 128, 'table', len(where) + len(data), 'most tiles', max(map(len, pics)))
    with open(out + '/tiles.bin', 'wb') as f:
        f.write(b''.join(tiles))
    with open(out + '/pics.bin', 'wb') as f:
        f.write(where + data)
    with open(out + '/sprites.h', 'w') as f:
        f.write('/* Written by tools/art/pack_sprites.py. */\n#ifndef SPRITES_H\n#define SPRITES_H\n\n')
        f.write('#define SIZES %d\n#define SIZE_STEP %d              /* 256ths of a cell */\n#define SIZE_NEAR %d\n' % (SIZES, round(STEP * 256), NEAR))
        f.write('#define TILE_PAGES %d\n#define PIC_PAGES %d\n' % ((len(tiles) + 63) // 64, (len(where) + len(data) + 8191) // 8192))
        for name, at, note in names:
            f.write('#define PIC_%s %d%s/* %s */\n' % (name, at, ' ' * max(1, 18 - len(name)), note))
        f.write('\n#endif\n')
    if len(sys.argv) > 2:
        from PIL import Image
        from space import rgb
        im = Image.new('RGB', (760, 420), (90, 90, 95))
        x = y = 4
        high = 0
        for f, pal in ([(things.lamp, things.FURNITURE)] + [(lambda s, k=k: things.lights(s, k), things.FURNITURE) for k in range(4)] +
                       [(lambda s, k=k: things.beacon(s, k), things.FURNITURE) for k in (0, 1)] + [(things.sign, things.FURNITURE)] +
                       [(lambda s, k=k: things.hole(s, k), things.FURNITURE) for k in (0, 1)] + [(things.cone, things.FURNITURE), (things.pump, things.FURNITURE)] +
                       [(lambda s, w=w, k=k: things.person(s, w, k), things.PEOPLE[(w + k) % 3]) for w in range(4) for k in (0, 1)] +
                       [(lambda s, n=n: things.fire(s, n), things.FIRE) for n in range(4)]):
            for s in (3.4, 1.8, .9):
                p, ax, ay = f(s)
                if x + 2 * ax > 750:
                    x, y, high = 4, y + high + 4, 0
                for v, r in enumerate(p):
                    for u, c in enumerate(r):
                        if c != CLEAR:
                            im.putpixel((x + u, y + v), rgb(pal[c]))
                x += len(p[0]) + 4
                high = max(high, len(p))
        im.resize((1520, 840), 0).save(sys.argv[2])
