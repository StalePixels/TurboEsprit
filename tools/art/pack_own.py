#!/usr/bin/env python3
"""Joins all that the game brings itself into one file, in whole pages of 8K.

usage: pack_own.py FOLDER OUT.bin OUT.h OUT.inc

The file goes behind the program in the NEX. OUT.h has the page of each part in
the file."""
import sys

sys.path.insert(0, __file__.rsplit('/', 1)[0])
import colours as C
import dash
import models
import themes
import things
from space import nine

folder, out, header, out_inc = sys.argv[1:]


MAP = '142 031 764 545 700 770 700 037 153 000'.split()     # map.c has the names


def small():
    """Colours and letters: 4 x 512 for the cities, 512 for sprites, 512 for text, 768 letters."""
    b = bytearray()
    for city in C.CITIES:
        p = C.palette(city)
        for n, c in dash.COLOURS.items():
            p[dash.I[n]] = c
        p[228:238] = MAP
        b += b''.join(nine(c) for c in p)
    s = [models.palette(x) for x in ('esprit', 'magenta', 'red', 'blue', 'white', 'silver', 'green', 'cream', 'brown', 'black', 'orange')]
    s += [things.FURNITURE] + list(things.PEOPLE) + [things.FIRE]
    b += b''.join(nine(c) for p in s for c in p)
    text = ['000'] * 256
    pairs = ('777', '750', '270', '700', '257', '444', '000', '776')
    for k, c in enumerate(pairs):
        text[2 * k], text[2 * k + 1] = None, c
    text[16], text[17] = '000', '760'       # on black
    b += b''.join(b'\xe3\x01' if c is None else nine(c) for c in text)
    for city in C.CITIES:
        p = C.palette(city)
        b += nine(city['line']) + nine(city['road'][1]) + nine(city['pave2']) + nine(city['pave'])
    assert len(b) == 6 * 512 + 32
    b += open(folder + '/font.bin', 'rb').read()
    return bytes(b)


NAME = 20                                                   # bytes of a name, with zeros after it


def theme_page():
    """For each theme and city the towers and the fronts, 2 bytes a colour; then the names, and the address of each with
    the page at 0x4000; then the swatches, 2 bytes a colour."""
    b = bytearray()
    for t in range(len(themes.THEMES)):
        for city in themes.cities(t):
            p = C.palette(city)
            b += b''.join(nine(c) for c in p[C.TOWER:C.TOWER2 + 1] + p[C.FRONTS:C.PANEL])
    at = {'THEMES': len(themes.THEMES), 'THEME_CITY': len(b) // (4 * len(themes.THEMES)), 'THEME_NAMES': len(b), 'THEME_NAME': NAME}
    for name, _, _ in themes.THEMES:
        assert len(name) < NAME
        b += name.encode().ljust(NAME, b'\0')
    at['THEME_LIST'] = len(b)
    for t in range(len(themes.THEMES)):
        b += (0x4000 + at['THEME_NAMES'] + t * NAME).to_bytes(2, 'little')
    at['THEME_SWATCHES'], at['THEME_SWATCH'] = len(b), len(themes.swatches(0))
    for t in range(len(themes.THEMES)):
        s = [nine(c) for c in themes.swatches(t)]
        assert all(c[0] != 0xE3 for c in s)  # transparent
        b += b''.join(s)
    assert len(b) <= 8192
    return bytes(b), at


theme_data, theme_at = theme_page()
parts = [('VIEW', open(folder + '/view.bin', 'rb').read()), ('PICS', open(folder + '/pics.bin', 'rb').read()),
         ('TILES', open(folder + '/tiles.bin', 'rb').read()), ('DASH', open(folder + '/dash.bin', 'rb').read()), ('SMALL', small()), ('THEMES', theme_data), ('MENU', open(folder + '/menu.bin', 'rb').read())]
at = 0
with open(out, 'wb') as f, open(header, 'w') as h:
    h.write('/* Written by tools/art/pack_own.py. Pages of the data behind the program. */\n#ifndef OWN_H\n#define OWN_H\n\n')
    for name, data in parts:
        data += bytes(-len(data) % 8192)
        f.write(data)
        h.write('#define OWN_%s %d\n#define OWN_%s_PAGES %d\n' % (name, at, name, len(data) // 8192))
        at += len(data) // 8192
    h.write('#define OWN_PAGES %d\n\n' % at)
    size = dict((n, (len(d) + 8191) // 8192) for n, d in parts)
    view = 64                           # where the parts are in RAM. pack_view.py has this number too
    pics = view + size['VIEW']
    slots = pics + size['PICS']
    tiles = slots + 1
    themes_page = tiles + size['TILES']
    end = themes_page + 1
    h.write('/* The pages in RAM. */\n#define PAGE_FRONTS %d\n#define PAGE_PICS %d\n#define PAGE_SLOTS %d\n#define PAGE_TILES %d\n#define PAGE_THEMES %d\n#define PAGE_FREE %d\n\n' % (view, pics, slots, tiles, themes_page, end))
    h.write('/* The colour themes, in PAGE_THEMES: how many, the bytes of one city of one theme, where the names are and the\n'
            ' * bytes of one, a list of their addresses with the page at 0x4000, and where the swatches are and the colours\n'
            ' * of one: two walls, trim and glass, 2 bytes each. */\n')
    h.write(''.join('#define %s %d\n' % i for i in theme_at.items()) + '\n#endif\n')
    assert end + 2 <= 210               # two pages of text, then the third picture
with open(out_inc, 'w') as f:
    f.write('; Written by tools/art/pack_own.py.\ndefc PAGE_SLOTS = %d\ndefc PAGE_TILES = %d\n' % (slots, tiles))
print('own data', at, 'pages')
