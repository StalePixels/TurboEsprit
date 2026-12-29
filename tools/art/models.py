"""The cars, as boxes with paint. A model is a list of faces: a colour and its corners.

Corners are x to the right, y up, z ahead, in units, from the middle of the car
on the road. draw() makes the picture at its final size in the street's own
perspective: every pixel is one colour of the palette, with hard edges."""
import math

from space import EYE, FADE

CELL = 5.6                  # units in a cell of the board, along the road
BLACK, DARK, BODY, CLEAR, LIGHT, SHINE, GLASS, GLINT, RED, BRIGHT, WHITE, AMBER, BUMPER, SHADOW, PLATE, CHROME = range(16)


class Model:
    def __init__(self):
        self.faces = []

    def face(self, colour, *p, lift=0):
        self.faces.append((colour, [tuple(map(float, c)) for c in p], lift))

    def both(self, colour, *p, lift=0):
        """The same on the left side and on the right side."""
        self.face(colour, *p, lift=lift)
        self.face(colour, *[(-x, y, z) for x, y, z in reversed(p)], lift=lift)


def in_lane(m):
    """A lane is 8 units. So wide that two cars side by side have room between them."""
    m.faces = [(colour, [(x * .8, y * .9, z) for x, y, z in p], lift) for colour, p, lift in m.faces]
    return m


def shell(m, low, top, cabin, w, wc):
    """low: (z, y) of the upper edge of the body from the back to the front. cabin: (z, y) of the roof line."""
    b = .9
    n = len(low)
    for i in range(n - 1):
        (z1, y1), (z2, y2) = low[i], low[i + 1]
        steep = abs(y2 - y1) > abs(z2 - z1)
        m.face(BODY if steep else LIGHT, (-w, y1, z1), (w, y1, z1), (w, y2, z2), (-w, y2, z2))
        m.both(DARK, (w, b, z1), (w, b, z2), (w, y2, z2), (w, y1, z1))
    m.face(BODY, (-w, b, low[0][0]), (w, b, low[0][0]), (w, low[0][1], low[0][0]), (-w, low[0][1], low[0][0]))
    m.face(BODY, (w, b, low[-1][0]), (-w, b, low[-1][0]), (-w, low[-1][1], low[-1][0]), (w, low[-1][1], low[-1][0]))
    (za, ya), (zb, yb), (zc, yc), (zd, yd) = cabin
    m.face(GLASS, (-w * .92, ya, za), (w * .92, ya, za), (wc, yb, zb), (-wc, yb, zb), lift=1)
    m.face(SHINE, (-wc, yb, zb), (wc, yb, zb), (wc, yc, zc), (-wc, yc, zc), lift=1)
    m.face(GLASS, (w * .92, yd, zd), (-w * .92, yd, zd), (-wc, yc, zc), (wc, yc, zc), lift=1)
    m.both(GLASS, (w * .95, ya, za), (w * .95, yd, zd), (wc, yc, zc), (wc, yb, zb), lift=1)
    mid = (zb + zc) / 2
    m.both(BODY, (w * .96, ya, mid - .35), (w * .96, ya, mid + .35), (wc + .03, yb, mid + .35), (wc + .03, yb, mid - .35), lift=2)
    m.face(GLINT, (-wc * .8, ya + (yb - ya) * .35, za + (zb - za) * .35), (-wc * .1, ya + (yb - ya) * .35, za + (zb - za) * .35),
           (-wc * .3, ya + (yb - ya) * .8, za + (zb - za) * .8), (-wc * .8, ya + (yb - ya) * .8, za + (zb - za) * .8), lift=2)
    m.face(GLINT, (wc * .8, yd + (yc - yd) * .35, zd + (zc - zd) * .35), (wc * .1, yd + (yc - yd) * .35, zd + (zc - zd) * .35),
           (wc * .3, yd + (yc - yd) * .8, zd + (zc - zd) * .8), (wc * .8, yd + (yc - yd) * .8, zd + (zc - zd) * .8), lift=2)


def wheels(m, w, z1, z2, r):
    for z in (z1, z2):
        ring = [(z + r * math.cos(a * math.pi / 5), r + r * math.sin(a * math.pi / 5)) for a in range(10)]
        m.both(BLACK, *[(w + .05, y, zz) for zz, y in ring], lift=3)
        ring = [(z + r * .5 * math.cos(a * math.pi / 3), r + r * .5 * math.sin(a * math.pi / 3)) for a in range(6)]
        m.both(CHROME, *[(w + .1, y, zz) for zz, y in ring], lift=4)


def ends(m, w, back, front, y1, y2, lamps_y, lamp_h, lamp_w, plate=True, front_y=None):
    """Lamps, bumpers and number plates."""
    e = .06
    for z, a, b, s in ((back - e, RED, BRIGHT, 1), (front + e, WHITE, AMBER, -1)):
        if s < 0 and front_y is not None:
            lamps_y = front_y
        m.face(BUMPER, (-w * s, .9, z), (w * s, .9, z), (w * s, y1, z), (-w * s, y1, z), lift=1)
        for side in (-1, 1):
            x1, x2 = side * w * .97, side * (w - lamp_w)
            lo, hi = min(x1, x2), max(x1, x2)
            q = [(lo, lamps_y, z), (hi, lamps_y, z), (hi, lamps_y + lamp_h, z), (lo, lamps_y + lamp_h, z)]
            m.face(a, *(q if s == 1 else q[::-1]), lift=2)
            x3 = side * (w - lamp_w * .35)
            lo, hi = min(x1, x3), max(x1, x3)
            q = [(lo, lamps_y, z), (hi, lamps_y, z), (hi, lamps_y + lamp_h * .5, z), (lo, lamps_y + lamp_h * .5, z)]
            m.face(b if s == 1 else WHITE, *(q if s == 1 else q[::-1]), lift=3)
        if plate:
            q = [(-1.5, y1 - .1, z), (1.5, y1 - .1, z), (1.5, y1 + .8, z), (-1.5, y1 + .8, z)]
            m.face(PLATE if s == 1 else WHITE, *(q if s == 1 else q[::-1]), lift=3)
    m.face(SHADOW, (-w * 1.06, 0, back - .4), (w * 1.06, 0, back - .4), (w * 1.06, 0, front + .4), (-w * 1.06, 0, front + .4), lift=-9)


def saloon():
    m = Model()
    shell(m, [(-10.5, 4.2), (-6.8, 4.5), (4.5, 4.4), (10.5, 3.5)], 7, [(-8.2, 4.4), (-4.8, 7.1), (1.6, 7.1), (5, 4.3)], 4.3, 3.4)
    wheels(m, 4.3, -6.3, 6.6, 1.55)
    ends(m, 4.3, -10.5, 10.5, 1.9, 0, 2.5, 1.3, 1.3)
    m.face(BLACK, (3, 2.3, 10.57), (-3, 2.3, 10.57), (-3, 3.2, 10.57), (3, 3.2, 10.57), lift=2)
    return m


def esprit():
    m = Model()
    w = 4.8
    shell(m, [(-10.6, 4.3), (-7.6, 4.6), (-.5, 4.1), (3.8, 3.7), (10.8, 2.2)], 6, [(-8.4, 4.6), (-2.6, 6.1), (.6, 6.0), (5.6, 3.6)], w, 3.3)
    wheels(m, w, -6.4, 6.6, 1.65)
    ends(m, w, -10.6, 10.8, 1.3, 0, 2.5, 1.1, 1.8, front_y=1.2)
    m.face(BLACK, (-2.9, 2.6, -10.68), (2.9, 2.6, -10.68), (2.9, 3.6, -10.68), (-2.9, 3.6, -10.68), lift=2)
    for i in range(3):                      # the slats over the engine
        z, y = -7.6 + 1.7 * i, 4.9 + .43 * i
        m.face(BLACK, (-2.7, y, z), (2.7, y, z), (2.7, y + .2, z + .8), (-2.7, y + .2, z + .8), lift=3)
    m.face(BODY, (-4.6, 5.3, -10.6), (4.6, 5.3, -10.6), (4.6, 5.3, -9.2), (-4.6, 5.3, -9.2), lift=4)
    m.face(DARK, (-4.6, 4.9, -10.65), (4.6, 4.9, -10.65), (4.6, 5.3, -10.65), (-4.6, 5.3, -10.65), lift=5)
    m.both(LIGHT, (w + .04, 1.6, -9.5), (w + .04, 1.6, 10), (w + .04, 2.0, 10), (w + .04, 2.1, -9.5), lift=2)
    return m


def van():
    m = Model()
    w = 4.6
    shell(m, [(-11, 11.2), (5.2, 11.2), (5.3, 6.2), (11, 5.2)], 11, [(4.8, 6.3), (4.9, 10.4), (5.2, 10.4), (8.2, 5.8)], w, 4.2)
    wheels(m, w, -6.8, 6.9, 1.75)
    ends(m, w, -11, 11, 2.2, 0, 2.7, 1.8, 1)
    m.both(LIGHT, (w + .05, 6.2, -10.4), (w + .05, 6.2, 5), (w + .05, 7.4, 5), (w + .05, 7.4, -10.4), lift=2)
    m.face(BLACK, (-.12, 2.5, -11.07), (.12, 2.5, -11.07), (.12, 10.8, -11.07), (-.12, 10.8, -11.07), lift=2)
    for s in (-1, 1):
        a, b = sorted((s * .7, s * 3.6))
        m.face(GLASS, (a, 7.4, -11.07), (b, 7.4, -11.07), (b, 9.7, -11.07), (a, 9.7, -11.07), lift=2)
    m.face(BLACK, (3, 2.6, 11.07), (-3, 2.6, 11.07), (-3, 4.2, 11.07), (3, 4.2, 11.07), lift=2)
    return m


def draw(m, yaw, xc, s):
    """The picture of a model, turned by yaw degrees to the right, xc units from the middle of the
    street, with s pixels for a unit. Returns rows of colours, and where the middle of the car on the road is."""
    a = math.radians(yaw)
    ca, sa = math.cos(a), math.sin(a)
    todo = []
    for colour, p, lift in m.faces:
        q, deep = [], 0
        for x, y, z in p:
            gx, gz = x * ca + z * sa, z * ca - x * sa
            k = s * math.exp(-gz / CELL / FADE)
            q.append(((xc + gx) * k - xc * s, (EYE - y) * k - EYE * s))
            deep += gz
        area = sum(q[i][0] * q[i - 1][1] - q[i - 1][0] * q[i][1] for i in range(len(q)))
        if area <= 0 and lift != -9:
            continue
        todo.append((lift == -9, deep / len(p) - lift * .02, lift, colour, q))
    # far faces first, and what is painted on a face after it
    todo.sort(key=lambda t: (not t[0], -t[1]))
    xs = [x for t in todo for x, y in t[4]]
    ys = [y for t in todo for x, y in t[4]]
    x0, y0 = math.floor(min(xs)), math.floor(min(ys))
    w, h = math.ceil(max(xs)) - x0, math.ceil(max(ys)) - y0
    im = [[CLEAR] * w for _ in range(h)]
    for _, _, lift, colour, q in todo:
        for y in range(h):
            v = y + y0 + .5
            cut = []
            for i in range(len(q)):
                (ax, ay), (bx, by) = q[i - 1], q[i]
                if (ay <= v) != (by <= v):
                    cut.append(ax + (v - ay) * (bx - ax) / (by - ay))
            if len(cut) < 2:
                continue
            for x in range(max(0, math.ceil(min(cut) - x0 - .5)), min(w, math.ceil(max(cut) - x0 - .5))):
                im[y][x] = colour
    return im, -x0, -y0


BODIES = {                  # dark, body, light, shine
    'white': '444 666 777 777', 'silver': '333 555 666 777', 'green': '020 031 142 364', 'yellow': '630 750 761 774',
    'cream': '543 654 765 776', 'orange': '510 620 731 753', 'brown': '210 321 432 543', 'black': '001 112 223 445',
    'red': '300 500 700 733', 'blue': '003 015 027 257', 'magenta': '302 504 706 737', 'esprit': '640 760 770 776',
}


def palette(body):
    d, b, l, s = BODIES[body].split()
    return ['000', d, b, '707', l, s, '012', '356', '500', '700', '777', '740', '222', '111', '760', '555']


if __name__ == '__main__':
    import sys

    from PIL import Image
    from space import rgb, scale
    out = Image.new('RGB', (900, 640), (90, 90, 95))
    y = 8
    for model, body in ((esprit(), 'esprit'), (saloon(), 'red'), (saloon(), 'green'), (van(), 'blue')):
        pal = [rgb(c) for c in palette(body)]
        for row_, (sc, views) in enumerate(((3.1, [(0, -4), (0, -12), (0, 12), (30, -4), (60, 0), (90, 0), (120, 0), (150, 4), (180, 4), (180, 20)]),
                                            (1.6, [(0, -4), (0, -12), (0, 12), (30, -4), (60, 0), (90, 0), (120, 0), (150, 4), (180, 4), (180, 20), (0, 20), (270, 0)]))):
            x = 8
            for yaw, xc in views:
                im, ax, ay = draw(model, yaw, xc, sc)
                for v, r in enumerate(im):
                    for u, c in enumerate(r):
                        if c != CLEAR:
                            out.putpixel((x + u, y + v), pal[c])
                x += len(im[0]) + 6
            y += 50 if sc > 2 else 30
    out = out.crop((0, 0, 900, y))
    out.resize((out.width * 2, out.height * 2), 0).save(sys.argv[1])
