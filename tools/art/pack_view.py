"""The tables of the street for src/view.

usage: pack_view.py OUT_FOLDER

view.bin, in pages of 8K:
  0-2    the fronts that look at us, and those far away left and right: 12 tables of 48 pointers to lists of runs, then the lists. A list has
         the colour and the page of the table of rows for the upper edge of each run,
         from the ground up, and ends with a 0.
  3      distances and sizes (the offsets are in space.h)
  4-9    where each height is on the screen: 64 tables of 256 bytes for each road, one
         for a height, with a byte for each column: 256 less the row
  10-19  the ground: road 3, 2, 1 and the zebra crossings of 3 and 2, two pages each
  20-    for each road, the near fronts: near() and stems()
space.h: where things are."""
import math
import sys

import colours as C
import facades
from look import ground
from space import *

ROWS = VIEW - HORIZON
VIEW_PAGE = 64                          # where the program puts view.bin: PAGE_FRONTS in game.h


def word(v):
    return (int(v) & 0xFFFF).to_bytes(2, 'little')


def fronts(base, far):
    lists, tables, at = {}, bytearray(), 12 * 96
    data = bytearray()
    for st, make in enumerate(facades.STYLES):
        for top in facades.TOPS:
            for runs in facades.columns(make(top, far)):
                # from the ground up, for the program draws that way
                tops = [top] + [low for c, low in runs[:-1]]
                b = b''.join(bytes((base + c + 8 * st, 0x40 + up)) for (c, low), up in reversed(list(zip(runs, tops)))) + bytes(1)
                if b not in lists:
                    lists[b] = at + len(data)
                    data += b
                tables += word(0x2000 + lists[b])
    out = tables + data
    print('fronts', len(lists), 'lists', len(out), 'bytes')
    assert len(out) <= 8192
    return bytes(out) + bytes(8192 - len(out))


EXIT = 0                                # the byte of PUSHES where a stem ends: street.asm


def jump(n):
    """The byte in PUSHES where so many pixels start."""
    return 127 - n // 2 if n % 2 == 0 else 250 - n // 2


def stems():
    """The near fronts of the left and of the right side. A column is a stem, which does not depend on
    the height of the house, and a roof. For a stem the lengths of the runs are ready for each column
    of the screen, as jumps into the block of pushes.

    Stems with the same edges share their lengths. In a page of stems, for each: 160 pointers, then for
    each column of the screen how many runs it has and their jumps, up to the roof of the tallest house
    or the edge of the screen; and the colours of each stem that uses it, for the left and the right."""
    stem, edges, columns = {}, {}, []
    for st, make in enumerate(facades.STYLES):
        tall = facades.columns(make(74, 0))
        for top in facades.TOPS:
            for u, runs in enumerate(facades.columns(make(top, 0))):
                def ups(rs, t):
                    tops = [t] + [low for c, low in rs[:-1]]
                    return [(c + 8 * st, up) for (c, low), up in reversed(list(zip(rs, tops)))]
                a, b = ups(runs, top), ups(tall[u], 74)
                k = 0
                while k < len(a) and k < len(b) and a[k] == b[k]:
                    k += 1
                b = tuple(x for x in b if x[1] <= 60)
                k = min(k, len(b))
                if b not in stem:
                    e = tuple(up for c, up in b)
                    stem[b] = (len(stem), edges.setdefault(e, len(edges)))
                columns.append((stem[b][0], k, a[k - 1][1] if k else 0, a[k:]))
    print('stems', len(stem), 'edges', len(edges))
    roads, places = [], [[] for _ in stem]
    for road, lanes in enumerate(WIDTHS):
        first = int(.75 * (8 * lanes + 8)) - 1      # the columns nearer to the middle are far away
        ones = []
        for e, n in edges.items():
            lists, body = {}, bytearray()
            table = []
            for x in range(first, 160):
                s = (x + .5) / (8 * lanes + 8)
                y, b = min(VIEW, max(0, int(HORIZON + EYE * s + .5))), bytearray()
                for up in e:
                    if y == 0:
                        break
                    v = min(VIEW, max(0, int(HORIZON + (EYE - up) * s + .5)))
                    b.append(jump(y - v))
                    y = v
                b = bytes([len(b)]) + bytes(b) + bytes([EXIT])
                if b not in lists:
                    lists[b] = len(body)
                    body += b
                table.append(lists[b])
            heads = [(k, n2) for k, (n2, e2) in stem.items() if e2 == n]
            colours = b''.join(bytes(base + c for c, up in k) for k, n2 in heads for base in (C.LEFT, C.RIGHT))
            ones.append((2 * len(table) + len(body) + len(colours), table, body, colours, heads))
        # the largest first, each in the first page that has room
        pages = []
        for size, table, body, colours, heads in sorted(ones, key=lambda o: -o[0]):
            page = next((p for p in pages if len(p) + size <= 8192), None)
            if page is None:
                page = bytearray()
                pages.append(page)
            at = len(page)
            lists = at + 2 * len(table)
            page += b''.join(word(0x2000 + lists + t) for t in table) + body
            for k, n2 in heads:
                left = len(page)
                page += bytes(C.LEFT + c for c, up in k)
                right = len(page)
                page += bytes(C.RIGHT + c for c, up in k)
                # the pointers count from column 0
                places[n2].append((next(i for i, p in enumerate(pages) if p is page), at - 2 * first, left, right))
        roads.append(b''.join(bytes(p) + bytes(8192 - len(p)) for p in pages))
        print('road', road, len(pages), 'pages of stems')
    return columns, places, roads


def near(columns, places, road, first, right):
    """The page of the near fronts for a road and a side: 12 tables of 48 pointers to columns.
    A column: the page of its stem, the address of the pointers, that of the colours, runs in it, the page
    of the table of rows where the roof starts, then the runs of the roof as in a list."""
    seen, tables, data, at = {}, bytearray(), bytearray(), 12 * 96
    base = C.RIGHT if right else C.LEFT
    for kind, k, height, roof in columns:
        page, table, l, r = places[kind][road]
        b = bytes([first + page]) + word(0x2000 + table) + word(0x2000 + (r if right else l)) + bytes([k, 0x40 + height])
        b += b''.join(bytes((base + c, 0x40 + up)) for c, up in roof) + bytes(1)
        if b not in seen:
            seen[b] = at + len(data)
            data += b
        tables += word(0x2000 + seen[b])
    out = tables + data
    assert len(out) <= 8192
    return bytes(out) + bytes(8192 - len(out))


def numbers():
    """Page 1."""
    p = bytearray(8192)
    marks = {}

    def put(name, at, data):
        p[at:at + len(data)] = data
        marks[name] = at
        return at + len(data)
    at = 0
    for lanes in WIDTHS:                    # the distance at the middle of each column, in 256ths of a cell
        t = b''.join(word(round(distance((x + .5) / (8 * lanes + 8)) * 256)) for x in range(160))
        at = put('V_DISTANCE' if lanes == 3 else 'x', at, t)
    at = put('V_ROWS', at, b''.join(word(round(distance((y + .5) / EYE) * 256)) for y in range(ROWS)))
    at = put('V_BAND', at, bytes(C.ROAD + (0 if s > 1.6 else 1 if s > .8 else 2 if s > .4 else 3) for s in ((y + .5) / EYE for y in range(ROWS))))
    # how many columns from the middle a row of the ground has, for each road
    at = put('V_WIDE', at, b''.join(bytes(min(160, int((8 * lanes + 8) * (y + .5) / EYE + .5)) for y in range(ROWS)) for lanes in WIDTHS))
    # the road without the pavements
    at = put('V_ROAD', at, b''.join(bytes(min(160, int(8 * lanes * (y + .5) / EYE + .5)) for y in range(ROWS)) for lanes in WIDTHS))
    # pixels for a unit, 256ths, for each quarter of a cell from -8 on
    at = put('V_SCALE', at, b''.join(word(min(65535, round(scale(-8 + q / 4) * 256))) for q in range(280)))
    at = (at + 255) & ~255
    sky = bytes(C.SKY + min(11, y * 12 // HORIZON) for y in range(VIEW))
    at = put('V_SKY', at, sky)
    # the end of the street: 16 columns from the middle to the right, 136 rows
    ends = bytearray()
    for x in range(16):
        g = int(row(scale(FAR)) + .5)
        t = 34 + (x * 7 % 5)
        ends += bytes(sky[y] if y < t else C.TOWER if y < g else C.HAZE for y in range(VIEW))
    at = put('V_END', at, ends)
    # stripes of the zebra crossings are in the ground
    print('numbers', at)
    assert at <= 8192
    marks.pop('x')
    return bytes(p), marks


def rows():
    out = bytearray()
    for lanes in WIDTHS:
        for h in range(64):
            out += bytes(-min(VIEW, max(0, int(HORIZON + (EYE - h) * (x + .5) / (8 * lanes + 8) + .5))) & 255 for x in range(160)) + bytes(96)
    return bytes(out)


def grounds():
    out = bytearray()
    for lanes, kind in ((3, 0), (2, 0), (1, 0), (3, 3), (2, 3)):
        g = bytearray()
        for y in range(ROWS):
            g += bytes(ground(lanes, px, y, kind) or 0 for px in range(160))
        half = 51 * 160                     # 51 rows to a page
        out += g[:half] + bytes(8192 - half) + g[half:]
        out += bytes(-len(out) % 16384)
    return bytes(out)


if __name__ == '__main__':
    out = sys.argv[1]
    num, marks = numbers()
    columns, places, roads = stems()
    data = b''.join(fronts(b, f) for b, f in ((C.FACE, 0), (C.LEFT_FAR, 1), (C.RIGHT_FAR, 1))) + num + rows() + grounds()
    # then for each road the near fronts of the left side, of the right side, and the stems
    near_at = []
    for road in range(3):
        near_at.append(len(data) // 8192)
        first = VIEW_PAGE + near_at[-1] + 2
        data += near(columns, places, road, first, 0) + near(columns, places, road, first, 1) + roads[road]
    with open(out + '/view.bin', 'wb') as f:
        f.write(data)
    with open(out + '/space.h', 'w') as f:
        f.write('/* Written by tools/art/pack_view.py. */\n#ifndef SPACE_H\n#define SPACE_H\n\n')
        f.write('#define VIEW_ROWS %d\n#define HORIZON %d\n#define EYE %d\n#define FAR_CELLS %d\n#define VIEW_PAGES %d\n' % (VIEW, HORIZON, EYE, FAR, len(data) // 8192))
        f.write('#define NEAR_PAGES { %s }\n' % ', '.join(map(str, near_at)))
        for name, at in marks.items():
            f.write('#define %s 0x%04X\n' % (name, at))
        for name in 'TOWER DASH SLAB ROAD LINE LEFT RIGHT FACE LEFT_FAR RIGHT_FAR SIDE_ROAD SIDE_PAVE SIDE_KERB PANEL'.split():
            f.write('#define C_%s %d\n' % (name, getattr(C, name)))
        f.write('\n#endif\n')
