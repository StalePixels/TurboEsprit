/* The gang: a car with money meets the cars with the drugs somewhere in the
 * city. gang[0] is the armoured car, gang[1] and gang[2] bring the drugs. */
#include "rules.h"

static thing_t *thing_of(const gang_t *k)
{
    return &things[ME + 2 + (k - gang)];
}

/* A gang car leaves the board while we go to another block. */
void gang_lost(thing_t *t)
{
    gang_t *k = gang_of(t);

    if (k->fl & G_BEATEN)
        k->fl |= G_GONE;
    if (!(k->fl & G_GONE))
        gang_place(t, k);
}

/* Puts a gang car on the board when it comes to our junction. */
static void enter(gang_t *k)
{
    thing_t *t = thing_of(k), *o;
    uint8_t second = 0, fl = F_ON, at = k->at, lane, id = t - things, kind, ink;
    cell_t c;

    k->fl &= 3;
    if (k->x != g.jx || k->y != g.jy) {
        if (k->nx != g.jx || k->ny != g.jy)
            return;
        second = 1;
    }
    k->fl |= G_NEAR;
    t->dir = (k->fl - g.heading) & 3;
    t->sub = 0;
    if (!(t->dir & 1)) {
        lane = 0x5F;
        if (t->dir & 2) {
            ++lane;
            second ^= 1;
            at = 100 - at;
            fl |= F_HALF;
        }
        t->fl = fl;
        at = 100 - at;
        if (second)
            at += g.cross + 100;
        c = CELL(lane, at);
        set_cell(t, c);
    } else {
        fl |= F_SIDE;
        if (t->dir & 2)
            t->row = g.cross - 3;
        else {
            t->row = 5;
            second ^= 1;
            at = 100 - at;
        }
        if (second) {
            at = 100 - at;
            fl |= F_HALF;
        }
        if (at >= 0x30)
            return;
        t->fl = fl;
        t->out = at >> 2;
        c = side_cell(fl & F_HALF, t->row);
        c = fl & F_HALF ? c + t->out : c - t->out;
        set_cell(t, c);
    }
    plan_make(t);
    if (!put_at(t, id, c)) {
        /* It takes the place of an ordinary car. */
        o = &things[thing_blocking(t)];
        if ((o->kind & K_SPECIAL) || o->pic != 0x10) {
            t->fl &= ~F_ON;
            return;
        }
        kind = t->kind;
        ink = t->ink;
        *t = *o;
        o->fl &= ~F_ON;
        t->kind = kind;
        t->ink = ink;
        cell(CELL(t->lane, t->at)) = id;
    }
    k->fl |= G_ARRIVED;
    if ((k->state & (S_DRUGS | S_MEETS)) == (S_DRUGS | S_MEETS)) {
        k->state &= ~S_MEETS;
        gang[0].state &= ~S_MEETS;
    }
}

thing_t *entered;

void gang_enter(void)
{
    gang_t *k;

    entered = 0;
    for (k = gang; k < gang + 3; ++k)
        if (!(k->fl & (G_GONE | G_ARRIVED))) {
            entered = thing_of(k);
            enter(k);
        }
}

/* One of the roads into the city. */
static uint8_t random_gate(uint8_t *x, uint8_t *y)
{
    uint8_t h, v;

    next_seed();
    h = g.seed >> 8 & 3;
    v = h & 2 ? 0x1F : 0;
    if (h & 1) {
        *x = v;
        *y = W.edge_y;
    } else {
        *y = v;
        *x = W.edge_x;
    }
    return h;
}

static uint8_t who_is(const gang_t *k)
{
    return k->state & S_DRUGS ? 1 : 2;
}

static void send(gang_t *k)
{
    k->fl = random_gate(&k->x, &k->y);
    k->nx = k->x;
    k->ny = k->y;
    k->skill = g.skill[3];
    k->at = 0x5E;
    k->state &= 0x81;
    say(SAY_SEEN, who_is(k), k->fl & 1 ? k->y | 0x80 : k->x);
}

/* The best way to a junction, some junctions ahead. */
static uint8_t goal_x, goal_y, depth;
static uint8_t best_meet, best_far, best_deep, best_way, first_way;

static uint8_t far_from(uint8_t a, uint8_t b)
{
    int8_t d = a - b;

    return d < 0 ? -d : d;
}

static void search(uint8_t x, uint8_t y, uint8_t from, uint8_t deep, uint8_t meets)
{
    uint8_t e = exits_at(x, y), k, n, way, x2, y2, m, d;

    k = road_kind(W.kind_x, x);
    if (k & 0x80)
        e |= k & 4 ? 2 : 8;
    k = road_kind(W.kind_y, y);
    if (k & 0x80)
        e |= k & 4 ? 1 : 4;
    e |= 8 >> from;
    ++deep;
    way = 1;
    for (n = 1; n < 16; n <<= 1) {
        if (!(e & n)) {
            if (deep == 1)
                first_way = way;
            x2 = x;
            y2 = y;
            step(way, &x2, &y2);
            m = meets;
            d = 0;
            if (x2 != goal_x || y2 != goal_y) {
                if (x2 == g.jx && y2 == g.jy)
                    ++m;
                if (deep != depth) {
                    search(x2, y2, way, deep, m);
                    goto next;
                }
                d = far_from(goal_x, x2) + far_from(goal_y, y2);
            }
            if (m < best_meet || (m == best_meet && (d < best_far || (d == best_far && deep <= best_deep)))) {
                best_meet = m;
                best_far = d;
                best_deep = deep;
                best_way = first_way;
            }
        }
next:
        way = (way - 1) & 3;
    }
}

static void go_on(gang_t *k, uint8_t how_deep)
{
    uint8_t way;

    depth = how_deep;
    k->x = k->nx;
    k->y = k->ny;
    best_meet = best_far = best_deep = best_way = 0xFF;
    search(k->x, k->y, k->fl & 3, 0, 0);
    way = best_way & 0x80 ? (k->fl & 3) ^ 2 : best_way;
    k->fl = way;
    step(way, &k->nx, &k->ny);
    enter(k);
}

static void finish(gang_t *k, uint8_t what)
{
    k->fl |= G_GONE;
    say(what, who_is(k), 0);
}

static void one(gang_t *k)
{
    uint8_t v, n, there;
    gang_t *o;

    if (k->fl & G_GONE) {
        if (!(k->state & S_DRUGS) || (g.pass & 7) || --g.send_time)
            return;
        g.send_time = 0x40;
        if ((gang[0].fl & (G_GONE | G_BEATEN)) || (gang[0].state & S_HOME) || (W.homes[g.next_home] & 0x80))
            return;
        k->hx = W.homes[g.next_home++];
        k->hy = W.homes[g.next_home++];
        send(k);
        return;
    }
    if (k->fl & G_ARRIVED)
        return;
    if ((k->nx | k->ny) & 0xE0) {
        finish(k, SAY_ESCAPED);
        return;
    }
    if ((k->state & (S_DRUGS | S_MEETS)) != (S_DRUGS | S_MEETS)) {
        v = g.skill[2];
        for (n = (g.pass & 3) + 1; n; --n)
            v = v >> 1 | v << 7;
        k->at += (v & 1) + 1;
        if (k->at >= 0x5F)
            goto junction;
    }
    if (k->fl & G_NEAR)
        enter(k);
    return;

junction:
    k->at = 5;
    goal_x = g.meet_x;
    goal_y = g.meet_y;
    if (k->state & S_HOME) {
        goal_x = k->hx;
        goal_y = k->hy;
    }
    there = goal_x == k->nx && goal_y == k->ny;
    if (k->state & S_HOME) {
        if (there)
            finish(k, k->state & S_DRUGS ? SAY_HIDING : SAY_ESCAPED);
        else
            go_on(k, 3);
        return;
    }
    if (k->state & S_DRUGS) {
        if (!there || (gang[0].state & S_MEETS)) {
            go_on(k, 5);
            return;
        }
        gang[0].state |= S_MEETS;
        k->state |= S_MEETS;
        k->at = 100;
        return;
    }
    if (!there) {
        go_on(k, k->state & S_MEETS ? 5 : 2);
        return;
    }
    if (k->state & S_MEETS) {
        o = gang[1].state & S_MEETS ? &gang[1] : &gang[2];
        o->state = (o->state & ~S_MEETS) | S_HOME | S_PAID;
        if (--g.gives)
            say(SAY_DRUGS, 0, 0);
        else {
            gang[0].state |= S_HOME;
            say(SAY_RUNNING, 2, 0);
        }
        k->state &= ~S_MEETS;
    }
    go_on(k, 3);
}

void gang_pass(void)
{
    one(&gang[0]);
    one(&gang[1]);
    one(&gang[2]);
}

void gang_reset(void)
{
    uint8_t n, i, v;

    g.next_home = 8;
    for (n = (g.seed & 0x0E) + 2; n; --n) {
        v = W.homes[0];
        for (i = 0; i < 15; ++i)
            W.homes[i] = W.homes[i + 1];
        W.homes[15] = v;
    }
    gang[0].fl |= G_GONE;
    if (g.play)
        send(&gang[0]);
    random_gate(&gang[0].hx, &gang[0].hy);
    g.gives = 4;
    do {
        next_seed();
        g.meet_x = (g.seed & 7) + 12;
        g.meet_y = (g.seed >> 8 & 7) + 12;
    } while (exits_at(g.meet_x, g.meet_y));
    g.send_time = 0x20;
    gang[1].fl = gang[2].fl = G_GONE;
}

/* A new life: what was on the board goes on through the city. */
void gang_restart(gang_t *k)
{
    uint8_t fl = k->fl;

    if (fl & G_BEATEN)
        k->fl |= G_GONE;
    else if (!(fl & G_GONE) && (fl & G_ARRIVED)) {
        gang_place(thing_of(k), k);
        k->fl = (fl & ~G_ARRIVED) | G_NEAR;
    }
}
