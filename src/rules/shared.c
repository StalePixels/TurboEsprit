/* What the cars, the streets and the gang share. In main memory, because the
 * rules are in two banks: car, engine, game, gang and road in one, traffic and
 * walkers in the other. */
#include "rules.h"

uint8_t allow, dice;

void step(uint8_t dir, uint8_t *x, uint8_t *y)
{
    if (dir & 1)
        *x += dir & 2 ? -1 : 1;
    else
        *y += dir & 2 ? -1 : 1;
}

uint8_t road_kind(const uint8_t *table, uint8_t n)
{
    return n < 32 ? table[n] : 0;
}

/* The bits of the map at a junction: 1 a road north of it, 8 a road east. */
static uint8_t map_at(uint8_t x, uint8_t y)
{
    uint8_t v;

    if ((x | y) & 0xE0) {
        if (!(x & 0xE0))
            return W.edge_x == x ? 0x10 : 0xFF;
        return W.edge_y == y ? 0x01 : 0xFF;
    }
    v = W.map[(uint8_t)(y >> 2 << 5) | x];
    return v >> (y & 3);
}

/* The ways that are closed, seen from the south: 1 right, 2 up, 4 left, 8 down. */
uint8_t exits_at(uint8_t x, uint8_t y)
{
    uint8_t v = map_at(x, y), e = 0;

    if (v & 1)
        e |= 2;
    if (v & 0x10)
        e |= 1;
    if (map_at(x - 1, y) & 0x10)
        e |= 4;
    if (map_at(x, y - 1) & 1)
        e |= 8;
    return e;
}

/* The place in the city of a thing on the board. */
void gang_place(const thing_t *t, gang_t *out)
{
    uint8_t at, turn = 0, x, y, x2, y2, h, w;

    if (t->dir & 1) {
        at = t->fl & F_SIDE ? t->out : 0;
        at = (at + 1) * 4;
        if (t->fl & F_HALF)
            at = 100 - at;
        else
            turn = 2;
    } else {
        at = t->fl & F_SIDE ? t->row + 100 : t->at;
        if (at >= 100) {
            turn = 2;
            at -= 100;
            w = t->fl & F_ON ? g.cross : g.cross_was;
            at = at < w ? 0 : at - w;
            if (at >= 100)
                at = 99;
        }
    }
    if (!(t->dir & 2))
        at = 100 - at;
    out->at = at;
    h = (g.heading + t->dir) & 3;
    out->fl = h;
    if (t->fl & F_ON) {
        x = g.jx;
        y = g.jy;
    } else {
        x = g.ox;
        y = g.oy;
    }
    x2 = x;
    y2 = y;
    if ((t->dir ^ turn) & 2) {
        step(h ^ 2, &x2, &y2);
        out->x = x2;
        out->y = y2;
        out->nx = x;
        out->ny = y;
    } else {
        step(h, &x2, &y2);
        out->x = x;
        out->y = y;
        out->nx = x2;
        out->ny = y2;
    }
}

void score_add(uint8_t n)
{
    g.score += n;
    sound(SND_POINTS);
}

void penalty_add(uint8_t n)
{
    g.penalty += n;
    sound(SND_POINTS);
}

/* The crossing is free again. */
void walker_gone(const thing_t *t)
{
    if (t->at == 0x2E)
        g.zebra_far &= 0x7F;
    else if ((uint8_t)(t->at - g.cross) == 0x92)
        g.zebra_near &= 0x7F;
}

gang_t *gang_of(const thing_t *t)
{
    if (t->kind & 8)
        return &gang[0];
    return t->kind & 0x10 ? &gang[2] : &gang[1];
}

/* Now they know: each one goes home. */
void gang_warn(void)
{
    gang_t *k;

    for (k = gang; k < gang + 3; ++k)
        k->state = (k->state | S_HOME) & ~S_MEETS;
}

/* A gang car drives off the board. */
void gang_left(thing_t *t)
{
    gang_t *k;

    if ((t->kind & (K_SPECIAL | K_GANG)) != (K_SPECIAL | K_GANG))
        return;
    k = gang_of(t);
    if (k->fl & G_BEATEN)
        k->fl |= G_GONE;
    if (k->fl & G_GONE)
        return;
    k->fl = (g.heading + t->dir) & 3;
    k->x = k->nx = g.jx;
    k->y = k->ny = g.jy;
    step(k->fl, &k->nx, &k->ny);
    k->at = 100;
    if (t->fl & F_SIDE) {
        k->at = (t->out + 1) * 4;
        k->fl |= G_NEAR;
    }
}

/* A thing has left the scene. */
void gone(thing_t *t)
{
    t->fl &= ~F_ON;
    gang_left(t);
}

uint8_t allowed(uint8_t kind)
{
    next_seed();
    dice = g.seed & 3;
    allow = W.allow[(kind & 3) * 4 + dice];
    return !(allow & 1);
}

/* Where it will turn at the junction. */
void plan_make(thing_t *t)
{
    uint8_t e = g.out_exits, n, s = g.seed, plan = 0;

    for (n = t->dir; n; --n) {
        e <<= 1;
        if (e & 0x10)
            e = (e & ~0x10) | 1;
    }
    /* e: 1 right, 2 ahead, 4 left, when it cannot go there. */
    if (!(s & 4)) {
        if (e & 2) {
            if (!(s & 8)) {
                plan = 0xD0;
                if (e & 1)
                    plan = e & 4 ? P_HALT : P_TURN;
            } else {
                plan = P_TURN;
                if (e & 4)
                    plan = e & 1 ? P_HALT : 0xD0;
            }
        }
    } else if (!(s & 8)) {
        plan = P_TURN;
        if (e & 4) {
            plan = 0xD0;
            if (e & 1)
                plan = e & 2 ? P_HALT : 0;
        }
    } else {
        plan = 0xD0;
        if (e & 1) {
            plan = P_TURN;
            if (e & 4)
                plan = e & 2 ? P_HALT : 0;
        }
    }
    t->plan = plan;
}

/* It comes in on the road, at t->at. */
void spawn_road(thing_t *t)
{
    uint8_t id = N_THINGS - g.count;
    cell_t c = CELL(t->lane, t->at);

    if (!clear4(c, 1))
        return;
    t->sub = 0;
    put_on(t, id);
    t->plan = 0;
    t->fl |= F_ON;
    t->speed = 3;
    if (t->kind & K_SPECIAL) {
        say(SAY_CLOSING, 0, 0);
        t->speed = me.speed + 1;
    }
    plan_make(t);
}

void spawn_ahead(thing_t *t)
{
    if (!allowed(g.here))
        return;
    t->fl = dice == 3 ? F_HALF : 0;
    t->lane = dice + 0x5D;
    if (t->kind & K_SPECIAL) {
        if (me.fl & F_SIDE)
            return;
        if (me.at < 0x8C)
            return;
        t->at = me.at + 6;
        t->lane = me.lane;
        if (t->lane == g.road.left || t->lane >= 0x60)
            return;
    }
    spawn_road(t);
}

/* A car on a side road goes in or out by eighths. under: past the end of its cell. */
void side_move(thing_t *t, uint8_t sub, uint8_t under, cell_t *c, uint8_t *left)
{
    uint8_t half = t->fl & F_HALF, lane, two;

    t->sub = sub & 7;
    *left = 0;
    if (t->fl & F_SIDE) {
        if (under) {
            if (++t->out == 12) {
                *left = 1;
                gone(t);
                return;
            }
            *c += half ? 1 : -1;
        } else if (t->out) {
            --t->out;
            *c += half ? -1 : 1;
        } else {
            t->fl &= ~F_SIDE;
            *c = CELL(half ? g.road.right - 1 : g.road.left + 1, t->row + 100);
        }
        set_cell(t, *c);
        return;
    }
    lane = LANE(*c);
    if (under)
        lane += half ? 1 : -1;
    else {
        two = 0;
        if (lane == (half ? 0x60 : 0x5F)) {
            t->fl ^= F_HALF;
            t->sub = -t->sub & 7;
            two = t->sub != 0;
        }
        if (half)
            lane -= two + 1;
        else
            lane += two + 1;
    }
    t->lane = lane;
    *c = CELL(lane, AT(*c));
    if (is_mouth(cell(*c))) {
        t->fl |= F_SIDE;
        to_side(t);
        *c = CELL(t->lane, t->at);
    }
}
