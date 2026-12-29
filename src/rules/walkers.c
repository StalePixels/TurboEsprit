/* People on the pavements. They go round corners, and over a zebra crossing. */
#include "rules.h"

static uint8_t id;

static void put_or_back(thing_t *t, cell_t c)
{
    set_cell(t, c);
    if (put_walker(c, id))
        return;
    *t = saved;
    t->dir ^= 2;
    put_walker(CELL(t->lane, t->at), id);
}

/* At the edge of the pavement: across the road. */
static void face_road(thing_t *t)
{
    t->dir = saved.fl & F_HALF ? 3 : 1;
}

static uint8_t at_zebra(thing_t *t, uint8_t *zebra)
{
    if ((*zebra & 0x80) || !(*zebra & 1))
        return 0;
    *zebra |= 0x80;
    t->plan = 15;
    face_road(t);
    return 1;
}

static void along_road(thing_t *t, cell_t c)
{
    uint8_t at = AT(c);

    off_walker(c, id);
    if (t->dir & 2 ? ++at == (uint8_t)(g.cross + 0xC8) : !--at) {
        t->fl &= ~F_ON;
        return;
    }
    c = CELL(LANE(c), at);
    set_cell(t, c);
    if (is_mouth(cell(c))) {
        to_side(t);
        t->fl |= F_SIDE;
        c = CELL(t->lane, t->at);
        if (!put_walker(c, id)) {
            put_or_back(t, c);
            return;
        }
        if (!(g.busy & 0x80))
            t->dir = t->fl & F_HALF ? 1 : 3;
        return;
    }
    if (!put_walker(c, id)) {
        put_or_back(t, c);
        return;
    }
    if (at == 0x2E && at_zebra(t, &g.zebra_far))
        return;
    if (at == (uint8_t)(g.cross + 0x92) && at_zebra(t, &g.zebra_near))
        return;
    if (t->dir & 2) {
        if (at == (uint8_t)(g.cross + 0x63) && (g.exits & 8))
            face_road(t);
    } else if (at == 100 && (g.exits & 2))
        face_road(t);
}

static void next_lane(thing_t *t, cell_t c, uint8_t sub)
{
    t->sub = sub;
    off_walker(c, id);
    c = t->dir & 2 ? c - 256 : c + 256;
    t->lane = LANE(c);
    if (is_mouth(cell(c))) {
        t->fl |= F_SIDE;
        to_side(t);
        c = CELL(t->lane, t->at);
    }
    if (!put_walker(c, id)) {
        put_or_back(t, c);
        return;
    }
    if (sub != 0xFD)
        return;
    if (t->dir & 2) {
        if (LANE(c) == 0x5F) {
            t->sub = 3;
            t->fl &= ~F_HALF;
        }
    } else if (LANE(c) == 0x60) {
        t->sub = 3;
        t->fl |= F_HALF;
    }
}

static void across_road(thing_t *t, cell_t c)
{
    if (t->plan) {
        --t->plan;
        t->dir &= 3;
        return;
    }
    if (!((t->dir & 2 ? ~t->fl : t->fl) & F_HALF)) {
        if (++t->sub == 5)
            next_lane(t, c, 0xFD);
        return;
    }
    --t->sub;
    if (t->sub == 0xFC)
        next_lane(t, c, 4);
    if (t->sub != 1 || outer_lane(t) != t->lane)
        return;
    if (t->at == 100)
        t->dir = 2;
    else if (t->at == (uint8_t)(g.cross + 0x63))
        t->dir = 0;
    else {
        if (t->at == 0x2E)
            g.zebra_far &= 0x7F;
        else
            g.zebra_near &= 0x7F;
        t->dir = roll() & 2;
    }
}

/* On a side road, along it. */
static void side_along(thing_t *t, cell_t c)
{
    uint8_t half = t->fl & F_HALF;

    if (!((t->dir & 2 ? 1 : 0) ^ (half ? 0 : 1))) {
        if (--t->sub != 0xFC)
            return;
        t->sub = 4;
        off_walker(c, id);
        if (++t->out == 12) {
            t->fl &= ~F_ON;
            return;
        }
        put_or_back(t, half ? c + 1 : c - 1);
        return;
    }
    ++t->sub;
    if (t->sub == 2) {
        /* The corner. */
        if (t->out)
            return;
        if (t->row) {
            if (g.exits & 8)
                return;
        } else if (g.exits & 2)
            return;
        off_walker(c, id);
        c = CELL(half ? g.road.right : g.road.left, t->row ? t->row + 0x65 : 0x63);
        t->dir = t->row ? 2 : 0;
        t->sub = 1;
        t->fl &= ~F_SIDE;
    } else {
        if (t->sub != 5)
            return;
        t->sub = 0xFD;
        off_walker(c, id);
        c = half ? c - 1 : c + 1;
        if (--t->out & 0x80) {
            c = CELL(half ? g.road.right - 1 : g.road.left + 1, t->row + 100);
            t->fl &= ~F_SIDE;
        }
    }
    put_or_back(t, c);
}

/* On a side road, over it. */
static void side_over(thing_t *t, cell_t c)
{
    uint8_t at;

    off_walker(c, id);
    if (t->dir & 2) {
        c += 12;
        if (++t->row != g.cross) {
            put_or_back(t, c);
            return;
        }
        at = g.cross + 100;
    } else {
        c -= 12;
        if (!(--t->row & 0x80)) {
            put_or_back(t, c);
            return;
        }
        at = 0x63;
    }
    t->fl &= ~F_SIDE;
    put_or_back(t, CELL(outer_lane(t), at));
}

static void spawn(thing_t *t)
{
    uint8_t r = roll(), n = r & 3, fl;
    cell_t c;

    if ((uint8_t)(g.exits << n) & 8)
        return;
    t->dir = n;
    t->sub = 1;
    if (!(n & 1)) {
        t->fl = r & 4 ? F_ON | F_HALF : F_ON;
        t->lane = r & 4 ? g.road.right : g.road.left;
        t->at = n & 2 ? 1 : g.cross + 0xC7;
        return;
    }
    fl = F_ON | F_SIDE;
    c = 0xFD60;
    if (n & 2) {
        fl |= F_HALF;
        c = 0xFEBB;
    }
    t->fl = fl;
    t->row = r & 4 ? g.cross - 1 : 0;
    set_cell(t, c + (uint16_t)t->row * 12);
    t->out = 11;
}

void walkers_pass(void)
{
    thing_t *t = &things[1];
    cell_t c;

    for (id = 1; id <= N_WALKERS; ++id, ++t) {
        saved = *t;
        if (!(t->fl & F_ON)) {
            spawn(t);
            continue;
        }
        c = CELL(t->lane, t->at);
        t->dir = (t->dir + 4) & 7;
        if (t->fl & F_SIDE) {
            if (t->dir & 1)
                side_along(t, c);
            else if (t->dir & 4)
                side_over(t, c);
        } else if (t->dir & 1)
            across_road(t, c);
        else if (t->dir & 4)
            along_road(t, c);
    }
}
