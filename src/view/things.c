/* Everything that stands or moves in the street, as sprites. */
#include <string.h>
#include "../game.h"
#include "../rules/rules.h"
#include "view.h"

#define MOST 40
#define MY_DISTANCE 6           /* our car is always so far away */

enum { T_CAR, T_VAN, T_SPORTS, T_PERSON, T_LAMP, T_LIGHTS, T_BEACON, T_SIGN, T_HOLE, T_WIDE_HOLE, T_CONE, T_PUMP };

typedef struct {
    uint8_t id;                 /* of the thing, or 0 */
    uint8_t kind;
    uint8_t dir;
    uint8_t colour;             /* its palette, shifted to the high bits */
    uint8_t fire;               /* 1 to 4, or 0 */
    uint8_t aside;              /* on a side road: 1 left, 2 right */
    int16_t x, x0;              /* sixteenths of a unit from the middle: now, and before the pass */
    int16_t d, d0;              /* 256ths of a cell */
} item_t;

static item_t items[MOST], was[N_THINGS];
static uint8_t n_items;
static uint8_t order[MOST];
static uint16_t scale[280];

#define PALETTE(n) ((uint8_t)((n) << 4))
static const uint8_t bodies[] = { PALETTE(4), PALETTE(5), PALETTE(6), PALETTE(7), PALETTE(8), PALETTE(9), PALETTE(10) };

void things_start(void)
{
    memcpy(scale, (void *)(0x6000 + V_SCALE), sizeof scale);
    memset(slot_stamp, 0, sizeof slot_stamp);
    memset(slot_tile, 0xFF, sizeof slot_tile);
    slot3_set(PAGE_SLOTS);
    memset((void *)0x6000, 0xFF, 8192 - 1);
    *(uint8_t *)0x7FFF = 0xFF;
    tiles_stamp = 2;
}

/* Units from the middle of the road, 16ths. */
static int16_t across_of(const thing_t *t)
{
    int8_t v;
    int16_t x;

    if (t->fl & F_SIDE) {
        v = (t->fl & F_HALF ? g.road.right - 0x60 : 0x5F - g.road.left) * 8 + 4 - (int8_t)t->sub;
        x = v + (int16_t)t->out * 8;
    } else {
        v = (t->fl & F_HALF ? t->lane - 0x60 : 0x5F - t->lane) * 8 + 4 - (int8_t)t->sub;
        x = v;
    }
    x <<= 4;
    return t->fl & F_HALF ? x : -x;
}

static int16_t distance_of(uint8_t at)
{
    return (int16_t)(int8_t)(64 - (uint8_t)(at - AT(g.view_end))) << 8;
}

static item_t *add(uint8_t kind, int16_t x, int16_t d)
{
    item_t *i = &items[n_items];

    if (n_items == MOST || d >= FAR_CELLS << 8 || d < -(4 << 8))
        return 0;
    ++n_items;
    i->id = 0;
    i->kind = kind;
    i->dir = 0;
    i->colour = PALETTE(11);
    i->fire = 0;
    i->aside = 0;
    i->x = i->x0 = x;
    i->d = d;
    i->d0 = d + (g.blank ? 0 : g.scroll << 8);
    return i;
}

static void add_thing(uint8_t id)
{
    const thing_t *t = &things[id];
    item_t *i, *w;
    uint8_t kind = T_CAR, colour;

    if (!(t->fl & F_ON))
        return;
    if (id < 4) {
        kind = T_PERSON;
        colour = PALETTE(11 + id);
    } else if (id == ME) {
        kind = T_SPORTS;
        colour = PALETTE(0);
    } else if (t->kind & K_SPECIAL) {
        colour = PALETTE(4 - t->ink);
        if (!(t->kind & K_GANG))
            kind = T_SPORTS;
        else if (t->kind & 8)
            kind = T_VAN;
    } else {
        colour = bodies[id % 7];
        if (id == 19 || id == 24)
            kind = T_VAN;
    }
    i = add(kind, across_of(t), id == ME ? MY_DISTANCE << 8 : distance_of(t->fl & F_SIDE ? t->row + 100 : t->at));
    if (!i)
        return;
    i->id = id;
    i->dir = t->dir;
    i->colour = colour;
    if ((t->fl & F_SIDE) && id != ME)
        i->aside = t->fl & F_HALF ? 2 : 1;
    if (t->fl & F_CRASH)
        i->fire = (t->kind >> 6) + 1;
    w = &was[id];
    if (w->id && !g.blank) {
        i->x0 = w->x;
        i->d0 = w->d;
        /* not from the other end of the street */
        if ((uint16_t)(i->d0 - i->d + (12 << 8)) > 24 << 8) {
            i->d0 = i->d;
            i->x0 = i->x;
        }
        if ((uint16_t)(i->x0 - i->x + (24 << 4)) > 48 << 4)
            i->x0 = i->x;
    }
}

/* The posts and the holes in one lane. */
static void add_posts(uint8_t lane)
{
    uint8_t *p = (uint8_t *)((uint16_t)lane << 8 | (uint8_t)(AT(g.view_end) + 6)), v;
    int16_t x = (lane - 0x60) * 128 + 64;
    uint8_t right = lane >= 0x60;
    item_t *i;

    for (find_left = 62; (p = find_post(p)) != 0; ++p) {
        v = *p;
        if (v == 4 || v == 6) {
            i = add(v == 4 ? T_LAMP : T_BEACON, right ? x - 40 : x + 40, distance_of((uint8_t)(uint16_t)p));   /* at the kerb */
            if (i)
                i->dir = right;
        } else if (v >= 8)
            add(v == 8 ? T_WIDE_HOLE : v == 10 ? T_CONE : T_HOLE, x, distance_of((uint8_t)(uint16_t)p));
    }
}

static void add_corner(uint8_t right, uint8_t row, uint8_t off)
{
    cell_t c = right ? SIDE_RIGHT + row * 12 + off : SIDE_LEFT + row * 12 - off;
    uint8_t v = cell(c), kind;
    int16_t x = (g.road.lanes * 8 + 4 + off * 4) << 4;
    item_t *i;

    if (v < 4 || v > 11)
        return;
    kind = v == 7 ? T_LIGHTS : v == 9 ? T_PUMP : T_SIGN;
    if (v == 7)
        x -= 40;
    i = add(kind, right ? x : -x, distance_of(row + 100));
    if (i && off)
        i->aside = right ? 2 : 1;
}

void things_pass(void)
{
    uint8_t n, id, r;
    item_t *i;

    memset(was, 0, sizeof was);
    for (n = 0, i = items; n < n_items; ++n, ++i)
        if (i->id)
            was[i->id] = *i;
    n_items = 0;
    add_thing(ME);
    for (id = 1; id < N_THINGS; ++id) {
        if (id == 4)
            id = ME + 1;
        add_thing(id);
    }
    for (n = g.road.left; n <= g.road.right; ++n)
        add_posts(n);
    for (n = 0; n < 2; ++n) {
        for (r = 1; r < g.cross; r += g.cross - 2) {
            add_corner(n, r, 0);
            add_corner(n, r, 6);
        }
        if (g.busy & 0x80) {
            add_corner(n, 5, 1);
            add_corner(n, 8, 1);
        }
    }
    for (n = 0; n < n_items; ++n)
        order[n] = n;
}

/* --- a frame ---------------------------------------------------------------*/

static void picture(uint16_t pic, int16_t x, int16_t y, uint8_t mirror, uint8_t colour)
{
    const uint8_t *p;
    uint8_t page;

    pic *= 3;                               /* the table is in the first page: pack_sprites.py sees to it */
    slot2_set(PAGE_PICS);
    p = (const uint8_t *)(0x4000 | pic);
    page = p[2];
    p = (const uint8_t *)(0x4000 | p[0] | (uint16_t)p[1] << 8);
    slot2_set(PAGE_PICS + page);
    pic_from = (uint16_t)p;
    pic_x = x;
    pic_y = y;
    pic_colour = mirror ? colour | 8 : colour;
    tiles_out();
}

/* Which of the 18 views of a car, and if it is in a mirror. x: units from the middle. */
static uint8_t mirrored;

static uint8_t car_view(uint8_t dir, int8_t x)
{
    uint8_t yaw = (dir & 3) * 3 + (dir >> 2), v;

    mirrored = 0;
    if (yaw == 0 || yaw == 6) {
        if (x < 0) {
            x = -x;
            mirrored = 1;
        }
        v = x < 2 ? 0 : x < 8 ? 1 : x < 16 ? 2 : 3;
        return yaw ? v + 4 : v;
    }
    if (yaw > 6) {
        yaw = 12 - yaw;
        x = -x;
        mirrored = 1;
    }
    return 8 + (yaw - 1) * 2 + (x >= 0);
}

/* The turn of our car has 4 steps to each side. */
static uint8_t my_dir(void)
{
    static const uint8_t to[8] = { 0, 0, 4, 11, 8, 7, 1, 3 };

    return to[me.dir & 7];
}

static uint8_t light_state(void)
{
    switch (g.light & 15) {
    case 2:
        return 2;
    case 9:
        return 1;
    case 11:
        return 3;
    default:
        return 0;
    }
}

static uint16_t scale_at(int16_t d)
{
    const uint16_t *q = &scale[(uint16_t)(d + (8 << 8)) >> 6];

    return q[0] - (uint16_t)((q[0] - q[1]) * (uint8_t)(d & 63) >> 6);
}

static uint8_t size_at(int16_t d)
{
    uint8_t n;

    if (d < SIZE_NEAR << 8)
        return 0;
    n = (uint16_t)(d - (SIZE_NEAR << 8) + SIZE_STEP / 2) / SIZE_STEP;
    return n < SIZES ? n : SIZES - 1;
}

static void show(const item_t *i, uint8_t part)
{
    int16_t d, x, px, py;
    uint16_t s, pic;
    uint8_t mirror = 0, dir = i->dir, size;
    int8_t units;

    d = i->d0 + part_of(i->d - i->d0, part);
    x = i->x0 + part_of(i->x - i->x0, part);
    if (d >= FAR_CELLS << 8 || d < -(5 << 8))
        return;
    s = scale_at(d);
    px = x < 0 ? -(int16_t)(times(-x, s) >> 4) : times(x, s) >> 4;
    py = HORIZON + (times(EYE * 16, s) >> 4);
    px += 160;
    size = size_at(d);
    clip_left = -16;
    clip_right = 336;
    if (i->aside) {             /* the house at the near corner is in front of it, the one at the far corner is not */
        view_gap(i->aside - 1);
        if (i->aside == 1)
            clip_left = gap_left;
        else
            clip_right = gap_right;
    }
    if (px < -60 || px > 380)
        return;
    units = x >> 4;
    switch (i->kind) {
    case T_CAR:
    case T_VAN:
    case T_SPORTS:
        if (i->id == ME)
            dir = my_dir();
        else if (x > 127 << 4)
            units = 100;
        else if (x < -(127 << 4))
            units = -100;
        pic = (i->kind == T_CAR ? PIC_SALOON : i->kind == T_VAN ? PIC_VAN : PIC_SPORTS) + car_view(dir, units) * SIZES;
        mirror = mirrored;
        break;
    case T_PERSON:
        dir &= 3;
        pic = PIC_PERSON + (uint16_t)((dir == 3 ? 1 : dir) * 2 + (frames >> 3 & 1)) * SIZES;
        mirror = dir == 3;
        break;
    case T_LAMP:
        pic = PIC_LAMP;
        mirror = dir;
        break;
    case T_LIGHTS:
        pic = PIC_LIGHTS + light_state() * SIZES;
        break;
    case T_BEACON:
        pic = PIC_BEACON + (frames >> 5 & 1) * SIZES;
        break;
    case T_SIGN:
        pic = PIC_SIGN;
        break;
    case T_HOLE:
        pic = PIC_HOLE;
        break;
    case T_WIDE_HOLE:
        pic = PIC_HOLE + SIZES;
        break;
    case T_CONE:
        pic = PIC_CONE;
        break;
    default:
        pic = PIC_PUMP;
        break;
    }
    if (i->fire)
        picture(PIC_FIRE + (i->fire - 1) * SIZES + size, px, py + 1, frames >> 2 & 1, PALETTE(15));
    if (i->fire < 4)
        picture(pic + size, px, py, mirror, i->colour);
}

/* The rounds of our gun on their way: three, one after the other. */
static void shots(uint8_t part)
{
    uint8_t n;
    int16_t d, x = items[0].x;
    uint16_t s, way = (uint16_t)(g.shot_to + 1) << 8;

    clip_left = -16;
    clip_right = 336;
    for (n = 0; n < 3; ++n) {
        d = (MY_DISTANCE << 8) + 256 + part_of(way, (uint8_t)(part - n * 40));
        if (part < n * 40 || d >= FAR_CELLS << 8)
            continue;
        s = scale_at(d);
        picture(PIC_SPARK + size_at(d), 160 + (x < 0 ? -(int16_t)(times(-x, s) >> 4) : times(x, s) >> 4), HORIZON + (times(EYE * 16, s) >> 4), 0, PALETTE(15));
    }
}

static uint16_t off_middle(uint8_t n)
{
    int16_t x = items[n].x;

    return x < 0 ? -x : x;
}

void things_frame(uint16_t part)
{
    uint8_t n, k, v, p = part > 255 ? 255 : part;
    int16_t d;

    ++tiles_stamp;
    slot1_set(PAGE_ATTRIBUTES);
    tiles_at = (uint8_t *)(0x2000 + ATTRIBUTES(made != shows));
    tiles_used = 0;
    slot3_set(PAGE_SLOTS);
    /* The nearest first: they are in front. Side by side, it is the one in the middle. */
    for (n = 1; n < n_items; ++n) {
        v = order[n];
        d = items[v].d;
        for (k = n; k && (items[order[k - 1]].d > d || (items[order[k - 1]].d == d && off_middle(order[k - 1]) > off_middle(v))); --k)
            order[k] = order[k - 1];
        order[k] = v;
    }
    for (n = 0; n < n_items; ++n)
        show(&items[order[n]], p);
    if (g.shot)
        shots(p);
    made->sprites = tiles_used;
}
