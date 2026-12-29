"""The fronts of the houses: three styles, four heights, near and far.

A front is a picture of 48 columns, 4 to a cell, and one row for each unit of
height. Colours 0 to 7 are those of its style. columns() turns a picture into
lists of runs, from the roof down, which src/view stretches to any distance."""

TOPS = (34, 44, 54, 63)     # units, for the original's heights 1 to 4
WALL, LINE, GLASS, SKY, TRIM, BASE, SHOP, ROOF = range(8)


class Front:
    def __init__(self, top):
        self.top = top
        self.p = [[WALL] * 48 for _ in range(top)]      # p[height][column]

    def box(self, x, y, w, h, c):
        for v in range(y, min(y + h, self.top)):
            for u in range(max(x, 0), min(x + w, 48)):
                self.p[v][u] = c


def terrace(top, far):
    """Brick, with sash windows and a white ground floor."""
    f = Front(top)
    f.box(0, 0, 48, 12, BASE)
    if not far:
        f.box(0, 12, 48, 1, TRIM)
    for x in (4, 20, 36):
        f.box(x, 3, 8, 7, SHOP)
        if not far:
            f.box(x, 6, 8, 1, TRIM)
            f.box(x + 5, 7, 2, 3, SKY)
    f.box(36, 0, 8, 10, LINE)                           # the door
    if not far:
        f.box(37, 7, 6, 2, SKY)
        f.box(35, 0, 1, 11, TRIM)
        f.box(44, 0, 1, 11, TRIM)
    for y in range(15, top - 8, 10):
        for x in (4, 20, 36):
            if far:
                f.box(x, y, 8, 6, GLASS)
                continue
            f.box(x - 1, y - 1, 10, 8, TRIM)
            f.box(x, y, 8, 7, GLASS)
            f.box(x, y + 3, 8, 1, TRIM)
            f.box(x + 5, y + 4, 2, 3, SKY)
    if not far:
        f.box(0, 13, 1, top, LINE)
        f.box(47, 13, 1, top, LINE)
    f.box(0, top - 3, 48, 3, ROOF)
    if not far:
        f.box(0, top - 4, 48, 1, LINE)
        f.box(0, top - 3, 48, 1, TRIM)
    return f


def shops(top, far):
    """Plaster over a row of shops with awnings."""
    f = Front(top)
    f.box(0, 0, 48, 13, SHOP)
    f.box(0, 10, 48, 3, ROOF)
    if not far:
        f.box(0, 0, 48, 2, BASE)
        for x in (0, 16, 32):
            f.box(x, 0, 2, 13, BASE)
            f.box(x + 9, 3, 2, 6, SKY)
        for x in range(2, 48, 4):
            f.box(x, 8, 2, 5, TRIM)
        f.box(26, 0, 4, 9, LINE)
    for y in range(17, top - 7, 10):
        for x in (3, 27):
            if far:
                f.box(x, y, 18, 5, GLASS)
                continue
            f.box(x, y, 18, 6, GLASS)
            f.box(x + 8, y, 2, 6, TRIM)
            f.box(x + 3, y + 1, 2, 5, SKY)
            f.box(x + 13, y + 1, 2, 5, SKY)
            f.box(x - 1, y - 1, 20, 1, LINE)
    f.box(0, top - 2, 48, 2, TRIM)
    if not far:
        f.box(0, top - 3, 48, 1, LINE)
        f.box(23, 13, 2, top, LINE)
    return f


def offices(top, far):
    """Concrete and long windows."""
    f = Front(top)
    f.box(0, 0, 48, 11, SHOP)
    f.box(0, 9, 48, 3, BASE)
    if not far:
        for x in range(0, 48, 12):
            f.box(x, 0, 2, 11, BASE)
        f.box(5, 2, 2, 6, SKY)
        f.box(29, 2, 2, 6, SKY)
    for y in range(14, top - 6, 10):
        f.box(0, y, 48, 6, GLASS)
        if far:
            continue
        for x in range(0, 48, 8):
            f.box(x, y, 1, 6, LINE)
        for x in (4, 12, 36):
            f.box(x, y + 1, 2, 5, SKY)
        f.box(0, y + 6, 48, 1, TRIM)
    if not far:
        f.box(46, 0, 2, top, LINE)
    f.box(0, top - 2, 48, 2, ROOF)
    return f


STYLES = (terrace, shops, offices)


def columns(f):
    """For each of the 48 columns: [(colour, height of its lower edge), ...] from the top."""
    out = []
    for u in range(48):
        runs, c = [], None
        for y in range(f.top - 1, -1, -1):
            if f.p[y][u] != c:
                if runs:
                    runs[-1] = (runs[-1][0], y + 1)
                c = f.p[y][u]
                runs.append((c, 0))
        out.append(runs)
    return out
