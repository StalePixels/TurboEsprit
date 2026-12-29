#!/usr/bin/env python3
"""Writes tools/map/map.json: every item of the original, with its place in the file. docs/map.md explains them."""
import json
import os

from orig import FILE, GAME, TOP
from shapes import every, SIZES, TABLE, ROWS

CITIES = ('wellington', 'gamesborough', 'romford', 'minster')
THINGS = ('lamp', 'lamp-over-road', 'beacon', 'lights', 'pick', 'hole', 'barrier', 'pump',
          'walker-away', 'walker-away2', 'walker-to-us', 'walker-to-us2', 'walker-left', 'walker-left2', 'walker-right', 'walker-right2',
          'van-back', 'car17', 'van-front', 'car-end', 'car20', 'car21', 'car22', 'car23', 'car24', 'car25', 'car26', 'car27',
          'our-car', 'our-car29', 'our-car30', 'our-car31', 'our-car32', 'our-car33', 'our-car34', 'our-car35',
          'blast1', 'blast2', 'blast3', 'blast4')

TABLES = [      # address, count, bytes of one, name, what
    (0x5B00, 256, 1, 'draw/mirror', 'each byte with its bits the other way round'),
    (0x7514, 4, 4, 'play/skills', 'for each skill: the speed of the gang, of the hit car, haste, armour'),
    (0x7539, 3, 12, 'road/layouts', 'for a road of 3, 2 and 1 lanes each way: the outer lanes, seven bytes of the original\'s drawing, lanes, two trims'),
    (0x755D, 3, 8, 'road/widths', 'the cross street of each kind: cells, lanes, the rest is for the drawing'),
    (0x7575, 64, 1, 'traffic/lanes', 'the flag, speed and lane of a car that comes in, by the road and the dice'),
    (0x7702, 28, 12, 'play/first', 'the things at the start of a race: walkers, our car, the others'),
    (0x785E, 3, 10, 'gang/first', 'the three cars of the gang at the start'),
    (0x787C, 35, 2, 'road/buildings', 'the houses on both sides of a block: height and width'),
    (0x78C2, 58, 12, 'draw/distances', 'for each cell in view, from the far end: row, sizes, 32 units in pixels at +6, places of the lanes'),
    (0x9282, 339, 1, 'road/now', 'the city of the race: a copy of one of the four'),
    (0x8F10, 19, 1, 'road/phases', 'where the lights are in their round, then its steps: who stops, for how long'),
    (0x9854, 128, 1, 'road/shape-of', 'the shape of a junction by its closed ways and the kinds of its roads'),
    (0x98D4, 32, 1, 'road/shapes', 'who gives way, and the lights, for each shape'),
    (0xB3A3, 16, 1, 'traffic/allow', 'how often a car may come in, by the kind of road'),
    (0xC581, 40, 8, 'things/table', 'for each picture: its first size, then the lengths to the next six'),
    (0xE6B0, 16, 1, 'tunes/lengths', 'frames of a note'),
    (0xE6C0, 12, 2, 'tunes/pitches', 'the half period of the lowest octave'),
    (0xE94D, 24, 1, 'car/arcs', 'the steps of a turn'),
    (0xEAB5, 45, 1, 'car/gears', 'the gear box: for each gear how the speed grows, how the revs grow, the limits'),
    (0xF30D, 12, 1, 'car/turns', 'where a turn begins, by the lane'),
    (0xF471, 32, 1, 'car/paces', 'cells of a pass, by the speed: one half for each of two passes'),
    (0xF757, 16, 10, 'pages/first-tables', 'the names and points in the two tables at the start'),
    (0xFA13, 4, 2, 'tunes/starts', 'the two tunes of two voices: the second voice, then the first'),
    (0xFDBB, 4, 4, 'road/cities', 'for each city: its map, and its name'),
    (0xAA2F, 35, 8, 'panel/patterns', 'patterns of 8x8 pixels, of which the dashboard and the map are made'),
    (0xA3D6, 18, 4, 'panel/needle', 'the needles of revs and speed'),
    (0xA47B, 6, 2, 'panel/small-needle', 'the needles of fuel and heat'),
]
PAGES = [       # the pages of text, for the routine at 0xA4C9
    (0x73DA, 'practice'), (0x73EB, 'skill'), (0xF876, 'table'), (0xF8D5, 'table-end'), (0xF8F8, 'any-key'), (0xFA21, 'menu'), (0xFB26, 'four'),
    (0xFB7A, 'error'), (0xFBE6, 'keys'), (0xFD1D, 'cities'),
]
MESSAGES = [    # on the line of messages: x, how many letters, the letters
    (0x74AB, 'game-over'), (0x9400, 'fault'), (0x9429, 'overheat'), (0x9441, 'seized'), (0x947C, 'low-fuel'), (0x948D, 'no-fuel'), (0x94B5, 'repaired'),
    (0xBA48, 'submits'), (0xBACA, 'map-name'), (0xBB00, 'view'), (0xBB0B, 'exit'), (0xDEBF, 'seen'), (0xDF60, 'hiding'), (0xDF81, 'escaped'),
    (0xDFAD, 'drugs'), (0xE011, 'running'), (0xB22D, 'closing'), (0xF713, 'bang'), (0xF725, 'lotus'),
]
PICTURES = [    # drawn by commands, for the routine at 0xA4D6
    (0xA0BF, 0xA36F, 'panel/parts', 'the parts of the dashboard, drawn by commands: a table of places, then the parts'),
    (0x9E21, 0x9F77, 'panel/dashboard', 'the dashboard, drawn by commands from those parts'),
    (0x9F89, 0x9FBC, 'panel/letters', 'the letters on it'),
]
# What is between the items, in order. A range ends where the next one starts.
CODE = [
    (0x6DB7, 'rest', 'two pages of text about copies of the tape, which the game shows first'),
    (0x71CC, 'work', 'work space of the drawing, and code of the start in it that runs once'),
    (0x7300, 'code', 'a pass; the start of a race; the start and the end of a life'),
    (0x74DF, 'code', 'is the gang beaten'),
    (0x74F5, 'work', 'variables'), (0x7524, 'work', 'the keys: a row and a bit of each'),
    (0x75B5, 'work', 'variables of the game, from 0x75E1 on by IX'), (0x7612, 'work', 'not used: numbers of an older table of distances'),
    (0x787B, 'work', 'variables'), (0x7B7A, 'work', 'not used'),
    (0x7BBA, 'code', 'the road moves on; a new block'), (0x7D15, 'work', 'variables'), (0x7D1B, 'code', 'draws the walls, roofs and pavements'),
    (0x81D5, 'work', 'a pattern'), (0x81D7, 'code', 'draws the walls, the junction and the lines of the road'),
    (0x862C, 'code', 'copies the picture to the screen'), (0x8757, 'work', 'the lines of the screen'), (0x876F, 'code', 'colours'),
    (0x87F5, 'work', 'variables and edge masks'), (0x881F, 'code', 'draws the things, from the far end'), (0x891C, 'work', 'steps of that search'),
    (0x893C, 'code', 'draws a thing: its size, edges, brake lights, cut'), (0x8D2D, 'work', 'work space'), (0x8D35, 'code', 'the same'),
    (0x8EBF, 'code', 'noises'), (0x8EE2, 'code', 'the traffic lights'), (0x8F23, 'code', 'the walkers'),
    (0x93D5, 'code', 'fuel and heat'), (0x9494, 'work', 'variables'), (0x9498, 'code', 'at the garage'), (0x94F3, 'code', 'what the map says of a junction'),
    (0x9560, 'work', 'the seed of the city'), (0x9564, 'code', 'makes a block'), (0x98F4, 'code', 'two keys'),
    (0x9907, 'code', 'puts a block and its things on the board'), (0x9BD6, 'code', 'the same, in a table of routines'),
    (0x9DB0, 'code', 'turns the board by a quarter'), (0x9E18, 'work', 'variables'), (0x9E1E, 'code', 'draws the dashboard'),
    (0x9F77, 'code', 'colours of the dashboard'), (0x9FBC, 'code', 'arrows and wheel, with their commands'), (0xA093, 'work', 'where the wheel is'), (0xA094, 'code', 'the wheel'),
    (0xA36F, 'code', 'the needles'), (0xA487, 'code', 'the arrows of the dashboard'), (0xA4C2, 'work', 'variables'),
    (0xA4C9, 'code', 'pages of text and pictures by commands'), (0xA911, 'code', 'numbers, words, sounds'),
    (0xA98F, 'words', 'the words of all texts: the last letter of each has its top bit set'), (0xAB47, 'code', 'the other cars'),
    (0xB3B3, 'code', 'puts things on the board and takes them off'), (0xBA5F, 'code', 'messages'),
    (0xBED7, 'rest', 'no code uses it'), (0xBFA4, 'rest', 'no code uses it'), (0xD392, 'rest', 'edges of rows that no code uses'), (0xD424, 'rest', 'edges of rows that no code uses'),
    (0xDA7F, 'work', 'a variable'), (0xDA80, 'code', 'the gang'), (0xE0AA, 'code', 'the key of the map, and the map'),
    (0xE441, 'code', 'plays a tune'), (0xE6A7, 'code', 'is a key down'), (0xE82B, 'code', 'our car: turns'), (0xE965, 'work', 'speed, revs and gear'),
    (0xE96A, 'code', 'our car: pedals and gears'), (0xEAE2, 'code', 'our car: steering, way, bumps, turns, the gun'),
    (0xF757, 'work', 'variables'), (0xF7F7, 'code', 'the tables, names, the menu'), (0xFA13, 'code', 'the menu, the keys, tables from tape and to tape'), (0xFDCB, 'names', 'the names of the maps'),
    (0xFE0B, 'work', 'not used'),
]
LOADER = [
    (10, 30, 'note of the program that made the file'), (45, 19, 'header: BASIC'), (69, 357, 'the BASIC loader'), (431, 19, 'header: fl'),
    (455, 1502, 'the fast loader, which the game covers'), (1976, 19, 'header: te1'), (9203, 19, 'header: te2'), (46553, 19, 'header: te3'),
]


def page_end(a, end_of=None):
    """Follows a page of text to its end."""
    if GAME[a] == 0x8F:
        a += 2
    while 0 < GAME[a] < 0x80:
        n, a = GAME[a], a + 1
        while n:
            c = GAME[a]
            a += 3 if c == 0xFF else 2 if c == 0xFE else 1
            n -= c < 0xFE
    return a + (GAME[a] == 0)


def tune(a, seen, todo):
    """The bytes of a voice from a on, to a jump back or its end."""
    while a not in seen:
        c, n = GAME[a], 1
        if c < 0x80:
            n = 2
        elif c in (0x81, 0x82, 0x83, 0x84):
            n = 2
        elif c in (0x85, 0x86, 0x89):
            n = 4 if c == 0x89 else 3
            todo.append(GAME.word(a + 1))
        elif c not in (0x80, 0x87, 0x88):
            raise ValueError('a tune has 0x%02X at 0x%04X' % (c, a))
        if c < 0x80:
            n = 1 + c
        seen.update(range(a, a + n))
        a += n
        if c in (0x80, 0x85, 0x87):
            break


def tunes():
    seen, todo = set(), [GAME.word(0xFA13 + 2 * n) for n in range(4)] + [0xE82B]
    while todo:
        tune(todo.pop(), seen, todo)
    return seen


def build():
    items, used = [], [None] * 65536

    def add(name, kind, a, n, **more):
        items.append(dict(id=name, kind=kind, address='0x%04X' % a, length=n, pieces=[{'file': 1, 'offset': o, 'length': k} for o, k in GAME.pieces(a, n)], **more))
        for b in range(a, a + n):
            if used[b]:
                raise ValueError('0x%04X is in %s and in %s' % (b, used[b], name))
            used[b] = name

    add('screen/loading', 'screen', 0x4000, 6912, width_bytes=32, height=192)
    for n, city in enumerate(CITIES):
        add('road/' + city, 'table', 0x686B + n * 339, 339, count=339, size=1, note='256 bytes with the roads of the junctions, two bits each way; the kinds of the streets, 32 and 32; the edges; the ways out')
    for a, count, size, name, what in TABLES:
        add(name, 'table', a, count * size, count=count, size=size, note=what)
    for a, name in PAGES:
        add('text/' + name, 'page', a, page_end(a) - a)
    for a, name in MESSAGES:
        add('text/' + name, 'message', a, 2 + GAME[a + 1])
    for a, end, name, what in PICTURES:
        add(name, 'commands', a, end - a, note=what)
    for a, (end, kind, what, names) in every().items():
        row, size = names[0].split('-')
        more = dict(row=int(row), size=size)
        if kind == 'shape':
            more.update(width_bytes=what.width, height=what.height)
        add('things/%s-%s' % (THINGS[int(row)], size), kind, a, end - a, **more)
    notes = sorted(tunes())
    start = notes[0]
    for a, b in zip(notes, notes[1:] + [None]):
        if b != a + 1:
            add('tunes/notes%d' % (sum(i['id'].startswith('tunes/notes') for i in items) + 1), 'tune', start, a + 1 - start)
            start = b
    for (a, kind, what), end in zip(CODE, [c[0] for c in CODE[1:]] + [65536]):
        while a < end:
            if used[a]:
                a += 1
                continue
            b = a
            while b < end and not used[b]:
                b += 1
            if GAME.where[b - 1] is None:
                b = next(k for k in range(a, b) if GAME.where[k] is None)
                if a == b:
                    break
            add('%s/%04X' % (kind, a), kind, a, b - a, note=what)
            a = b
    for o, n, what in LOADER:
        items.append(dict(id='tape/%d' % o, kind='tape', length=n, pieces=[{'file': 1, 'offset': o, 'length': n}], note=what))
    # Between the blocks: their headers, flags and checksums, and what a later block covers.
    seen = bytearray(len(FILE))
    for i in items:
        for p in i['pieces']:
            seen[p['offset']:p['offset'] + p['length']] = b'\1' * p['length']
    a = 0
    while a < len(FILE):
        b = a
        while b < len(FILE) and not seen[b]:
            b += 1
        if b > a:
            items.append(dict(id='tape/%d' % a, kind='tape', length=b - a, pieces=[{'file': 1, 'offset': a, 'length': b - a}],
                              note='head and checksum of a block' if b - a < 40 else 'the end of te2, which te3 covers'))
        a = max(b, a + 1)
    return items


if __name__ == '__main__':
    out = build()
    with open(os.path.join(TOP, 'tools', 'map', 'map.json'), 'w') as f:
        f.write('[\n' + ',\n'.join(json.dumps(i) for i in out) + '\n]\n')
    print(len(out), 'items')
