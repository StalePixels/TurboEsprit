/* The city: the block that we drive in, made from the map at each junction. */
#include "rules.h"

#define NEAR_BLOCK 1             /* the first building in left[] and right[] */
#define FAR_BLOCK 10

/* The original makes the heights of the buildings from the place of a block, so
 * a street always looks the same. Two bits for each of six buildings, 1 to 4. */
static uint8_t mix_x, mix_y;

static void heights(uint8_t *to, int8_t by)
{
    uint8_t n, k;
    uint16_t bits;

    k = mix_x;
    for (n = (mix_x & 7) + 1; n; --n)
        k = k >> 1 | k << 7;
    mix_x = k + 0xAA + (k >> 7);
    k = mix_y;
    for (n = (mix_y & 7) + 1; n; --n)
        k = k << 1 | k >> 7;
    mix_y = k + 0xA5 + (k & 1);
    bits = (uint16_t)mix_y << 8 | mix_x;
    for (n = 6; n; --n) {
        *to = (bits & 3) + 1;
        to += by;
        bits >>= 2;
    }
}

/* A block: from the junction (x, y) to the east or the north of it. first is its
 * first building in left[] and right[]. Returns 1 for a zebra crossing, 2 for
 * a hole in the road. */
static uint8_t block_heights(uint8_t first, uint8_t back)
{
    uint8_t x = g.jx, y = g.jy;

    if (back) {
        if (g.heading & 1)
            --x;
        else
            --y;
    }
    mix_x = x;
    mix_y = y;
    if (g.heading & 2) {
        heights(&W.right[first + 5], -1);
        heights(&W.left[first + 5], -1);
    } else {
        heights(&W.left[first], 1);
        heights(&W.right[first], 1);
    }
    if ((mix_x & 0x12) || g.road.lanes == 1)
        return 0;
    return mix_y & 0x40 ? 2 : 1;
}

/* What the map says about the junction ahead. */
static void junction_read(uint8_t zebra_was)
{
    uint8_t x = g.jx, y = g.jy, a, b, t, e, n, in, out;
    const uint8_t *s;

    e = exits_at(x, y);
    a = road_kind(W.kind_x, x);
    b = road_kind(W.kind_y, y);
    if (g.heading & 1) {
        t = a;
        a = b;
        b = t ^ 4;
    }
    if (g.heading & 2) {
        a ^= 4;
        b ^= 4;
    }
    g.here = a;
    g.there = b;
    for (n = g.heading; n; --n) {
        e <<= 1;
        if (e & 0x10)
            e = (e & ~0x10) | 1;
    }
    g.exits = e;

    n = ((a & 3) << 2 | (b & 3)) << 3 | (e & 15) >> 1;
    n = W.shape_of[n];
    if (e & 1)
        n >>= 4;
    n &= 15;
    if (n == 10)
        n = (((x ^ y) >> 1) ^ g.heading) & 1 ? 2 : 3;
    s = &W.shapes[n * 2];
    g.prio = s[0];
    if ((b & 0x84) == 0x84 && (s[0] & 0x1E))
        g.prio ^= 0x1E;
    g.stop = s[1];
    if ((a & 0x84) == 0x84 && (s[1] & 0x33))
        g.stop ^= 0x33;
    g.lights = n == 1;

    if (g.kind_was != a) {
        g.kind_was = a;
        g.lanes_was = g.road.lanes;
        n = a & 3;
        g.road = W.layouts[n == 3 ? 2 : n];
    }
    n = b & 3;
    if (n == 3)
        n = 2;
    g.cross_was = g.cross;
    g.cross = W.widths[n].cross;
    g.cross_lanes = W.widths[n].lanes;

    g.zebra_near = block_heights(NEAR_BLOCK, !(g.heading & 2));
    if (g.zebra_near == 1 && g.moved == 2)
        g.zebra_near |= zebra_was & 0x80;
    g.zebra_far = block_heights(FAR_BLOCK, g.heading & 2);

    in = out = g.exits;
    if (b & 0x80) {             /* a street of one way */
        if (b & 4) {
            in |= 4;
            out |= 1;
        } else {
            in |= 1;
            out |= 4;
        }
    }
    if (a & 0x80) {
        if (a & 4) {
            in |= 8;
            out |= 2;
        } else {
            in |= 2;
            out |= 8;
        }
    }
    g.in_exits = in;
    g.out_exits = out;
}

/* A corner of the junction: a lamp or a traffic light, and a sign, on each side
 * of the side road. */
static void corner(cell_t c, uint8_t post, uint8_t sign)
{
    uint16_t over = (uint16_t)(uint8_t)(g.cross - 2) * 12;
    int8_t by = c < SIDE_RIGHT ? -1 : 1;
    uint8_t farther = (g.heading + 1) & 2;

    if (farther)
        c += over;
    cell(c) = post;
    c += by * 6;
    cell(c) = sign;
    c += farther ? -over : over;
    c -= by * 5;
    cell(c) = 5;
    c -= by;
    cell(c) = post;
}

/* A zebra crossing or a hole in the road, and the lamps along the block. */
static void block_things(uint8_t at, uint8_t what)
{
    cell_t l = CELL(g.road.left, at), r = CELL(g.road.right, at), c;
    uint8_t n;

    if (what & 1) {
        cell(r + 0x2C) = 6;
        cell(l + 0x30) = 6;
    }
    if (what & 2) {
        c = (g.heading & 2 ? l + 256 : r - 256) + 0x32;
        if (g.road.lanes & 1) {
            cell(c) = 11;
            cell(c + 5) = 10;
            cell(c - 5) = 10;
        } else {
            cell(c) = 8;
            for (n = 1; n < 6; ++n)
                cell(c - n) = C_BODY;
            cell(c - 6) = 10;
        }
    }
    if (!(g.heading & 2)) {
        c = l;
        l = r;
        r = c;
    }
    c = l + 2;
    cell(c) = 4;
    for (n = 4; n; --n) {
        c += 24;
        cell(c) = 4;
    }
    if (g.road.lanes == 1)
        return;
    c = r + 14;
    cell(c) = 4;
    for (n = 3; n; --n) {
        c += 24;
        cell(c) = 4;
    }
}

static void mouth(uint8_t lane, uint8_t v)
{
    uint8_t n;
    cell_t c = CELL(lane, 100);

    for (n = g.cross; n; --n) {
        cell(c) = v++;
        ++c;
    }
}

/* Where a narrow street crosses a road of two lanes, one of its two sides is
 * closed. The place says which. That is where the garages are. */
static void one_sided(void)
{
    cell_t c;

    g.busy &= 0x7F;
    if ((g.exits & 15) != 5 || g.road.lanes != 2 || g.cross_lanes != 1)
        return;
    g.busy |= 0x80;
    g.swap = (((g.jx ^ g.jy) >> 1) ^ g.heading) & 2;
    g.exits = g.swap ? 1 : 4;
    g.prio = 0;
    c = g.swap ? SIDE_LEFT + 59 : SIDE_RIGHT + 61;
    cell(c) = 9;                /* the pumps of a garage */
    c += 36;
    cell(c) = 9;
}

static void board_clear(void)
{
    uint16_t n;

    for (n = ROAD; n < OVER; ++n)
        cell(n) = 0;
    n = SIDES;
    do
        cell(n) = 0;
    while (++n);
}

void board_make(void)
{
    uint8_t post, sign;

    board_clear();
    one_sided();
    if (!(g.busy & 0x80)) {
        post = g.lights ? 7 : 0;
        sign = g.cross_lanes == 1 ? 0 : 5;
        corner(SIDE_LEFT + 12, post, sign);
        corner(SIDE_RIGHT + 12, post, sign);
    }
    if (!(g.exits & 2))
        block_things(0, g.zebra_far);
    if (!(g.exits & 8))
        block_things(g.cross + 100, g.zebra_near);
    if (!(g.exits & 1))
        mouth(g.road.right, 0xE0);
    if (!(g.exits & 4))
        mouth(g.road.left, 0xC0);
}

/* The things that come along when we go to another block. */
static void place_walker(thing_t *t, uint8_t id)
{
    if ((t->fl & F_ON) && !put_walker(CELL(t->lane, t->at), id))
        t->fl &= ~F_ON;
}

static void drop(thing_t *t)
{
    if ((t->kind & (K_SPECIAL | K_GANG)) == (K_SPECIAL | K_GANG))
        gang_lost(t);
}

/* Straight on or back. Returns 0 when the thing is not to be put on the board. */
static uint8_t carry_ahead(thing_t *t, uint8_t car)
{
    uint8_t at;

    if (t->fl & F_ON) {
        t->fl &= ~F_ON;
        if (!(t->fl & F_SIDE)) {
            at = t->at;
            if (at < 100) {
                t->at = at + 100 + g.cross;
                t->fl |= F_ON;
                if (car) {
                    t->plan = 0;
                    plan_make(t);
                }
                return 1;
            }
        }
        drop(t);
    }
    if (!car || (t->kind & K_SPECIAL))
        return 1;
    t->dir = 0;
    t->at = (g.seed >> 8 & 0x1F) + 60;
    if (g.out_exits & 2)
        return 1;
    spawn_ahead(t);
    t->speed = 0;
    return 0;
}

static uint8_t carry_back(thing_t *t, uint8_t car)
{
    uint8_t at;

    if (!(t->fl & F_ON))
        return 1;
    t->fl &= ~F_ON;
    if (!(t->fl & F_SIDE)) {
        at = t->at - g.cross_was;
        if (t->at >= g.cross_was && at >= 0x69) {
            t->at = at - 0x69 + 5;
            t->fl |= F_ON;
            if (car) {
                t->plan = 0;
                plan_make(t);
            }
            return 1;
        }
    }
    drop(t);
    return 1;
}

/* To the lane that it is nearest to. */
static void in_lane(thing_t *t)
{
    uint8_t sub = t->sub;

    t->fl &= ~F_CHANGE;
    t->sub = 0;
    if (sub < 4)
        return;
    if (t->fl & F_HALF) {
        if (--t->lane == 0x5F)
            t->fl &= ~F_HALF;
    } else if (++t->lane == 0x60)
        t->fl |= F_HALF;
}

/* The board turns by a quarter: what was along the road is now across it. */
static uint8_t carry_turn(thing_t *t, uint8_t car)
{
    uint8_t cars = car ? 3 : 0, pos, width, v, w, right, back, sub, n, out, lane, old;
    uint16_t sum;
    int8_t s;
    cell_t c;

    if (!(t->fl & F_ON))
        return 1;
    saved = *t;
    if (car && t != &me && !(t->dir & 1) && !(t->plan & 1))
        in_lane(t);
    width = g.cross_was;
    if (t->fl & F_SIDE) {
        --width;
        pos = t->row;
    } else {
        width += 0xC7;
        pos = t->at;
    }
    sum = (uint8_t)(pos - cars) + pos;
    v = (uint8_t)sum - width;
    right = 0;
    if (!(sum >> 8) && (uint8_t)sum < width) {
        v = -v;
        right = 1;
    }
    right ^= g.moved;
    n = v >> 3;
    s = 4 - (v & 7);
    if (car && s < 0) {
        s += 8;
        ++n;
    }
    sub = s;
    lane = n < g.road.lanes ? n : g.road.lanes;
    lane = right & 1 ? lane + 0x60 : 0x5F - lane;
    old = t->lane;
    t->lane = lane;
    back = 0;
    if (t->fl & F_SIDE) {
        t->fl &= ~F_SIDE;
        out = g.lanes_was + t->out;
        if (!(t->fl & F_HALF))
            back = 1;
    } else if (old >= 0x60)
        out = old - 0x60;
    else {
        out = 0x5F - old;
        back = 1;
    }
    back ^= g.moved & 1;
    out = (out + 1) * 8 - t->sub;
    t->sub = sub;
    if (out < 4) {
        out = 4 - out;
        back ^= 1;
    } else
        out -= 4;
    w = g.cross + 0xC8;
    if (back)
        w = (uint16_t)(w - out) >> 1 | (w < out ? 0x80 : 0);
    else
        w = (uint16_t)(w + out) >> 1;
    w += cars >> 1;
    t->at = w;
    v = cell(CELL(lane, w));
    if (v & 0x80) {
        n -= g.road.lanes;
        if (!(v & 0x40) || n >= 12) {
            *t = saved;
            t->fl &= ~F_ON;
            drop(t);
            return 1;
        }
        t->row = w - 100;
        t->out = n;
        c = side_cell(right & 1, t->row);
        set_cell(t, right & 1 ? c + n : c - n);
        t->fl |= F_SIDE;
    }
    if (right & 1)
        t->fl |= F_HALF;
    else
        t->fl &= ~F_HALF;
    t->dir = (t->dir & 0xFC) | ((t->dir + (g.moved & 1 ? -1 : 1)) & 3);
    if (t != &me)
        return 1;
    if (t->fl & F_SIDE) {
        t->fl &= ~F_SIDE;
        t->lane = outer_lane(t);
        t->at = t->row + 100;
    }
    in_lane(t);
    if (t->lane == g.road.left)
        ++t->lane;
    else if (t->lane == g.road.right)
        --t->lane;
    return 1;
}

/* We have turned round in the street. */
static uint8_t carry_round(thing_t *t, uint8_t car)
{
    uint8_t at, v;
    cell_t c;

    t->dir = ((t->dir + 2) & 3) | (t->dir & 0x0C);
    t->fl ^= F_HALF;
    at = t->fl & F_SIDE ? t->row + 100 : t->at;
    v = g.cross + 0xC7 + (car ? 3 : 0) - at;
    if (t->fl & F_SIDE) {
        v = v < 100 ? 0 : v - 100;
        while (v >= g.cross)
            --v;
        t->row = v;
        c = side_cell(t->fl & F_HALF, v);
        set_cell(t, t->fl & F_HALF ? c + t->out : c - t->out);
    } else {
        if (!car && (at == 0x2E || (uint8_t)(at - g.cross) == 0x92))
            t->fl &= ~F_ON;
        t->at = v;
        t->lane = 0xBF - t->lane;
    }
    if (t != &me)
        return 1;
    me_off();
    me_settle();
    return 0;
}

static void carry_all(void)
{
    uint8_t id, car, ok;
    thing_t *t = things;

    if (!(g.alert & ALERT_TEXT))
        say(SAY_VIEW, 0, 0);
    if (g.moved == 2)
        g.busy &= ~1;
    for (id = 1; id < N_THINGS; ++id) {
        ++t;
        if (id == N_WALKERS + 1) {
            id = ME;
            t = &me;
        }
        car = id >= ME;
        g.count = N_THINGS - id;
        if (g.moved & 4)
            ok = carry_round(t, car);
        else if (g.moved == 2)
            ok = carry_ahead(t, car);
        else if (g.moved == 3)
            ok = carry_back(t, car);
        else
            ok = carry_turn(t, car);
        if (!car)
            place_walker(t, id);
        else if (ok && (t->fl & F_ON) && !put_on(t, id)) {
            drop(t);
            t->fl &= ~F_ON;
        }
    }
    gang_enter();
}

/* A new block: g.jx, g.jy and g.heading are set, ox and oy too. */
void block_make(void)
{
    uint8_t at, was = g.zebra_far;

    g.zebra_far = g.zebra_near = 0;
    junction_read(was);
    board_make();
    carry_all();
    me.fl |= F_ON;
    at = me.fl & F_SIDE ? me.row + 100 : me.at;
    g.view_end = CELL(0x5C, at - 58 + (uint8_t)g.scroll);
    g.along = g.cross + 0xC7 - g.road.trim2 + g.road.trim1 - at;
}

static void block_next(uint8_t dir, uint8_t moved)
{
    g.moved = moved;
    g.ox = g.jx;
    g.oy = g.jy;
    step(dir, &g.jx, &g.jy);
    block_make();
}

/* The road moves under us by g.scroll cells. */
void scroll_pass(void)
{
    g.along += (uint8_t)g.scroll;
    if (g.along >= g.cross && (uint8_t)(g.along - g.cross) >= 0x7B)
        block_next(g.heading, 2);
    if (g.along < 10)
        block_next(g.heading ^ 2, 3);
    g.view_end -= g.scroll;
}

/* The lights: the bits of a phase say who has to stop. */
void lights_set(uint8_t v)
{
    g.light = g.heading & 1 ? v >> 4 | v << 4 : v;
}

void lights_next(void)
{
    if (W.phases[g.light_at] & 0x80)
        g.light_at = 0;
    g.light_time = W.phases[g.light_at++];
    g.light_next = W.phases[g.light_at++];
    lights_set(g.light_next);
}
