#!/usr/bin/env python3
"""Decodes every item of map.json and writes pictures, texts and tunes to build/map/out.

It stops when an item is outside the file or over another one, when a pointer
leads to something that is not an item, or when a stream does not end where its
item ends. Then it names each range of the file that is in no item. usage: check.py
"""
import json
import os
import sys

from PIL import Image

from items import page_end, tunes, CITIES
from orig import FILE, GAME, TOP
from shapes import Shape, BLASTS, TABLE, ROWS, SIZES

OUT = os.path.join(TOP, 'build', 'map', 'out')
ITEMS = json.load(open(os.path.join(TOP, 'tools', 'map', 'map.json')))


def fail(text):
    sys.exit('check.py: ' + text)


STARTS = {int(i['address'], 16): i for i in ITEMS if 'address' in i}


def item_at(a, why):
    if a not in STARTS:
        fail('%s leads to 0x%04X, where no item starts' % (why, a))
    return STARTS[a]


def words():
    """The words of the texts: each ends with a letter with its top bit set."""
    out, w = [], ''
    first = next(a for a, i in STARTS.items() if i['kind'] == 'words')
    for a in range(first, first + STARTS[first]['length']):
        w += chr(GAME[a] & 127)
        if GAME[a] & 128:
            out.append(w)
            w = ''
    if w:
        fail('the last word has no end')
    return out


WORDS = words()


def letters(a, n):
    s = ''
    for c in GAME.data[a:a + n]:
        if c >= 0xC0:
            s += '#'
        elif c >= 0x80:
            if (c & 127) >= len(WORDS):
                fail('0x%04X has the word %d' % (a, c & 127))
            s += WORDS[c & 127]
        else:
            s += chr(c) if c >= 32 else '_'
    return s


def page(a):
    out = []
    if GAME[a] == 0x8F:
        a += 2
    while 0 < GAME[a] < 0x80:
        n, a = GAME[a], a + 1
        while n:
            c = GAME[a]
            if c == 0xFF:
                out.append('\n%3d,%3d ' % (GAME[a + 1], GAME[a + 2]))
                a += 3
            elif c == 0xFE:
                out.append('  ')
                a += 2
            else:
                out.append(letters(a, 1))
                a, n = a + 1, n - 1
    return ''.join(out)


def bits(rows, width):
    return Image.frombytes('1', (width * 8, len(rows)), b''.join(bytes(r) for r in rows))


def main():
    os.makedirs(OUT, exist_ok=True)
    seen, texts, sheet = [None] * len(FILE), [], []
    for i in ITEMS:
        if sum(p['length'] for p in i['pieces']) != i['length']:
            fail(i['id'] + ' has pieces of another length')
        for p in i['pieces']:
            if p['offset'] + p['length'] > len(FILE):
                fail(i['id'] + ' is outside the file')
            for o in range(p['offset'], p['offset'] + p['length']):
                if seen[o]:
                    fail('%s and %s are both at %d' % (seen[o], i['id'], o))
                seen[o] = i['id']
        if 'address' not in i:
            continue
        a, kind, end = int(i['address'], 16), i['kind'], int(i['address'], 16) + i['length']
        data = b''.join(FILE[p['offset']:p['offset'] + p['length']] for p in i['pieces'])
        if data != bytes(GAME.data[a:end]):
            fail(i['id'] + ' is not what is in memory')
        if kind == 'screen':
            rows = [data[((y & 0xC0) << 5 | (y & 7) << 8 | (y & 0x38) << 2):][:32] for y in range(192)]
            bits(rows, 32).save(os.path.join(OUT, 'loading.png'))
        elif kind == 'table' and i['count'] * i['size'] != i['length']:
            fail(i['id'] + ' has another length than its entries')
        elif kind == 'page':
            if page_end(a) != end:
                fail(i['id'] + ' ends at 0x%04X' % page_end(a))
            texts.append('%s:%s' % (i['id'], page(a)))
        elif kind == 'message':
            texts.append('%s: %s' % (i['id'], letters(a + 2, GAME[a + 1])))
        elif kind == 'shape':
            s = Shape(a, i['row'] in BLASTS)
            if (s.end, s.width, s.height) != (end, i['width_bytes'], i['height']):
                fail(i['id'] + ' ends at 0x%04X' % s.end)
            sheet.append(bits(s.rows[::-1], s.width))
        elif kind == 'mirror':
            item_at(GAME.word(a + 1), i['id'])
    for n in range(ROWS):
        at = GAME.word(TABLE + n * 8)
        for size in range(SIZES):
            item_at(at, 'size %d of row %d' % (size, n))
            at += GAME[TABLE + n * 8 + 2 + size] if size < 6 else 0
    for n, city in enumerate(CITIES):
        if item_at(GAME.word(0xFDBB + 4 * n), 'a city')['id'] != 'road/' + city:
            fail('the map of %s is another' % city)
    notes = tunes()
    inside = {b for i in ITEMS if i['kind'] == 'tune' for b in range(int(i['address'], 16), int(i['address'], 16) + i['length'])}
    if notes != inside:
        fail('the tunes have other bytes than their items')
    big = Image.new('1', (640, 700))
    x = y = high = 0
    for im in sheet:
        if x + im.width > 640:
            x, y, high = 0, y + high + 2, 0
        big.paste(im, (x, y))
        x, high = x + im.width + 4, max(high, im.height)
    big.save(os.path.join(OUT, 'things.png'))
    with open(os.path.join(OUT, 'texts.txt'), 'w') as f:
        f.write('\n'.join(texts) + '\n')
    bare = [o for o, name in enumerate(seen) if not name]
    if bare:
        fail('no item has %d bytes of the file, the first at %d' % (len(bare), bare[0]))
    print('%d items, every byte of the file is in one' % len(ITEMS))


if __name__ == '__main__':
    main()
