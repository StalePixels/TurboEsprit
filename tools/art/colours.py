"""The palette of the street: the same places for the four cities, each at its own time of the day."""
from space import nine, rgb

SKY = 1                     # 12 rows of sky, from the top
HAZE, TOWER, TOWER2 = 13, 14, 15
DASH = 16                   # 16 steps: the lines on the road
SLAB = 32                   # 16 steps: the pavement
ROAD = 48                   # 4: asphalt, near to far
KERB, KERB2, LINE, YELLOW, ZEBRA, GUTTER, PAVE, PAVE2, SIDE_ROAD, SIDE_PAVE, SIDE_KERB = range(52, 63)
FRONTS = 64                 # 24 for each of: left, right, facing us, left far, right far
LEFT, RIGHT, FACE, LEFT_FAR, RIGHT_FAR = (FRONTS + 24 * n for n in range(5))
PANEL = 184

# Each style: wall, line, glass, reflection, trim, base, shop, roof.
DAY = {
    'sky': '147 147 247 257 357 357 467 467 567 567 677 677'.split(),
    'haze': '567', 'tower': '456', 'tower2': '345',
    'road': '222 222 333 333'.split(), 'kerb': '666', 'kerb2': '444', 'line': '777', 'yellow': '760', 'gutter': '111',
    'pave': '554', 'pave2': '443',
    'fronts': ('521 310 123 467 776 765 012 433', '764 542 134 577 666 432 123 603', '555 333 135 477 444 333 024 222'),
    'light': (0, -1, 1),    # left, right, facing us
}
DUSK = {
    'sky': '203 213 313 413 412 512 522 622 632 742 752 763'.split(),
    'haze': '753', 'tower': '412', 'tower2': '302',
    'road': '211 211 322 322'.split(), 'kerb': '655', 'kerb2': '433', 'line': '765', 'yellow': '750', 'gutter': '101',
    'pave': '543', 'pave2': '432',
    'fronts': ('410 200 750 773 654 543 101 311', '643 421 750 773 544 321 740 502', '433 222 740 763 322 222 101 111'),
    'light': (-1, 0, 0),
}
RAIN = {
    'sky': '223 333 333 334 344 344 444 445 455 455 555 555'.split(),
    'haze': '555', 'tower': '444', 'tower2': '333',
    'road': '112 112 223 223'.split(), 'kerb': '555', 'kerb2': '333', 'line': '666', 'yellow': '650', 'gutter': '001',
    'pave': '444', 'pave2': '333',
    'fronts': ('411 200 112 345 665 555 750 322', '554 332 123 455 555 322 760 303', '445 223 124 356 333 223 750 111'),
    'light': (0, -1, 0),
}
NIGHT = {
    'sky': '000 001 001 001 002 002 012 102 113 113 213 213'.split(),
    'haze': '213', 'tower': '102', 'tower2': '001',
    'road': '111 111 112 112'.split(), 'kerb': '344', 'kerb2': '122', 'line': '566', 'yellow': '540', 'gutter': '000',
    'pave': '233', 'pave2': '122',
    'fronts': ('201 100 760 001 433 322 750 101', '323 211 001 750 333 111 770 302', '223 112 003 760 112 111 740 001'),
    'light': (0, 0, 0),
}
CITIES = (DAY, DUSK, RAIN, NIGHT)


def shift(c, by):
    return ''.join(str(min(7, max(0, int(x) + by))) for x in c)


def toward(c, to, n, of):
    return ''.join(str((int(a) * (of - n) + int(b) * n + of // 2) // of) for a, b in zip(c, to))


def dash_on(k):
    """Of the 16 steps of the lines on the road, 7 are white."""
    return k < 7


def palette(city, step=0, slab=0):
    """256 colours as 'RGB'. step and slab turn the lines and the pavement."""
    p = ['000'] * 256
    p[SKY:SKY + 12] = city['sky']
    p[HAZE], p[TOWER], p[TOWER2] = city['haze'], city['tower'], city['tower2']
    for k in range(16):
        p[DASH + k] = city['line'] if dash_on((k + step) & 15) else city['road'][1]
        p[SLAB + k] = city['pave2'] if (k + slab) & 15 < 2 else city['pave']
    p[ROAD:ROAD + 4] = city['road']
    p[KERB], p[KERB2], p[LINE], p[YELLOW] = city['kerb'], city['kerb2'], city['line'], city['yellow']
    p[ZEBRA], p[GUTTER], p[PAVE], p[PAVE2] = city['line'], city['gutter'], city['pave'], city['pave2']
    p[SIDE_ROAD], p[SIDE_PAVE], p[SIDE_KERB] = city['road'][2], shift(city['pave'], 0), city['kerb']
    lit = city.get('shift', shift)          # a theme can have its own: themes.py
    for n, style in enumerate(city['fronts']):
        for k, c in enumerate(style.split()):
            for side in range(3):
                p[FRONTS + 24 * side + 8 * n + k] = lit(c, city['light'][side])
            for side in range(2):
                p[LEFT_FAR + 24 * side + 8 * n + k] = toward(lit(c, city['light'][side]), city['haze'], 2, 5)
    p[227] = '707'
    return p
