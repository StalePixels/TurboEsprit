/* The other cars, and the people at the crossings. */
#include "rules.h"

#define OPEN_RIGHT 1            /* bits of lane_rules[]: a car may turn from this lane */
#define OPEN_LEFT 2

/* What a car finds on its way: g.met is the thing, g.seen the bits below. */
#define SEEN_CLOSE 1            /* right in front of it: it stands still */
#define SEEN_CAR 2
#define SEEN_MOVE 0x10          /* it starts to change lanes now */

/* No faster than the thing in front, if that goes our way. 1 when it is one that stands still. */
static uint8_t follow(const thing_t *t)
{
    const thing_t *o = &things[g.met];
    uint8_t v;

    if (o->dir != t->dir) {
        g.want = 1;
        return 1;
    }
    v = o->speed;
    if (g.want >= v)
        g.want = v > 1 ? v - 1 : v;
    return o->fl & F_STOP;
}

static uint8_t meet(const thing_t *t, cell_t c, uint8_t left)
{
    g.seen |= SEEN_CAR;
    g.met = what_is(c, 0);
    if (left >= 14)
        g.seen |= SEEN_CLOSE;
    if (left < 9 && !(things[g.met].fl & F_STOP))
        return 0;
    return follow(t);
}

/* Looks 16 cells along a lane. Returns what is left of them when a thing is there, or 0. */
static cell_t found;

static uint8_t look(cell_t c, uint8_t back)
{
    uint8_t n;

    if (!back)
        c = CELL(LANE(c), AT(c) - 3);
    for (n = 16; n; --n) {
        c = CELL(LANE(c), back ? AT(c) + 1 : AT(c) - 1);
        if (cell(c)) {
            found = c;
            return n;
        }
    }
    return 0;
}

static void to_speed(thing_t *t)
{
    uint8_t more = g.want - t->speed;

    if (!more)
        return;
    if (g.want < t->speed) {
        --t->speed;
        if (more < 0xFE)
            --t->speed;
    } else
        t->speed += more >= 4 ? 2 : 1;
}

/* It has to stop soon. Returns 0 when it stands. */
static void slow_down(thing_t *t)
{
    if (!t->speed) {
        if (g.want)
            ++t->speed;
        return;
    }
    if (t->speed == 1) {
        if (!g.want)
            t->speed = 0;
        return;
    }
    if (t->speed >= 5)
        t->speed -= 2;
    --t->speed;
}

/* Goes on along the road, and to the side when it changes lanes. */
static void drive(thing_t *t)
{
    uint8_t v, by, id;
    cell_t c;

    if (!t->speed)
        return;
    saved = *t;
    c = CELL(t->lane, t->at);
    id = take_off(t, t->fl);
    v = t->speed;
    if ((t->kind & K_SPECIAL) && v == 1)
        v = 2;
    by = v >> 1;
    if ((v & 1) && (g.pass & 1))
        ++by;
    if (by) {
        if (g.seen & SEEN_CLOSE)
            by = 0;
        t->at += t->dir & 2 ? by : -by;
        if ((uint8_t)(g.cross + 0xC2) < (uint8_t)(t->at - 6)) {
            gone(t);
            return;
        }
        if ((g.seen & SEEN_MOVE) || t->sub)
            t->lane = side_step(t, v < 3 ? 1 : 2, t->lane);
    }
    if (!put_on(t, N_THINGS - g.count)) {
        *t = saved;
        put_at(t, id, c);
    }
}

/* Round the corner, two eighths of a lane at a time. */
static void turn(thing_t *t)
{
    uint8_t id = take_off(t, t->fl), was = t->dir, n, dir, move, sub;
    cell_t c = CELL(t->lane, t->at);

    saved = *t;
    n = was >> 2 & 3;
    dir = was;
    if (t->plan & P_RIGHT) {
        if (++n == 3) {
            t->plan &= ~(P_TURN | 1);
            t->fl &= ~F_CHANGE;
            g.busy &= ~1;
            n = 0;
            ++dir;
        }
    } else if (--n == 0) {
        t->plan &= ~(P_TURN | 1);
        t->fl &= ~F_CHANGE;
    } else if (n & 0x80) {
        n = 2;
        --dir;
    }
    t->dir = (n << 2 & 0x0C) | (dir & 3);
    move = W.arcs[was * 2 + (t->plan & P_RIGHT ? 1 : 0)];
    if (move & 1) {
        c = move & 2 ? c + 1 : c - 1;
        set_cell(t, c);
    }
    if (move & 4) {
        sub = t->sub;
        if ((move ^ t->fl) & 0x20) {
            sub += 2;
            if (sub >= 8) {
                if (!(t->fl & F_HALF)) {
                    if (t->fl & F_SIDE) {
                        c = CELL(g.road.left + 1, t->row + 100);
                        t->fl &= ~F_SIDE;
                    } else {
                        c += 256;
                        if (LANE(c) == 0x60)
                            t->fl |= F_HALF;
                    }
                } else if (t->fl & F_SIDE) {
                    c = CELL(g.road.right - 1, t->row + 100);
                    t->fl &= ~F_SIDE;
                } else {
                    c -= 256;
                    if (LANE(c) == 0x5F)
                        t->fl &= ~F_HALF;
                }
                set_cell(t, c);
                sub = 0;
            }
        } else if (sub >= 2)
            sub -= 2;
        else {
            c = t->fl & F_HALF ? c + 256 : c - 256;
            if (LANE(c) == outer_lane(t)) {
                t->row = AT(c) - 100;
                t->out = 0;
                t->fl |= F_SIDE;
                c = side_cell(t->fl & F_HALF, t->row);
            }
            set_cell(t, c);
            sub = 6;
        }
        t->sub = sub & 7;
    }
    if (!put_at(t, id, c)) {
        *t = saved;
        put_on(t, id);
    }
}

/* It may start its turn: the way across is claimed. Returns 0 when another has it. */
static uint8_t claim(thing_t *t)
{
    if (t->plan & P_CROSS) {
        if (g.busy & 1)
            return 0;
        t->plan &= ~P_CROSS;
        g.busy |= 1;
    }
    return 1;
}

static void turn_start(thing_t *t, uint8_t right)
{
    t->fl = (t->fl | F_CHANGE) & ~F_STEER;
    t->plan |= P_TURNING;
    t->speed = 0;
    if (right)
        t->fl |= F_STEER;
    turn(t);
}

static uint8_t look_lanes(cell_t c, uint8_t left, const thing_t *t, uint8_t *way, cell_t *at);

/* Is a car on its way to the junction in one of the lanes that we cross? */
static uint8_t cross_clear(const thing_t *t)
{
    uint8_t n, way;
    cell_t c, at;
    int8_t by;

    if (g.prio & 0x1E)
        return 1;
    n = (g.cross >> 2) - 1;
    if (t->plan & P_TURN) {
        n = (n >> 1) + 1;
        if (!(t->plan & P_RIGHT))
            n = 1;
    }
    if (t->dir & 2) {
        c = CELL(t->lane, 0x67);
        by = 4;
    } else {
        c = CELL(t->lane, g.cross + 0x61);
        by = -4;
    }
    for (; n; --n) {
        if (look_lanes(c - 256, 0, t, &way, &at) || look_lanes(c + 256, 1, t, &way, &at))
            return 0;
        c = CELL(LANE(c), AT(c) + by);
    }
    return 1;
}

/* Along the road, from the south or from the north. */
static void ahead(thing_t *t, uint8_t may)
{
    uint8_t blocked, free, way, at, v, dir = t->dir, n, turn_way, flag, edge, nearer, stop;
    cell_t c = CELL(t->lane, t->at), c2;

    if (t->sub) {
        n = look(t->fl & F_HALF ? c - 256 : c + 256, dir & 2);
        if (n && !meet(t, found, n) && !g.want)
            g.want = 1;
    }
    n = look(c, dir & 2);
    blocked = 0;
    if (!n) {
        if ((g.seen & SEEN_CAR) || !(t->plan & P_TURN))
            blocked = 1;
    } else if (meet(t, found, n))
        blocked = 1;
    else if (!g.want)
        g.want = 1;

    if (!blocked && !t->sub) {
        at = AT(c);
        free = 1;
        if (!(t->kind & K_SPECIAL) || (!g.lights && ((g.stop & 0x21) || (g.exits & 0x0A)))) {
            if (at < 0x50)
                free = at >= 0x14;
            else {
                v = g.cross + 0x78;
                free = v < at && (uint8_t)(v + 0x3C) >= at;
            }
        }
        if (!free) {
            if (g.seen & SEEN_CAR)
                follow(t);
        } else {
            way = 0;
            flag = 0;
            if (g.seen & SEEN_CAR) {
                if (may & OPEN_RIGHT) {
                    way = 2;
                    flag = may & OPEN_LEFT;
                    if (flag)
                        follow(t);
                }
            } else {
                if (t->plan & P_RIGHT)
                    flag = may & OPEN_RIGHT;
                else {
                    way = 2;
                    flag = may & OPEN_LEFT;
                }
            }
            while (!flag) {
                turn_way = way ^ dir;
                c2 = turn_way & 2 ? c - 256 : c + 256;
                if ((t->kind & K_SPECIAL) && t->speed >= 4)
                    n = 4;
                else {
                    n = 0x1C;
                    c2 = CELL(LANE(c2), AT(c2) + (dir & 2 ? 0x14 : 4));
                }
                for (; n; --n) {
                    if (cell(c2))
                        break;
                    c2 = CELL(LANE(c2), AT(c2) - 1);
                }
                if (!n) {
                    t->fl |= F_CHANGE | F_STEER;
                    if (turn_way & 2)
                        t->fl &= ~F_STEER;
                    g.seen |= SEEN_MOVE;
                    to_speed(t);
                    drive(t);
                    return;
                }
                if (!(t->kind & K_SPECIAL) || !(g.seen & SEEN_CAR) || (way & 2) || (may & OPEN_LEFT)) {
                    if (g.seen & SEEN_CAR)
                        follow(t);
                    break;
                }
                way = 2;
            }
        }
    }

    /* The junction, the zebra crossings and the holes in the road. */
    at = AT(c);
    if (dir & 2) {
        if (at < 0x26)
            goto go;
        if (at < 0x2E) {
            edge = 0x34;
            nearer = g.zebra_far;
            goto zebra;
        }
        if (at < 0x56)
            goto go;
        v = g.cross + 0x61;
        if (v < at) {
            v += 0x26;
            if (v >= at)
                goto go;
            v += 8;
            if (v < at)
                goto go;
            edge = v + 7;
            nearer = g.zebra_near;
            goto zebra;
        }
    } else {
        if (at < 0x32)
            goto go;
        if (at < 0x3A) {
            edge = 0x39;
            nearer = g.zebra_far;
            goto zebra;
        }
        if (at < 0x68)
            goto go;
        v = g.cross + 0x76;
        if (v < at) {
            v += 0x24;
            if (v >= at)
                goto go;
            v += 8;
            if (v < at)
                goto go;
            edge = v;
            nearer = g.zebra_near;
            goto zebra;
        }
        if ((t->plan & P_TURN) && !(t->fl & F_CHANGE)) {
            t->fl |= F_CHANGE;
            t->fl &= ~F_STEER;
            if (t->plan & P_RIGHT)
                t->fl |= F_STEER;
        }
    }

    /* Who has to stop at the junction? line: 0 before it, 1 at it, 2 after it. */
    edge = dir & 2 ? 0x62 : g.cross + 0x76 - 0x0E;
    if (edge == at)
        n = 1;
    else
        n = (dir & 2 ? edge < at : edge > at) ? 2 : 0;
    stop = 0;
    if (g.lights) {
        if ((t->kind & K_SPECIAL) || !(g.light & 8)) {
            if ((t->plan & P_CROSS) && n == 0)
                stop = 1;
            if ((t->plan & P_CROSS) && (dir & 2) && n == 1)
                stop = 1;
        } else if (n == 0)
            stop = 1;
        else if (n == 1) {
            if (t->speed >= 3)
                stop = 1;
            else {
                t->speed = 0;
                return;
            }
        }
    } else if (g.stop & (dir & 2 ? 0x20 : 1)) {
        if (n == 0)
            stop = 1;
        else if (n == 1) {
            if (!cross_clear(t)) {
                t->speed = 0;
                return;
            }
            t->speed = 2;
            if (!claim(t)) {
                t->speed = 0;
                return;
            }
            g.seen &= ~SEEN_CLOSE;
            drive(t);
            return;
        }
    }
    if (stop) {
        slow_down(t);
        drive(t);
        return;
    }

    /* The turn. */
    if (t->plan & P_HALT) {
halt:
        if (!t->speed || !--t->speed)
            return;
        --t->speed;
        drive(t);
        return;
    }
    if (!(t->plan & P_TURN))
        goto go;
    if (t->speed >= 7)
        t->speed = 6;
    v = g.cross - 4;
    if (dir & 2) {
        v >>= 1;
        if (t->plan & P_RIGHT) {
            if (g.there & 0x80)
                v = 0;
            flag = may & OPEN_RIGHT;
        } else {
            v = 0;
            flag = may & OPEN_LEFT;
        }
        stop = g.exits & 8;
    } else {
        if (t->plan & P_RIGHT) {
            if (!(g.there & 0x80))
                v >>= 1;
            flag = may & OPEN_RIGHT;
        } else
            flag = may & OPEN_LEFT;
        stop = g.exits & 2;
    }
    if (!flag) {
        if (!stop) {
give_up:
            t->plan &= ~P_TURN;
            t->fl &= ~F_CHANGE;
            if ((t->plan & P_RIGHT) && !(t->plan & P_CROSS))
                g.busy &= ~1;
            goto go;
        }
        if ((g.there & 3) != 2)
            v += dir & 2 ? 4 : -4;
    }
    v += 0x67;
    v = dir & 2 ? at - v : v - at;
    if (!v) {
        if (t->sub)
            goto give_up;
        turn_start(t, t->plan & P_RIGHT);
        return;
    }
    if (!claim(t))
        goto halt;
    if (v >= 0xF8) {
        slow_down(t);
        drive(t);
        return;
    }
    goto go;

zebra:
    if (!(nearer & 0x80))
        goto go;
    if ((t->fl & F_CHANGE) && !t->sub)
        t->fl &= ~F_CHANGE;
    if ((uint8_t)(edge - 7) != at) {
        slow_down(t);
        drive(t);
        return;
    }
    if (t->speed < 3) {
        t->speed = 0;
        return;
    }
go:
    to_speed(t);
    drive(t);
}

/* How many lanes there are to look at, before the outer one. */
static uint8_t lanes_to(uint8_t left, uint8_t right, uint8_t lane)
{
    uint8_t n;

    if (right) {
        if (!(g.exits & 1))
            return left;
        n = g.road.right - lane - 1;
    } else {
        if (!(g.exits & 4))
            return left;
        n = lane - g.road.left - 1;
    }
    if (!n)
        return 1;
    return n < left ? n : left;
}

/* Looks across the road for n lanes, and into the side road. Returns how many
 * were left when it found a thing, with its cell and the way to look at it. */
static uint8_t look_across(cell_t c, uint8_t right, uint8_t n, uint8_t limit, uint8_t first, uint8_t *way, cell_t *at)
{
    uint8_t v;

    *way = 0;
    if (first)
        goto next;
    for (;;) {
        v = cell(c);
        if (v) {
            if (v < 0x80 || !(v & 0x40))
                break;
            if ((uint8_t)(n + (right ? 1 : 0)) < limit) {
                if (v >= BESIDE_RIGHT)
                    break;
                *way = right ? 0x81 : 0x80;
                c = side_cell(right, v & 0x1F);
                for (; n; --n) {
                    if (cell(c)) {
                        *at = c;
                        return n;
                    }
                    c = right ? c + 1 : c - 1;
                }
                return 0;
            }
        }
next:
        c = right ? c + 256 : c - 256;
        if (!--n)
            return 0;
    }
    *at = c;
    return n;
}

/* From a place on the road. */
static uint8_t look_lanes(cell_t c, uint8_t left, const thing_t *t, uint8_t *way, cell_t *at)
{
    uint8_t right = !left, n = lanes_to(5, right, LANE(c));

    g.reach = n;
    if ((right ? !(t->fl & F_HALF) : t->fl & F_HALF) && t->sub)
        ++n;
    return look_across(c, right, n, g.reach, 1, way, at);
}

/* From a place on a side road to the road. */
static uint8_t look_in(cell_t c, const thing_t *t, uint8_t out, uint8_t row, uint8_t right, uint8_t *way, cell_t *at)
{
    uint8_t n = t->sub ? 6 : 5, lane;

    for (;;) {
        c = right ? c + 1 : c - 1;
        if (!out--)
            break;
        if (!--n)
            return 0;
        if (cell(c) && n < 5) {
            *way = right ? 0x81 : 0x80;
            *at = c;
            return n;
        }
    }
    lane = right ? g.road.left + 1 : g.road.right - 1;
    if (n >= 6) {
        lane += right ? 1 : -1;
        --n;
    }
    n = lanes_to(n, right, lane);
    return look_across(CELL(lane, row + 100), right, n, g.reach, 0, way, at);
}

/* From a place on a side road, away from the road. */
static uint8_t look_out(cell_t c, uint8_t out, uint8_t right, uint8_t *way, cell_t *at)
{
    uint8_t n;

    for (n = 5;;) {
        c = right ? c + 1 : c - 1;
        if (++out == 12 || !--n)
            return 0;
        if (cell(c)) {
            *way = right ? 0x81 : 0x80;
            *at = c;
            return n;
        }
    }
}

static void meet_across(thing_t *t, uint8_t n, uint8_t way, cell_t at)
{
    g.met = what_is(at, way);
    if (n == 4) {
        g.want = 0;
        if (t->speed >= 3)
            t->speed = 2;
        return;
    }
    if (n >= 2 || (things[g.met].fl & F_STOP))
        follow(t);
}

static void across_go(thing_t *t)
{
    uint8_t in, sub, v, id, under, left;
    cell_t c = CELL(t->lane, t->at);

    if (!t->speed)
        return;
    in = (t->dir & 2 ? ~t->fl : t->fl) & F_HALF;
    v = t->sub;
    if (in) {
        under = v < t->speed;
        sub = v - t->speed;
    } else {
        sub = v + t->speed;
        under = 0;
    }
    if (in ? !under : sub < 8) {
        if (sub && v) {
            t->sub = sub;
            return;
        }
        id = take_off(t, t->fl);
        t->sub = sub;
        if (!put_at(t, id, c)) {
            t->sub = v;
            put_on(t, id);
        }
        return;
    }
    id = take_off(t, t->fl);
    saved = *t;
    side_move(t, sub, under, &c, &left);
    if (left)
        return;
    if (!put_at(t, id, c)) {
        *t = saved;
        put_on(t, id);
    }
}

/* It has to stop within a cell. */
static void across_slow(thing_t *t)
{
    if (t->speed < 2)
        t->speed = g.want ? 1 : 0;
    else {
        if (t->speed >= 4)
            t->speed -= 2;
        --t->speed;
    }
    across_go(t);
}

/* Is the road clear that it comes to? */
static uint8_t road_clear(const thing_t *t)
{
    uint8_t n, k, right = t->fl & F_HALF;
    uint8_t lane = right ? g.road.right - 1 : g.road.left + 1;
    cell_t c;

    n = g.road.lanes * 2;
    if (t->plan & P_TURN)
        n = t->plan & P_RIGHT ? (n >> 1) + 1 : 1;
    for (; n; --n) {
        c = CELL(lane, t->row + 0x7C);
        for (k = 52; k; --k) {
            c = CELL(LANE(c), AT(c) - 1);
            if (cell(c))
                return 0;
        }
        lane += right ? -1 : 1;
    }
    return 1;
}

/* Across the road that we are on. */
static void across(thing_t *t)
{
    uint8_t in, right, way, n, line, v;
    cell_t c = CELL(t->lane, t->at), at;

    right = !(t->dir & 2);
    in = (t->dir & 2 ? ~t->fl : t->fl) & F_HALF;   /* the half that it leaves by */
    if (t->fl & F_SIDE) {
        n = in ? look_out(c, t->out, right, &way, &at) : look_in(c, t, t->out, t->row, right, &way, &at);
        if (n)
            meet_across(t, n, way, at);
        n = in ? look_out(c - 36, t->out, right, &way, &at) : look_in(c - 36, t, t->out, t->row - 3, right, &way, &at);
        if (n)
            meet_across(t, n, way, at);
        if (t->out >= 4 || in)
            goto go;
    } else {
        n = look_lanes(c, !right, t, &way, &at);
        if (n)
            meet_across(t, n, way, at);
        n = look_lanes(c - 3, !right, t, &way, &at);
        if (n)
            meet_across(t, n, way, at);
    }

    line = 0;
    if ((t->fl & F_SIDE) && t->out)
        line = t->out != 1 ? 3 : t->sub < 2 ? 3 : t->sub == 2 ? 2 : 1;
    if (line > 1) {
        if (g.lights) {
            if (g.light & 0x80) {
                if (line == 3)
                    goto slow;
                t->speed = 0;
                return;
            }
            if (t->plan & P_CROSS) {
                if (t->out != 1 || t->sub < 2)
                    goto slow;
            }
        } else if (g.prio & (t->dir & 2 ? 4 : 8)) {
            if (line == 3)
                goto slow;
            t->speed = 0;
            if (!road_clear(t) || !claim(t))
                return;
            t->speed = 1;
            goto slow;
        }
    }
    if (!(t->plan & P_TURN))
        goto go;
    if (g.want >= 4)
        g.want = 4;
    if ((t->plan & P_RIGHT) && !(g.here & 0x80)) {
        if (!claim(t)) {
            g.want = 0;
            goto go;
        }
        if (t->fl & F_SIDE)
            goto go;
        v = t->lane;
        if (t->dir & 2) {
            if (v == 0x61)
                goto slow;
            if (v > 0x61)
                goto go;
        } else {
            if (v == 0x5E)
                goto slow;
            if (v < 0x5E)
                goto go;
        }
        if (t->sub != 4)
            goto slow;
        turn_start(t, 0);
        return;
    }
    if (t->sub != 4 || ((t->fl & F_SIDE) && t->out))
        goto slow;
    turn_start(t, t->fl & F_SIDE);
    return;
slow:
    across_slow(t);
    return;
go:
    to_speed(t);
    across_go(t);
}

/* One of the original's own dice: may a car come in on this lane of this kind of road? */

static void spawn_side(thing_t *t, uint8_t right)
{
    uint8_t n, row, k = g.there & 3;
    cell_t c, c2;

    if (g.in_exits & (right ? 1 : 4))
        return;
    plan_make(t);
    if (!allowed(g.there))
        return;
    t->fl = right ? F_SIDE | F_HALF : F_SIDE;
    if ((t->plan & P_TURN) && !(allow & (t->plan & P_RIGHT ? 2 : 4)))
        return;
    if (k == 3)
        k = 2;
    row = right ? 5 - dice : dice;
    row = (uint8_t)(row - k) * 4 + 5;
    t->row = row;
    c = (right ? 0xFEBB : 0xFD60) + (uint16_t)row * 12;
    set_cell(t, c);
    c2 = right ? c - 1 : c + 1;
    if (!clear4(c, 12) || !clear4(c2, 12))
        return;
    t->sub = 0;
    n = N_THINGS - g.count;
    put_at(t, n, c);
    t->fl |= F_ON;
    t->out = 11;
    t->speed = 1;
}

static void spawn(thing_t *t)
{
    uint8_t r, dir;

    if (g.pass & 0x0A)
        return;
    r = roll();
    if (r & 0x0C)
        return;
    dir = r >> 4 & 3;
    if (t->kind & K_SPECIAL) {
        if ((t->kind & K_GANG) || g.lights || !g.play || (g.pass & 0x1F))
            return;
        dir = 0;
    }
    t->dir = dir;
    if (dir & 1) {
        t->plan = 0;
        spawn_side(t, dir & 2);
        return;
    }
    if (dir) {
        if ((g.in_exits & 2) || (g.out_exits & 0x0D) == 0x0D || !allowed(g.here))
            return;
        t->fl = dice == 3 ? 0x80 : 0xA0;
        t->lane = 0x62 - dice;
        t->at = 6;
        spawn_road(t);
        return;
    }
    t->at = g.cross + 0xC7;
    if ((g.in_exits & 8) || (g.out_exits & 7) == 7)
        return;
    spawn_ahead(t);
}

/* A special car that stands still after our shots gives up. */
static void arrest(thing_t *t)
{
    gang_t *k;
    uint8_t n = 200, who = 0;

    if (t->speed)
        return;
    t->fl |= F_STOP;
    if (!(t->kind & K_SPECIAL))
        return;
    if (t->kind & K_GANG) {
        k = gang_of(t);
        k->fl |= 0x40;
        who = 2;
        if (t->kind & 8)
            gang_warn();
        else {
            who = 1;
            if (!(k->state & 8)) {
                gang_warn();
                n = 50;
            }
        }
    }
    score_add(n);
    say(SAY_SUBMITS, who, 0);
}

static void car_one(thing_t *t)
{
    uint8_t v, may;
    const uint8_t *r;

    if (!(t->fl & F_ON)) {
        spawn(t);
        return;
    }
    if (t->fl & (F_STOP | F_CRASH))
        return;
    if (t->plan & P_HALT)
        arrest(t);
    g.seen = 0;
    if (t->dir & 1) {
        v = t->fl & F_SIDE ? t->row + 100 : t->at;
        v = ((uint8_t)(v - 0x66) >> 2) + 1;
        may = g.there & 3;
        v += may == 3 ? 2 : may;
        may = g.there;
    } else {
        v = t->lane - 0x5C;
        may = g.here;
    }
    r = &W.lane_rules[(uint8_t)(((may << 3) & 0x18) | v) * 2];
    g.want = r[0];
    if (!(t->dir & 1)) {
        if (t->kind & K_SPECIAL)
            g.want = t->plan & P_HALT ? 0 : g.skill[t->kind & K_GANG ? 0 : 1];
        else if (!(g.count & 7))
            g.want = 8;
    }
    may = r[1];
    if ((may & 0x80) && (t->dir & 2))
        may ^= 3;
    if (t->plan & 1)
        turn(t);
    else if (t->dir & 1)
        across(t);
    else
        ahead(t, may);
}

void traffic_pass(void)
{
    thing_t *t = &things[ME + 1];

    for (g.count = N_THINGS - ME - 1; g.count; --g.count)
        car_one(t++);
}
