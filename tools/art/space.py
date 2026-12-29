"""The space of the street, for all the art programs and for src/view.

Distances are in cells of the original's board. Widths and heights are in units,
8 to a lane. The original's pictures shrink by the same part for each cell, so a
thing at distance d has SCALE * exp(-d / FADE) pixels for a unit."""
import math

W, H = 320, 256             # the screen
VIEW = 136                  # rows of the street
HORIZON = 46
EYE = 24                    # units over the road
FADE = 21.3
SCALE = 92 / 32 * 1.43
FAR = 58                    # cells to the end of the street
WIDTHS = (3, 2, 1)          # lanes each way: road 0, 1 and 2


def scale(d):
    return SCALE * math.exp(-d / FADE)


def distance(s):
    return FADE * math.log(SCALE / s)


def row(s):
    return HORIZON + EYE * s


def rgb(c):
    """'RGB' with digits 0 to 7 to a colour of the Next, as three bytes."""
    return tuple((int(x) * 255 + 3) // 7 for x in c)


def nine(c):
    r, g, b = (int(x) for x in c)
    return bytes((r << 5 | g << 2 | b >> 1, b & 1))
