"""What stands or walks in the street: posts, lights, signs, people, fire. All are boxes in units,
drawn at the final size, never thinner than a pixel."""
import math

from space import HORIZON

CLEAR = 3


class Pic:
    def __init__(self, s, w, h):
        """w: units to each side. h: units up."""
        self.s = s
        self.ax = max(1, math.ceil(w * s))
        self.ay = max(1, math.ceil(h * s))
        self.p = [[CLEAR] * (2 * self.ax) for _ in range(self.ay)]

    def box(self, c, x1, y1, x2, y2):
        s = self.s
        a, b = round(x1 * s), round(x2 * s)
        if b <= a:
            m = (x1 + x2) / 2 * s
            a = math.floor(m)
            b = a + 1
        t, u = round(y1 * s), round(y2 * s)
        if u <= t:
            u = t + 1
        for y in range(t, u):
            for x in range(a, b):
                if 0 <= x + self.ax < 2 * self.ax and 0 <= self.ay - 1 - y < self.ay:
                    self.p[self.ay - 1 - y][x + self.ax] = c

    def disc(self, c, x, y, r):
        s = self.s
        for v in range(self.ay):
            for u in range(2 * self.ax):
                dx, dy = (u - self.ax + .5) / s - x, (self.ay - v - .5) / s - y
                if dx * dx + dy * dy <= max(r, .55 / s) ** 2:
                    self.p[v][u] = c

    def done(self):
        return self.p, self.ax, self.ay


# the furniture's 16 colours
POST, POST2, POST3, _, GLOW, GLOW2, RED, AMBER, GREEN, OFF, WHITE, BLUE, STRIPE, BLACK, YELLOW, GREY = range(16)
FURNITURE = '222 333 555 707 773 776 700 740 061 111 777 026 730 000 760 444'.split()


def lamp(s, turned=0):
    """A lamp on a high post. Its arm goes to the right, over the road."""
    p = Pic(s, 7, 27)
    p.box(POST2, -.5, 0, .5, 3)
    p.box(POST, -.3, 3, .3, 25.5)
    p.box(POST2, .05, 3, .3, 25.5)
    p.box(POST, -.3, 25.3, 5, 26)
    p.box(POST3, 2.6, 25.6, 6.6, 26.8)
    p.box(GLOW, 3, 24.8, 6.4, 25.6)
    return p.done()


def lights(s, state):
    """Traffic lights: 0 red, 1 red and amber, 2 green, 3 amber."""
    p = Pic(s, 2.4, 15)
    p.box(POST, -.35, 0, .35, 8)
    p.box(BLACK, -1.7, 7.6, 1.7, 15)
    for y, c, on in ((13.4, RED, state in (0, 1)), (11.3, AMBER, state in (1, 3)), (9.2, GREEN, state == 2)):
        p.disc(c if on else OFF, 0, y, .95)
    return p.done()


def beacon(s, lit):
    """The striped post of a zebra crossing."""
    p = Pic(s, 1.8, 13)
    for k in range(5):
        p.box(WHITE if k & 1 else BLACK, -.4, k * 2, .4, k * 2 + 2)
    p.disc(YELLOW if lit else STRIPE, 0, 11.3, 1.5)
    return p.done()


def sign(s):
    """No entry."""
    p = Pic(s, 2.2, 10.5)
    p.box(POST3, -.3, 0, .3, 7)
    p.disc(WHITE, 0, 8.3, 2.1)
    p.disc(RED, 0, 8.3, 1.8)
    p.box(WHITE, -1.3, 7.9, 1.3, 8.7)
    return p.done()


def hole(s, wide):
    """Road works: a barrier in red and white, with lamps."""
    w = 7 if wide else 4
    p = Pic(s, w + .5, 7)
    for x in (-w + .7, w - .7):
        p.box(POST2, x - .3, 0, x + .3, 5)
        p.disc(AMBER, x, 5.9, .8)
    for k in range(int(w)):
        p.box(RED if k & 1 else WHITE, -w + 2 * k, 2.6, -w + 2 * k + 2, 4.6)
    return p.done()


def cone(s):
    p = Pic(s, 1.6, 4)
    p.box(BLACK, -1.4, 0, 1.4, .5)
    for y, w, c in ((.5, 1.1, STRIPE), (1.4, .8, WHITE), (2.2, .6, STRIPE), (3, .35, STRIPE)):
        p.box(c, -w, y, w, y + .9)
    return p.done()


def pump(s):
    p = Pic(s, 2.4, 10)
    p.box(GREY, -2, 0, 2, .8)
    p.box(RED, -1.6, .8, 1.6, 8)
    p.box(WHITE, -1.2, 5, 1.2, 7.3)
    p.box(BLACK, -.9, 5.8, .9, 6.6)
    p.box(YELLOW, -1.9, 8, 1.9, 9.8)
    p.box(BLACK, 1.6, 2, 2, 6)
    return p.done()


# people: skin, hair, coat, shirt, trousers and so on
SKIN, HAIR, COAT, _, COAT2, SHIRT, LEGS, LEGS2, SHOE, BAG, SKIN2 = range(11)
PEOPLE = ('643 210 026 707 015 777 223 112 000 520 532 000 000 000 000 000'.split(),
          '421 000 600 707 400 760 333 222 000 777 310 000 000 000 000 000'.split(),
          '754 641 163 707 052 777 112 001 000 740 643 000 000 000 000 000'.split())


def person(s, way, foot):
    """way: 0 from behind, 1 to the right, 2 from the front, 3 to the left. foot: 0 or 1."""
    p = Pic(s, 2.6, 8.6)
    turn = way & 1
    k = 1 if foot else -1
    if turn:
        p.box(LEGS, -.4 - .5 * k, .4, .3 - .5 * k, 3.6)
        p.box(LEGS2, -.3 + .5 * k, .4, .4 + .5 * k, 3.6)
        p.box(SHOE, -.4 - .5 * k, 0, .8 - .5 * k, .5)
        p.box(SHOE, -.3 + .5 * k, 0, .9 + .5 * k, .5)
        p.box(COAT, -.8, 3.4, .8, 6.8)
        p.box(COAT2, -.35 + .3 * k, 3.6, .35 + .3 * k, 6.4)
        p.box(SKIN, -.55, 6.8, .75, 8.2)
        p.box(HAIR, -.75, 7.2, -.1, 8.6)
        p.box(HAIR, -.6, 8, .7, 8.6)
        if way == 3:
            for r in p.p:
                r.reverse()
    else:
        p.box(LEGS, -.95, .4 + (.7 if foot else 0), -.1, 3.6)
        p.box(LEGS2, .1, .4 + (0 if foot else .7), .95, 3.6)
        p.box(SHOE, -.95, .7 if foot else 0, -.1, 1.2 if foot else .5)
        p.box(SHOE, .1, 0 if foot else .7, .95, .5 if foot else 1.2)
        p.box(COAT, -1.2, 3.4, 1.2, 6.8)
        p.box(COAT2, -1.7, 3.8, -1.1, 6.6)
        p.box(COAT2, 1.1, 3.8, 1.7, 6.6)
        p.box(SKIN, -.7, 6.7, .7, 8.4)
        if way:
            p.box(SHIRT, -.4, 5, .4, 6.7)
            p.box(HAIR, -.8, 7.9, .8, 8.6)
        else:
            p.box(HAIR, -.8, 7, .8, 8.6)
        p.box(BAG, 1.2, 2.6, 2.1, 4)
    return p.done()


def spark(s):
    """A round of the gun."""
    p = Pic(s, 1.6, 6)
    p.box(2, -1.2, 3.6, 1.2, 4.4)
    p.box(4, -.8, 3.2, .8, 4.8)
    p.box(7, -.4, 3.4, .4, 4.6)
    return p.done()


FIRE = '400 600 720 707 740 760 773 777 222 333 444 111 500 730 650 555'.split()


def fire(s, n):
    """Four steps of a car that burns. Flames are tongues, one colour inside the other."""
    p = Pic(s, 9, 15)
    big = (.55, 1, .9, .45)[n]
    if n < 3:
        for c, k in ((0, 1.0), (2, .8), (4, .6), (6, .35)):
            for i, (x, h, w) in enumerate(((-5, 7, 3), (-1.5, 12, 3.4), (2.5, 9, 3.2), (5.5, 6, 2.6))):
                h = h * big * (1.15 if (i + n) & 1 else .85)
                steps = 7
                for q in range(steps):
                    ww = w * k * big * (1 - q / steps) ** .7
                    lean = math.sin(i * 2 + n + q * .5) * q * .16
                    p.box(c + (1 if c == 0 and q > 3 else 0), x * big - ww + lean, q * h * k / steps, x * big + ww + lean, (q + 1) * h * k / steps)
    if n >= 2:
        for x, y, r, c in ((-3, 9, 2.6, 9), (2.6, 11, 2.8, 8), (0, 6, 2.4, 10), (4.6, 7, 1.8, 9)):
            p.disc(c, x, y + (n - 2) * 1.2, r * (1 if n == 2 else .7))
    if n < 2:
        for i in range(6):
            a = i * 1.05 + n
            r = 5 + 3 * n
            p.box(6 if i & 1 else 13, math.cos(a) * r - .35, 6 + math.sin(a) * r * .8 - .35, math.cos(a) * r + .35, 6 + math.sin(a) * r * .8 + .35)
    return p.done()
