/* The player's car: pedals, steering, turns, the gun, what it hits. */
#include "rules.h"

/* What the car does, in g.myfl. */
#define M_TURN 0x02             /* in a turn */
#define M_MOVED 0x08            /* this step of the turn is made again */
#define M_BUMP 0x10
#define M_BACK 0x40
#define M_ROUND 0x80            /* turns round in the street */

/* The steering of this pass. */
#define D_ON 1
#define D_LEFT 2
#define D_FIRE 4

/* 3 the first key alone, 1 the second alone, 2 both. */
static uint8_t pair(uint8_t first, uint8_t second)
{
    uint8_t d = keys & first ? 3 : 0;

    return keys & second ? d ^ 1 : d;
}

/* gears[] has the shape of the gear box, three bytes for a gear: how the speed
 * grows, how the revs grow, and the limits. */
void pedals(void)
{
    uint8_t d = pair(KEY_SLOW, KEY_FAST), v, n, by = 0;
    uint8_t *p;
    int8_t s;
    uint16_t sum;

    if (g.alert & ALERT_OVER) {
        if (!g.speed) {
            g.alert |= ALERT_CRASH;
            return;
        }
        if ((g.pass & 1) || !(roll() & 7))
            d = 3;
    } else if ((g.alert & ALERT_FUEL) && !(d & 2) && !(g.pass & 0x10) && (g.pass & 1))
        return;

    p = &W.gears[g.gear];
    if (!(d & 1)) {
        g.throttle = 0;
        p -= 2;
        if (*p > g.revs)
            return;
        p += 11;
        goto gear;
    }
    if (g.throttle & 2) {
        if (d == g.held)
            return;
        g.throttle &= ~2;
    }
    g.held = d;
    s = *p++;
    if (!(g.throttle & 1)) {
        s >>= 1;
        g.throttle |= 1;
    }
    if (d & 2) {
        if ((uint8_t)g.speed >= 6) {
            if (g.speed >= 0)
                g.skid = 1;
            s *= 2;
        }
        s = -s;
    }
    v = g.revs + s;
    if (v & 0x80) {
        ++p;
        if (!(d & 2)) {
            p += 7;
            goto gear;
        }
    } else {
        n = *p++;
        if (v >= n) {
            ++p;
            if (*p & 0x40) {
                p -= 2;
                v = *p++;
                goto set;
            }
            p += 6;
            goto gear;
        }
        if (v >= *p)
            goto set;
    }
    ++p;
    if (*p & 0x20) {
        v = *--p;
        goto set;
    }
    p -= 6;
gear:
    v = *p;
    g.gear = p - 3 - W.gears;
    v &= 0x1F;
    n = 0;
    if (v) {
        sum = (uint16_t)(uint8_t)g.speed << 4;
        do {
            ++n;
            by = sum < v;
            sum -= v;
        } while (!by);
    }
    v = n >= 0x12 ? 0x11 : n;
    if (*p-- & 0x80) {
        g.throttle |= 2;
        v = 0;
    }
set:
    g.revs = v;
    ++p;
    n = *p & 0x1F;
    if (n)
        n = (uint16_t)v * n >> 4;
    g.speed = n;
    if (n && (W.gears[g.gear] & 0x80))
        g.speed = -n;
}

static void low_gear(uint8_t rolls)
{
    g.gear = rolls ? 20 : 8;
    g.speed = rolls ? 3 : 0;
    g.revs = rolls ? 10 : 3;
}

/* A bump: the car is in a low gear again. */
static void bump(uint8_t n)
{
    low_gear(g.speed >= 4);
    g.penalty += n;
    sound(SND_KERB);
}

static void crash(void)
{
    me.fl |= F_CRASH;
    g.alert |= ALERT_CRASH;
}

static void hard_bump(void)
{
    uint8_t n = 1;

    if (g.speed >= 0) {
        if (g.speed >= 15)
            crash();
        if (g.speed >= 4)
            n = 2;
    }
    low_gear(0);
    g.penalty += n;
    sound(SND_KERB);
}

/* In a gap at the corner of a side road the car covers cells of that road too. */
static uint8_t corner_cell(cell_t *c)
{
    uint8_t v;

    if (!(me.fl & F_SIDE)) {
        if (outer_lane(&me) != me.lane)
            return 0;
        v = me.at - g.cross - 100;
        if (v >= 3)
            return 0;
        *c = CELL(me.fl & F_HALF ? me.lane - 1 : me.lane + 1, me.at);
        return 1;
    }
    if (me.out || me.row >= 3)
        return 0;
    *c = CELL(me.fl & F_HALF ? g.road.right - 1 : g.road.left + 1, me.row + 100);
    return 1;
}

void me_off(void)
{
    cell_t c;
    uint8_t n;

    if (!corner_cell(&c)) {
        take_off(&me, me.fl);
        return;
    }
    for (n = 4; n; --n) {
        cell(c) = 0;
        c = CELL(LANE(c), AT(c) - 1);
    }
    cell(CELL(me.lane, me.at)) = 0;
}

uint8_t me_on(void)
{
    cell_t c, own;
    uint8_t n;

    if (!corner_cell(&c))
        return put_on(&me, ME);
    if (g.lights) {
        block_at(SIDE_LEFT + 12, 12);   /* the post of the lights, on whichever side we are */
        return 0;
    }
    own = CELL(me.lane, me.at);
    if (!clear4(c, 1)) {
        block_at(c, 1);
        return 0;
    }
    if (cell(own)) {
        block_at(own, 12);
        return 0;
    }
    cell(c) = me.fl & F_HALF ? BESIDE_LEFT : BESIDE_RIGHT;
    for (n = 3; n; --n) {
        c = CELL(LANE(c), AT(c) - 1);
        cell(c) = C_BODY;
    }
    cell(own) = ME;
    return 1;
}

static void scroll_set(void)
{
    g.scroll = g.speed < 0 ? -(uint16_t)g.steps : g.steps;
}

/* A walker or a post is hit: it goes off the board. */
static void run_over(thing_t *t, cell_t c)
{
    uint8_t v;

    t->fl &= ~F_ON;
    v = cell(c);
    if (v & 0x80)
        cell(c) = v >> 3 & 7;
    else
        do {
            cell(c) = 0;
            c = CELL(LANE(c), AT(c) - 1);
        } while (cell(c) == C_BODY);
    if (t->pic == 8) {
        walker_gone(t);
        g.penalty += 10;
        sound(SND_WALKER);
    } else if (t->pic == 4) {
        g.penalty += 10;
        sound(SND_WALKER);
    } else {
        g.penalty += 2;
        sound(SND_KERB);
    }
}

/* Puts the car on the board. Things that stand in the way fall over. Returns 0
 * when it is a car: ours is back where saved has it. */
static uint8_t settle(void)
{
    thing_t *t;

    for (;;) {
        if (me_on()) {
            scroll_set();
            return 1;
        }
        t = &things[thing_blocking(&me)];
        if (t->kind & K_CAR) {
            me = saved;
            return 0;
        }
        run_over(t, blocked_cell());
    }
}

void me_settle(void)
{
    settle();
}

/* Looks n cells along a lane. found_way: 0 a thing on the road, FF or FE one on a side road. */
static cell_t hit;
static uint8_t hit_side;

static uint8_t look(cell_t c, uint8_t n, uint8_t back)
{
    uint8_t v;
    cell_t side;

    hit_side = 0;
    for (; n; --n) {
        c = CELL(LANE(c), back ? AT(c) + 1 : AT(c) - 1);
        v = cell(c);
        if (!v)
            continue;
        if (is_mouth(v)) {
            side = side_cell(v & 0x20, v & 0x1F);
            if (!cell(side))
                continue;
            hit_side = me.fl & F_HALF ? 0xFF : 0xFE;
            c = side;
        }
        hit = c;
        return n;
    }
    return 0;
}

/* What is in front of the car, n cells from c. g.dist has how many are left. */
static uint8_t aim_way;
static uint8_t looked;           /* what the last look had left */

static void look_ahead(cell_t c, uint8_t n)
{
    uint8_t back = g.speed < 0, k;

    g.dist = 0;
    if (!back)
        c = CELL(LANE(c), AT(c) - 3);
    looked = k = look(c, n, back);
    if (k) {
        g.target = hit;
        g.dist = k;
        aim_way = hit_side;
    }
    if (!me.sub)
        return;
    looked = k = look(me.fl & F_HALF ? c - 256 : c + 256, n, back);
    if (k && k >= g.dist) {
        g.dist = k;
        g.target = hit;
        aim_way = hit_side;
    }
}

/* The car runs into the thing at c. Returns 1 when it is a car. n: the way left. */
static uint8_t run_into(cell_t c, uint8_t way, uint8_t *n)
{
    thing_t *t = &things[what_is(c, way)];
    uint8_t points = 1, v;
    gang_t *k;

    if (!(t->kind & K_CAR)) {
        run_over(t, c);
        return 0;
    }
    if (t->kind & K_SPECIAL) {
        points = 0;
        if (t->speed >= 4) {
            if (t->kind & K_GANG) {
                k = gang_of(t);
                if (!--k->skill) {
                    t->plan |= P_HALT;
                    ++k->skill;
                }
            } else if (!--g.hits) {
                g.hits = 10;
                t->plan |= P_HALT;
            }
            score_add(5);
        }
    }
    v = t->dir & 3 ? 0 : (t->speed + 1) >> 1;
    v -= *n;
    if (v >= 0x80 && v < 0xFC)
        crash();
    else
        bump(points);
    *n -= g.dist;
    return 1;
}

static void arrow_flip(uint8_t d)
{
    if (g.arrow)
        g.arrow = 0;
    else {
        g.arrow = d & D_LEFT ? 1 : 2;
        g.arrow_lit = 0;
    }
}

static void change_off(void)
{
    me.fl &= ~F_CHANGE;
    g.arrow_lit = 0;
}

/* The car goes on by g.steps cells. */
static void go_ahead(cell_t at)
{
    uint8_t n = g.steps, a, k, back;

    if (n) {
        for (;;) {
            look_ahead(at, n);
            if (!g.dist)
                break;
            k = n;
            if (run_into(g.target, aim_way, &k)) {
                n = k;
                break;
            }
        }
        for (;;) {
            /* The end of the road. */
            back = g.speed < 0;
            a = back ? AT(at) + n : AT(at) - n;
            if (a < 0x67 && (g.exits & 2))
                n = AT(at) - 0x67;
            else if ((uint8_t)(g.cross + 0x63) < a && (g.exits & 8))
                n = g.cross + 0x63 - AT(at);
            else
                break;
            if ((uint8_t)(back ? -g.speed : g.speed) < 6) {
                bump(1);
                n -= g.dist;
            } else
                crash();
        }
        at = CELL(LANE(at), a);
        g.steps = n;
    }
    me.speed = g.steps * 2;
    if (cell(at) >= 0xC0) {
        me.fl |= F_SIDE;
        me.at = AT(at);
        to_side(&me);
    } else {
        me.fl &= ~F_SIDE;
        set_cell(&me, at);
    }
    me_on();
    scroll_set();
}

static uint8_t move_side(uint8_t by)
{
    uint8_t left, sub, under, way;
    cell_t c = CELL(me.lane, me.at);

    way = (g.speed < 0) ^ (me.dir & 1);
    if (way)
        by = -by;
    if (me.fl & F_HALF)
        by = -by;
    sub = me.sub + by;
    if (sub < 8) {
        me.sub = sub;
        return 0;
    }
    under = sub >> 7;
    side_move(&me, sub, under, &c, &left);
    return 1;
}

/* Not past the outer lane. Returns 1 when it is not there yet. */
static uint8_t in_road(void)
{
    uint8_t out = outer_lane(&me);

    if (me.lane == out) {
        if (me.sub >= 4)
            return 1;
    } else if (me.fl & F_HALF ? me.lane < out : me.lane > out)
        return 1;
    me.lane = out;
    me.sub = 4;
    return 0;
}

/* Turned by a quarter: another street is ahead. */
static void corner_turned(void)
{
    if (me.dir & 1) {
        g.heading = (g.heading - 1) & 3;
        g.moved = 0;
    } else {
        g.heading = (g.heading + 1) & 3;
        g.moved = 1;
    }
    g.blank = 1;
    lights_set(g.light_next);
    g.ox = g.jx;
    g.oy = g.jy;
    block_make();
    g.along -= (uint8_t)g.scroll;
}

static uint8_t my_at(void)
{
    return me.fl & F_SIDE ? me.row + 100 : me.at;
}

static void row_cell(uint8_t row)
{
    me.row = row;
    set_cell(&me, side_cell(me.fl & F_HALF, row));
}

/* One pass of a turn: up to four steps on an arc. */
static void turn(void)
{
    uint8_t n = g.steps, v, a, b, k, was, row;
    cell_t c;
    thing_t *t = &me;

    g.turns = n >= 5 ? n - 1 : n;
    g.myfl &= ~M_BUMP;
    saved = me;
again:
    g.myfl &= ~M_MOVED;
    g.steps = 0;
    if (g.turns) {
        a = (g.speed < 0 ? 0x40 : 0) ^ g.myfl;
        a = (uint8_t)(a << 1) ^ g.myfl;
        was = me.dir;
        if (a & 0x80) {
            if (was < 2) {
                g.myfl &= ~M_TURN;
                change_off();
                goto check;
            }
            a = was - 2;
            if (a < 2) {
                g.myfl &= ~M_TURN;
                change_off();
            }
        } else {
            if (was >= 6) {
                g.myfl &= ~M_TURN;
                change_off();
                goto check;
            }
            a = was + 2;
            if (a >= 6) {
                g.myfl &= ~M_TURN;
                change_off();
            }
        }
        me.dir = a;
        if ((a & 6) == 4 && g.slide) {
            --g.slide;
            me.dir = was;
            g.skid = 2;
        }
        a = saved.dir < me.dir ? saved.dir : me.dir;
        --g.turns;
        v = W.turns[(a * 2 & 0x0C) | g.turns];
        g.steps = v & 7;
        move_side(v >> 3 & 7);
        b = g.speed < 0 ? g.steps : -g.steps;
        if (!(me.fl & F_SIDE)) {
            me.at += b;
            v = cell(CELL(me.lane, me.at));
            if (is_mouth(v)) {
                me.fl |= F_SIDE;
                me.out = 0;
                row_cell(me.at - 100);
            }
        } else {
            row = me.row + b;
            if (me.out) {
                if (row & 0x80)
                    row = 0;
                k = me.out;
                row_cell(row);
                c = CELL(me.lane, me.at);
                set_cell(&me, me.fl & F_HALF ? c + k : c - k);
            } else {
                me.row = row;
                a = outer_lane(&me);
                if ((cell(CELL(a, row + 100)) & 0xC0) == 0xC0)
                    row_cell(row);
                else {
                    me.fl &= ~F_SIDE;
                    me.lane = a;
                    me.at = row + 100;
                }
            }
        }
        for (;;) {
            if (((g.busy | g.myfl) & 0x80) && (me.fl & F_SIDE) && (me.out || me.sub < 4)) {
                me.sub = 4;
                me.out = 0;
                row_cell(me.row);
                g.myfl |= M_MOVED;
            }
            v = my_at();
            if (v >= 0x67 && (uint8_t)(v - 100) < g.cross) {
                /* In the junction. */
                if (me.fl & F_SIDE)
                    break;
                b = outer_lane(&me);
                a = b - me.lane;
                if (a) {
                    if (me.fl & F_HALF ? !(b < me.lane) : b < me.lane)
                        break;
                    if (!(g.exits & (me.fl & F_HALF ? 1 : 4))) {
                        me.fl |= F_SIDE;
                        me.row = me.at - 100;
                        c = side_cell(me.fl & F_HALF, me.row) - (int8_t)a;
                        me.out = a & 0x80 ? -a : a;
                        set_cell(&me, c);
                        continue;
                    }
                } else if (me.sub >= 4)
                    break;
                me.lane = b;
                me.sub = 4;
                g.myfl |= M_MOVED;
                continue;
            }
            if (v < 0x67) {
                a = 3;
                b = g.exits & 2;
            } else {
                a = g.cross - 1;
                b = g.exits & 8;
            }
            if (b) {
                g.myfl |= M_MOVED;
                if (me.fl & F_SIDE) {
                    row_cell(a);
                } else
                    me.at = a + 100;
                continue;
            }
            if (!(me.fl & F_SIDE)) {
                if (!in_road())
                    g.myfl |= M_MOVED;
                break;
            }
            if ((uint8_t)((me.out + 1) * 8 - me.sub) < 7) {
                if (!me.out && me.sub >= 4)
                    break;
                me.out = 0;
                me.sub = 4;
                g.myfl |= M_MOVED;
                continue;
            }
            a = (uint8_t)(me.row - 3) & 0x80 ? 3 : g.cross - 1;
            g.myfl |= M_MOVED;
            row_cell(a);
        }
    }
check:
    if (g.myfl & M_MOVED) {
        me = saved;
        g.myfl |= M_BUMP | M_TURN;
        goto again;
    }
    if (!settle()) {
        g.myfl |= M_BUMP | M_TURN;
        goto again;
    }
    if (g.myfl & M_BUMP) {
        g.slide = 0;
        g.skid = 0;
        hard_bump();
    }
    if (g.myfl & M_TURN) {
        if (!(me.fl & F_SIDE) || (!me.out && me.sub >= 4))
            return;
        b = me.dir;
        corner_turned();
        me.dir = (7 - (b & 6)) ^ (b & 1);
        g.myfl ^= 0x80;
        return;
    }
    if (me.dir == 1)
        me.dir = 0;
    if (me.dir) {
        if ((g.myfl & M_ROUND) || (g.busy & 0x80) || (g.exits & 5) == 5)
            return;
        v = my_at();
        if (v < 0x67 || (uint8_t)(v - 0x67 + 3) >= g.cross)
            return;
        corner_turned();
        me.dir = 0;
        t = entered;            /* the original has lost our car here: it takes the gang's */
        if (!t)
            return;
    }
    if (!t->sub)
        return;
    t->fl |= F_CHANGE;
    if (t->sub != 4)
        return;
    if ((t->fl & F_SIDE) || outer_lane(t) == t->lane)
        t->fl &= ~F_CHANGE;
}

/* Fire with a turn of the wheel: the car turns at the corner, or round. */
static uint8_t turn_begin(uint8_t d)
{
    uint8_t b = me.dir, a, round = 0;

    if (!g.arrow)
        arrow_flip(d);
    g.myfl &= ~(M_ROUND | M_BACK);
    if (b) {
        g.myfl |= M_ROUND;
        a = d & D_LEFT ? ~b : b;
        if (g.speed < 0)
            a = ~a;
        if (!(a & 1)) {
            g.moved = 4;
            g.heading ^= 2;
            b ^= 1;
            g.blank = 1;
            g.ox = g.jx;
            g.oy = g.jy;
            block_make();
            g.along -= (uint8_t)g.scroll;
            me.dir = b;
            round = 1;
        }
    }
    g.myfl |= M_TURN;
    me.fl |= F_CHANGE | F_STEER;
    if (d & D_LEFT) {
        ++b;
        me.fl &= ~F_STEER;
    }
    a = 0;
    if (g.speed < 0) {
        g.myfl |= M_BACK;
        b ^= 1;
    } else if (g.speed >= 9)
        a = g.speed - 9;
    g.slide = a < 4 ? a : 3;
    if (!me.dir)
        me.dir = b;
    return round;
}

/* The gun hits what the look finds: only the wheels, near the middle of our car. */
static void fire(void)
{
    uint8_t x, n, k;
    thing_t *t;
    gang_t *w;

    if ((me.fl & F_SIDE) || me.dir)
        return;
    x = across_at(&me);
    g.gun_x = x;
    g.shot = 1;
    sound(SND_SHOT);
    k = 0;
    {
        int8_t s = g.speed;

        g.speed = 0;
        look_ahead(CELL(me.lane, me.at), 20);
        g.speed = s;
    }
    k = g.dist;
    n = 24 - looked;
    if ((g.exits & 2) && (uint8_t)(me.at - 100) < n)
        n = me.at - 100;
    g.shot_to = n;
    if (!k)
        return;
    k = what_is(g.target, aim_way);
    t = &things[k];
    if (k < 4) {
        if ((uint8_t)(x + 4 - across_at(t)) >= 3)
            return;
        off_walker(CELL(t->lane, t->at), k);
        t->fl &= ~F_ON;
        walker_gone(t);
        g.penalty += 10;
        sound(SND_WALKER);
        return;
    }
    if (k < 13 || (t->fl & F_CRASH))
        return;
    n = across_at(t);
    if (n < x || (uint8_t)(n - x) >= 8)
        return;
    if (roll() & 1)
        return;
    t->fl |= F_CRASH;
    n = t->speed;
    t->speed = 0;
    if ((t->plan & P_RIGHT) && !(t->plan & P_CROSS))
        g.busy &= ~1;
    if (!(t->kind & K_SPECIAL)) {
        penalty_add(30);
        return;
    }
    k = 50;
    if (t->kind & 8) {
        if (!(t->kind & K_GANG))
            goto points;
        t->fl &= ~F_CRASH;
        t->speed = n;
        return;
    }
    w = gang_of(t);
    if (t->kind & K_GANG) {
        w->fl |= 0x80;
        if (!(w->state & 8)) {
            gang_warn();
            k = 5;
        }
    }
points:
    if (t->plan & P_HALT)
        penalty_add(k);
    else
        score_add(k);
}

/* Eighths of a lane from the left side of the board. */
uint8_t across_at(const thing_t *t)
{
    uint8_t v;

    if (t->fl & F_SIDE)
        v = t->fl & F_HALF ? t->out + 20 : 11 - t->out;
    else
        v = t->lane - 0x50;
    v <<= 3;
    return t->fl & F_HALF ? v - t->sub : v + t->sub;
}

static cell_t side_change(cell_t at, uint8_t edge)
{
    return CELL(side_step(&me, edge || g.steps < 2 ? 1 : 2, LANE(at)), AT(at));
}

void car_pass(void)
{
    uint8_t d = 0, old, flag, a, n, edge, cancel;
    cell_t at, c;

    if (me.fl & F_CRASH) {
        g.scroll = 0;
        cool_pass();
        return;
    }
    if (me.fl & F_CHANGE)
        arrow_blink();
    if (!(g.map & 1)) {
        pedals();
        d = pair(KEY_LEFT, KEY_RIGHT);
        if (keys & KEY_FIRE)
            d |= D_FIRE;
    }
    old = g.keys_was;
    g.keys_was = d;
    if (!((d | old) & 1) && (d & old & D_FIRE))
        fire();
    if (!g.speed) {
        g.scroll = 0;
        cool_pass();
        return;
    }
    me_off();
    a = g.speed < 0 ? -g.speed : g.speed;
    a = W.paces[a * 2 + (g.pass >> 1 & 1)];
    g.steps = g.pass & 1 ? a >> 4 : a & 15;

    a = outer_lane(&me);
    at = CELL(me.lane, me.at);
    if (me.fl & F_SIDE)
        at = CELL(a, me.row + 100);
    edge = LANE(at) == a;
    if (g.myfl & M_TURN) {
        turn();
        return;
    }
    if ((d & (D_ON | D_FIRE)) == (D_ON | D_FIRE)) {
        if (!turn_begin(d))
            turn();
        return;
    }
    if (me.dir) {
        n = g.steps;
        g.steps = 0;
        saved = me;
        move_side((n * 3) >> 1 & 7);
        if (me.fl & F_SIDE) {
            if (me.out || me.sub < 4) {
                me.out = 0;
                me.sub = 4;
                row_cell(me.row);
                bump(1);
            }
        } else if (!in_road())
            bump(1);
        if (g.arrow)
            arrow_flip(d);
        while (!settle())
            hard_bump();
        return;
    }
    if (me.fl & F_CHANGE) {
        cancel = 0;
        if ((d & 1) && !((me.fl >> 2 ^ d) & 2)) {
            g.arrow_lit = 0;
            me.fl ^= F_STEER;
            if (!g.arrow)
                arrow_flip(d);
            cancel = 1;
        }
        if (g.steps)
            at = side_change(at, edge);
        if ((edge && me.sub == 4) || !(me.fl & F_CHANGE))
            change_off();
        if (!cancel && g.arrow)
            arrow_flip(d);
        go_ahead(at);
        return;
    }
    if (d & 1) {
        if (!g.arrow)
            arrow_flip(d);
        if (!(d & D_LEFT)) {
            me.fl |= F_STEER;
            a = g.road.right;
            c = at + 256;
            flag = g.exits & 1;
        } else {
            me.fl &= ~F_STEER;
            a = g.road.left;
            c = at - 256;
            flag = g.exits & 4;
        }
        if (a == LANE(at)) {
            old = flag || AT(at) < 0x67 || (uint8_t)(AT(at) - 0x67 + 3) >= g.cross;
            if (old)
                bump(1);
        } else {
            c = CELL(LANE(c), AT(c) + 1);
            old = 0;
            while (look(c, 4, 0)) {
                g.dist = 0;
                n = 0;
                if (run_into(hit, hit_side, &n)) {
                    old = 1;
                    break;
                }
            }
            if (old) {
                if (!g.speed)
                    g.steps = 0;
            } else {
                at = side_change(at, edge);
                me.fl |= F_CHANGE;
            }
        }
        go_ahead(at);
        return;
    }
    if (g.arrow)
        arrow_flip(d);
    go_ahead(at);
}

/* Not in the original, where a car across the road can be stuck for good. */

#define STUCK 15                /* passes */

static uint8_t stuck;

/* Straight in a lane of our side at this place, when there is room. */
static uint8_t free_at(uint8_t at)
{
    uint8_t lane, n;

    for (lane = 0x5F; lane > g.road.left; --lane) {
        for (n = 0; n < 9; ++n)
            if (cell(CELL(lane, at + 2 - n)))
                break;
        if (n < 9)
            continue;
        me.sub = me.dir = me.out = me.row = me.plan = 0;
        me.fl = F_ON;
        me.at = at;
        me.lane = lane;
        return 1;
    }
    return 0;
}

void car_free(void)
{
    uint8_t n, at, found = 0;

    if (!me.dir || (me.fl & F_CRASH) || g.ending || (g.alert & (ALERT_CRASH | ALERT_OVER))) {
        stuck = 0;
        return;
    }
    if (g.speed >= 4 || g.speed <= -4 || (g.map & 1) || !(keys & (KEY_LEFT | KEY_RIGHT | KEY_SLOW | KEY_FAST | KEY_FIRE)))
        return;
    if (stuck < STUCK) {
        ++stuck;
        return;
    }
    me_off();
    saved = me;
    /* In front of the junction, or behind it when there is no road here. */
    for (n = 0; n < 60 && !found; n += 4)
        if (!(g.exits & 8))
            found = free_at(g.cross + 106 + n);
        else if (n < 16)
            found = free_at(94 - n);
    if (!found)
        me = saved;
    else {
        stuck = 0;
        at = me.at;
        g.myfl = 0;
        g.slide = 0;
        g.arrow = g.arrow_lit = 0;
        g.gear = 8;
        g.speed = 0;
        g.revs = 1;
        g.scroll = 0;
        g.view_end = CELL(0x5C, at - 58);
        g.along = g.cross + 0xC7 - g.road.trim2 + g.road.trim1 - at;
        g.blank = 1;
    }
    me_on();
}
