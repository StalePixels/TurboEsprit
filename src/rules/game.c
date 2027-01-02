/* A game: the tables, the start, the lives, a pass. */
#include "rules.h"

#ifdef HOST
void streets_pass(void)
{
    walkers_pass();
    traffic_pass();
}

const uint8_t *image;           /* the original's memory from 0x6000 on */

static uint8_t from(uint16_t at)
{
    return image[at - 0x6000];
}
#else
#include "../game.h"

/* Its pages go in slot 3, one at a time. */
static uint8_t from(uint16_t at)
{
    slot3_set(PAGE_ORIG + (uint8_t)((at >> 13) - 3));
    return *(const uint8_t *)(0x6000 | (at & 0x1FFF));
}
#endif

/* The tables of the original are always at the same places. */
static void copy(void *to, uint16_t at, uint16_t n)
{
    uint8_t *p = to;

    while (n--)
        *p++ = from(at++);
#ifndef HOST
    slot3_set(PAGE_BOARD);
#endif
}

void rules_load(void)
{
    uint8_t n;

    copy(&W.layouts[2], 0x7539, sizeof(layout_t));
    copy(&W.layouts[1], 0x7545, sizeof(layout_t));
    copy(&W.layouts[0], 0x7551, sizeof(layout_t));
    copy(W.widths, 0x755D, sizeof W.widths);
    copy(W.lane_rules, 0x7575, sizeof W.lane_rules);
    copy(W.shape_of, 0x9854, sizeof W.shape_of);
    copy(W.shapes, 0x98D4, sizeof W.shapes);
    copy(W.allow, 0xB3A3, sizeof W.allow);
    copy(W.arcs, 0xE94D, sizeof W.arcs);
    copy(W.gears, 0xEAB5, sizeof W.gears);
    copy(W.turns, 0xF30D, sizeof W.turns);
    copy(W.paces, 0xF471, sizeof W.paces);
    copy(W.phases, 0x8F12, sizeof W.phases);
    copy(W.skills, 0x7514, sizeof W.skills);
    copy(W.first, 0x7702, sizeof W.first);
    n = 0;
    do {
        uint8_t v = n, k, r = 0;

        for (k = 8; k; --k) {
            r = r << 1 | (v & 1);
            v >>= 1;
        }
        cell(UNDER + n) = r;
        for (k = 0; k < 5; ++k)
            cell(OVER + (uint16_t)k * 256 + n) = 0;
    } while (++n);
    for (n = 0; n < 58; ++n)
        W.scale[n] = from(0x78C8 + n * 12);
    for (n = 0; n < 18; ++n) {
        W.left[n] = from(0x787C + n * 2);
        W.right[n] = from(0x789F + n * 2);
    }
    copy(things, 0x7702, sizeof things);
    copy(gang, 0x785E, sizeof gang);         /* the last one, for it puts the board back in slot 3 */
    g.view_end = 0x5CC4;
    g.ox = 6;
    g.oy = 5;
    g.stop = 0x2D;
    g.hits = 4;
    g.kind_was = 0;
    g.road = W.layouts[0];
    g.cross = 12;
    g.cross_lanes = 3;
}

/* The four cities: Wellington, Gamesborough, Romford, Minster. */
void city_load(uint8_t city)
{
    uint16_t at = 0xFDBB + city * 4;

    copy(W.map, from(at) | (uint16_t)from(at + 1) << 8, 256 + 64 + 2 + 17);
}

/* Practice is one life at the lowest skill, with no gang. */
void race_start(uint8_t skill, uint8_t play)
{
    uint8_t n;

    g.play = play;
    if (!play)
        skill = 0;

    for (n = 0; n < 4; ++n)
        g.skill[n] = W.skills[skill * 4 + n];
    g.along = 0xF0;
    g.heading = 0;
    g.jx = W.edge_x;
    g.jy = 0;
    g.alert = 0;
    g.map = 0;
    me.at = 0x32;
    me.fl = F_ON;
    g.arrow = 0;
    g.heat = 0;
    tank_fill();
    gang_reset();
    g.score = g.penalty = 0;
    g.lives = play ? 4 : 1;
    g.ending = g.ended = 0;
    lights_next();
}

/* The line of text names the map, or the way that we look. */
static void map_flip(void)
{
    g.map ^= 1;
    if (!(g.alert & ALERT_TEXT)) {
        g.alert |= ALERT_TEXT;
        g.msg_time = 1;
    }
}

void life_start(void)
{
    uint8_t n, at;
    gang_t *k = gang;

    g.arrow = 0;
    g.gear = 8;
    g.speed = 0;
    g.revs = 1;
    g.alert = 0;
    g.heat = 0;
    tank_fill();
    if (g.map & 1)
        map_flip();
    for (n = 0; n < 3; ++n, ++k)
        gang_restart(k);
    for (n = 1; n < N_THINGS; ++n)
        if (n <= N_WALKERS || n > ME)
            things[n].fl &= ~F_ON;
    if (g.busy & 0x80)
        g.exits = 5;
    board_make();
    at = me.fl & F_SIDE ? me.row + 100 : me.at;
    me.sub = 0;
    me.fl = F_ON;
    me.kind = 3;
    me.ink = 0;
    me.pic = 0x1C;
    me.dir = 0;
    me.at = at;
    me.lane = 0x5F;
    me.out = me.row = me.plan = me.speed = 0;
    me_settle();
    g.alert &= ALERT_TEXT;
    g.myfl = 0;
    g.new_life = 1;
}

/* Eighths of a lane from the middle of the road, and cells in front of the
 * near edge of the view. Returns 0 when the original does not draw the thing. */
static uint8_t in_view(const thing_t *t)
{
    uint8_t at, off, lane;
    int8_t v;
    uint16_t x;

    if (t->fl & F_SIDE) {
        at = t->row + 100;
        lane = outer_lane(t);
        off = t->out * 8;
    } else {
        at = t->at;
        lane = t->lane;
        off = 0;
    }
    at = 64 - (uint8_t)(at - AT(g.view_end));
    if (at >= 58)
        return 0;
    v = lane >= 0x60 ? lane - 0x60 : 0x5F - lane;
    v = v * 8 + 4 + off - (int8_t)t->sub;
    if (v < 0)
        v = -v;
    x = (uint16_t)(uint8_t)v * W.scale[at] >> 4;
    return x < 256 && x < 0x89 * 2;
}

/* A fire burns for some passes, then what is left is taken away. Only in view. */
static void fires_pass(void)
{
    uint8_t n;
    thing_t *t = &me;

    for (n = ME; n < N_THINGS; ++n, ++t) {
        if ((t->fl & (F_ON | F_CRASH)) != (F_ON | F_CRASH) || !in_view(t))
            continue;
        if (t->kind < 0x40)
            sound(SND_BLAST);
        else if (t->kind >= 0xC0) {
            t->fl &= ~F_ON;
            take_off(t, t->fl);
        }
        t->kind += 0x40;
    }
}

/* The hit car is next to us, on our right. */
static void shoved_pass(void)
{
    const thing_t *t = &things[ME + 1];

    if ((t->fl & (F_ON | F_CRASH)) != F_ON || me.at != t->at || (uint8_t)(me.lane + 1) != t->lane)
        return;
    if (me.dir || (g.alert & ALERT_CRASH) || t->dir)
        return;
    sound(SND_CRASH);
    say(SAY_BANG, 0, 0);
    if ((roll() & 3) || cheat_safe)
        return;
    say(SAY_LOTUS, 0, 0);
    g.alert |= ALERT_CRASH | ALERT_OVER;
    if (g.speed < 6)
        return;
    me.dir = 3;
    g.myfl |= 2;
    g.slide = 20;
}

static void map_key(void)
{
    if (!(keys & KEY_MAP)) {
        g.map &= ~2;
        return;
    }
    if (g.map & 2)
        return;
    g.map |= 2;
    map_flip();
}

/* One pass. */
static void rules_pass(void)
{
    g.skid = 0;
    g.shot = 0;
    car_pass();
    shoved_pass();
    gang_pass();
    scroll_pass();
    if (!(g.map & 1)) {
        fires_pass();
        if (!(me.fl & F_CRASH))
            pedals();
    }
    map_key();
    streets_pass();
    ++g.pass;
    if (!--g.light_time)
        lights_next();
    if (!--g.msg_time && (g.alert & ALERT_TEXT)) {
        g.alert &= ~ALERT_TEXT;
        say(SAY_VIEW, 0, 0);
    }
    heat_pass();
}

/* One pass of a race. Returns 1 when the game is over. */
uint8_t race_pass(void)
{
    uint8_t n;

    rules_pass();
    if (g.ending) {
        if (--g.ending)
            return 0;
        if (g.ended)
            return 1;
        life_start();
        return 0;
    }
    if (g.play && ((gang[0].fl & 0xC0) && (gang[1].fl & 0xC0) && (gang[2].fl & 0xC0)))
        goto over;
    if (g.alert & ALERT_CRASH) {
        n = 10;
        if (cheat_lives) {
            g.ending = n;
            return 0;
        }
    } else if (keys & KEY_QUIT)
        n = 1;
    else
        return 0;
    if (--g.lives) {
        g.ending = n;
        return 0;
    }
over:
    g.ended = 1;
    g.ending = 25;
    say(SAY_GAME_OVER, 0, 0);
    return 0;
}
