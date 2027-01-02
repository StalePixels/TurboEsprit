"""The colour themes of the city. A theme changes the fronts of the houses and the two distant towers, and nothing else."""
import colours as C

# For each city, in the order of C.CITIES: the two towers, then the three styles of front.
# Each style: wall, line, glass, reflection, trim, base, shop, roof.
PASTEL = (
    ('455 344', '544 433 334 466 665 655 334 433', '565 454 345 566 666 454 345 655', '445 334 345 566 555 334 345 334'),
    ('534 423', '544 433 654 665 655 544 323 434', '554 443 654 665 655 444 643 545', '445 334 654 665 556 334 334 334'),
    ('444 333', '433 322 223 334 555 444 543 333', '554 443 334 445 555 443 543 545', '445 334 334 445 555 334 543 223'),
    ('213 112', '323 212 653 212 434 433 543 212', '334 223 112 653 445 223 543 434', '223 112 112 653 334 223 543 112'),
)
PASTEL_DUSK = (
    ('434 323', '545 434 334 445 655 654 334 434', '655 544 445 556 666 544 445 545', '445 334 334 556 555 334 334 334'),
    ('423 313', '434 323 543 654 545 544 213 323', '544 433 644 655 655 433 543 434', '434 323 644 655 545 323 323 323'),
    ('434 323', '434 323 223 334 545 444 543 323', '545 434 334 445 555 434 543 434', '445 334 334 445 545 334 543 223'),
    ('213 102', '212 101 543 112 323 323 433 212', '323 212 112 543 434 212 433 323', '223 112 112 543 323 112 433 112'),
)
# The same two with more colour in them.
PASTEL_MEDIUM = (
    ('455 344', '544 433 234 466 665 655 233 433', '655 544 245 566 666 544 234 545', '555 444 345 566 666 444 334 334'),
    ('534 423', '433 322 653 664 554 543 212 323', '543 432 653 664 654 433 643 434', '444 333 653 664 555 333 223 223'),
    ('444 333', '433 322 223 445 555 444 653 333', '554 443 234 455 555 443 653 434', '445 334 234 455 555 334 653 223'),
    ('213 112', '212 101 542 212 434 323 542 212', '323 212 112 542 434 212 542 313', '223 112 113 542 434 112 542 112'),
)
PASTEL_DUSK_MEDIUM = (
    ('435 324', '534 423 223 545 654 644 223 324', '645 534 324 655 655 534 324 535', '445 334 234 555 555 334 223 324'),
    ('423 313', '423 312 643 653 544 533 202 313', '533 422 643 654 644 423 633 424', '434 323 643 653 545 323 213 213'),
    ('434 323', '424 313 213 435 545 434 643 323', '545 434 224 445 555 434 643 424', '435 324 224 445 545 324 643 213'),
    ('203 102', '202 101 532 202 424 313 532 202', '313 202 102 532 424 202 532 303', '213 102 103 532 424 102 532 102'),
)
# The themes of one colour: a digit is a place in the ramp, and the light of a side moves along it.
TONES = (
    ('4 3', '4 3 2 4 5 5 2 3', '5 4 3 5 6 4 3 4', '4 3 2 4 5 3 2 2'),
    ('3 2', '3 2 5 6 4 3 1 2', '4 3 5 6 5 3 4 3', '3 2 5 6 4 2 2 2'),
    ('4 3', '4 3 2 3 5 4 6 3', '5 4 3 4 6 4 6 3', '4 3 2 4 5 2 5 2'),
    ('1 1', '2 1 5 1 3 2 4 1', '2 1 1 5 3 1 4 2', '2 1 1 5 3 1 4 1'),
)
GREY = '000 111 222 333 444 555 666 777'.split()
GREEN = '000 010 121 131 242 353 464 676'.split()
AMBER = '000 100 210 320 431 542 653 765'.split()

# The name, the colours, the ramp. The numbers of the themes are their places here; 0 is the cities as they are.
THEMES = (
    ('Vivid', None, None),
    ('Mono', TONES, GREY),
    ('Green Screen', TONES, GREEN),
    ('Amber', TONES, AMBER),
    ('Pastel', PASTEL, None),
    ('Pastel Dusk', PASTEL_DUSK, None),
    ('Pastel Medium', PASTEL_MEDIUM, None),
    ('Pastel Dusk Medium', PASTEL_DUSK_MEDIUM, None),
)


def cities(theme):
    """C.CITIES in a theme."""
    _, table, ramp = THEMES[theme]
    if table is None:
        return C.CITIES
    out = []
    for city, (towers, *fronts) in zip(C.CITIES, table):
        tower, tower2 = towers.split()
        new = dict(city, fronts=fronts)
        if ramp:
            new['shift'] = lambda c, by: ramp[min(7, max(0, int(c) + by))]
            tower, tower2 = ramp[int(tower)], ramp[int(tower2)]
        out.append(dict(new, tower=tower, tower2=tower2))
    return out


def swatches(theme):
    """Four colours that show the theme: the walls of the first two styles by day, and the trim and glass of the first."""
    p = C.palette(cities(theme)[0])
    return [p[C.LEFT + k] for k in (0, 8, 4, 2)]
