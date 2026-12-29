"""The pictures of the things in the street: the table at 0xC581 and all that it leads to."""
from orig import GAME as M

TABLE, ROWS, SIZES = 0xC581, 40, 7
BLASTS = range(36, 40)          # explosions: no edges, and two sizes


class Shape:
    """At a: flags and width, the middle, the height, the pixels from the bottom row on, then the edges of each row."""

    def __init__(self, a, plain=False):
        self.a, self.flags = a, M[a]
        self.width, self.height = self.flags & 15, M[a + 2]
        p = a + 3 + self.width * self.height
        self.rows = [M.data[a + 3 + y * self.width:a + 3 + (y + 1) * self.width] for y in range(self.height)]
        if not plain:
            for _ in range(self.height):
                if self.flags & 16:                     # a gap in the row: more pairs
                    while M[p + 1] & 128:
                        p += 2
                    p += 1
                p += 1
            if self.flags & 32:                         # the brake lights and arrows: four lists, by side and by direction
                ends = []
                for k in range(4):
                    q = p
                    for bit in (1, 2):
                        if k & bit:
                            q += M[q]
                        q += 1
                    ends.append(q + 1 + 2 * M[q])
                p = max(ends)
        self.end = p


def every():
    """(address, end, what, name) of each piece, in order, and the Shape or the target of each."""
    found = {}

    def take(a, name, plain=False):
        if a in found:
            found[a][3].append(name)
            return
        f = M[a]
        if f & 0xC0 == 0x40:                            # one for each side view: a place and lengths
            n = 4 if a < 0xC900 else 7
            found[a] = [a + 3 + n, 'views', None, [name]]
            at = M.word(a + 1)
            for k in range(n + 1):
                if n == 7 or k in (1, 2, 4):
                    take(at, '%s.%d' % (name, k))
                if k < n:
                    at += M[a + 3 + k]
        elif f & 0x80:                                  # another one, the other way round
            found[a] = [a + 3, 'mirror', M.word(a + 1), [name]]
        else:
            s = Shape(a, plain)
            found[a] = [s.end, 'shape', s, [name]]

    for n in range(ROWS):
        at = M.word(TABLE + n * 8)
        for size in range(SIZES):
            take(at, '%d-%d' % (n, size), n in BLASTS)
            if size < 6:
                at += M[TABLE + n * 8 + 2 + size]
    for a in list(found):
        if found[a][1] == 'mirror':
            take(found[a][2], found[a][3][0] + 'm')
    return dict(sorted(found.items()))
