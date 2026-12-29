/* The board: cells, and the things on them. */
#include "rules.h"

/* The next of the city's own random numbers. */
uint16_t next_seed(void)
{
    g.seed = g.seed * 1509u + 41;
    return g.seed;
}

uint8_t outer_lane(const thing_t *t)
{
    return t->fl & F_HALF ? g.road.right : g.road.left;
}

/* The cell next to the road, in a row of a side road. */
cell_t side_cell(uint8_t right, uint8_t row)
{
    uint8_t by4 = row << 2;

    /* Rows over 31 come out wrong in the original too: a car can get there
     * when it leaves the road at the left. */
    return (right ? SIDE_RIGHT : SIDE_LEFT) + (uint8_t)(by4 << 1) + by4;
}

void set_cell(thing_t *t, cell_t c)
{
    t->at = AT(c);
    t->lane = LANE(c);
}

/* The outer lanes have 0xC0 and up where a side road begins: its side and row. */
uint8_t is_mouth(uint8_t v)
{
    return v < BESIDE_RIGHT && v >= 0xC0;
}

static cell_t mouth_cell(uint8_t v)
{
    return side_cell(v & 0x20, v & 0x1F);
}

/* From the outer lane to the side road. */
void to_side(thing_t *t)
{
    t->row = t->at - 100;
    t->out = 0;
    set_cell(t, side_cell(t->fl & F_HALF, t->row));
}

uint8_t clear4(cell_t c, uint8_t back)
{
    uint8_t n;

    for (n = 4; n; --n) {
        if (cell(c))
            return 0;
        c -= back;
    }
    return 1;
}

/* The second row of cells of a thing between two lanes. */
static cell_t beside(const thing_t *t, cell_t c, uint8_t on_side, uint8_t *back)
{
    if (!on_side)
        return t->fl & F_HALF ? c - 256 : c + 256;
    if (t->out)
        return t->fl & F_HALF ? c - 1 : c + 1;
    *back = 1;
    return t->fl & F_HALF ? CELL(g.road.right - 1, t->row + 100) : CELL(g.road.left + 1, t->row + 100);
}

static void wipe4(cell_t c, uint8_t back)
{
    uint8_t n;

    for (n = 4; n; --n) {
        cell(c) = 0;
        c -= back;
    }
}

uint8_t take_from(thing_t *t, uint8_t fl, cell_t c)
{
    uint8_t back = fl & F_SIDE ? 12 : 1, id = cell(c);

    wipe4(c, back);
    if (t->sub) {
        c = beside(t, c, t->fl & F_SIDE, &back);
        wipe4(c, back);
    }
    return id;
}

uint8_t take_off(thing_t *t, uint8_t fl)
{
    return take_from(t, fl, CELL(t->lane, t->at));
}

static void fill4(cell_t c, uint8_t back, uint8_t head)
{
    cell(c) = head;
    cell(c - back) = C_BODY;
    cell(c - 2 * back) = C_BODY;
    cell(c - 3 * back) = C_BODY;
}

/* Where the last thing did not fit. */
static cell_t blocked;
static uint8_t blocked_by;

/* 1 when there was room. */
uint8_t put_at(thing_t *t, uint8_t id, cell_t c)
{
    uint8_t back = t->fl & F_SIDE ? 12 : 1, back2 = back;
    cell_t c2;

    if (!clear4(c, back)) {
        blocked = c;
        blocked_by = back;
        return 0;
    }
    fill4(c, back, id);
    if (t->sub) {
        c2 = beside(t, c, t->fl & F_SIDE, &back2);
        if (!clear4(c2, back2)) {
            wipe4(c, back);
            blocked = c2;
            blocked_by = back2;
            return 0;
        }
        fill4(c2, back2, t->fl & F_HALF ? BESIDE_LEFT : BESIDE_RIGHT);
    }
    return 1;
}

uint8_t put_on(thing_t *t, uint8_t id)
{
    return put_at(t, id, CELL(t->lane, t->at));
}

/* The thing that a cell belongs to. way: 0x80 on a side road, 1 to look right. */
uint8_t what_is(cell_t c, uint8_t way)
{
    uint8_t v = cell(c);

    if (v < 0x80)
        return v;
    if (v == C_BODY) {
        if (way & 0x80) {
            do {
                c += 12;
                v = cell(c);
            } while (v == C_BODY);
            if (v < 0x80)
                return v;
            return cell(way & 1 ? c + 1 : c - 1);
        }
        do {
            c = CELL(LANE(c), AT(c) + 1);
            v = cell(c);
        } while (v == C_BODY);
        if (v < 0x80)
            return v;
    } else if (!(v & 0x40))
        return v & 7;           /* two walkers */
    else if (way & 0x80)
        return cell(way & 1 ? c + 1 : c - 1);
    c = v & 1 ? c - 256 : c + 256;
    v = cell(c);
    if (v < 0x80)
        return v;
    return cell(mouth_cell(v));
}

cell_t blocked_cell(void)
{
    return blocked;
}

void block_at(cell_t c, uint8_t by)
{
    blocked = c;
    blocked_by = by;
}

/* The thing that was in the way. */
uint8_t thing_blocking(const thing_t *t)
{
    while (!cell(blocked))
        blocked -= blocked_by;
    return what_is(blocked, (blocked_by == 12 ? 0x80 : 0) | (t->fl & F_HALF ? 1 : 0));
}

/* Two walkers can share a cell. */
uint8_t put_walker(cell_t c, uint8_t id)
{
    uint8_t v = cell(c);

    if (!v)
        cell(c) = id;
    else if (v < 8)
        cell(c) = v | (0x80 + id * 8);
    else
        return 0;
    return 1;
}

void off_walker(cell_t c, uint8_t id)
{
    uint8_t v = cell(c);

    if (v < 0x80)
        cell(c) = 0;
    else if ((v & 7) != id)
        cell(c) = v & 7;
    else
        cell(c) = v >> 3 & 7;
}

/* Moves a thing n eighths to its next lane. Returns its lane. */
uint8_t side_step(thing_t *t, uint8_t n, uint8_t lane)
{
    uint8_t fl = t->fl, sub = t->sub;

    if (!((fl & F_HALF ? ~fl : fl) & F_STEER)) {
        if (!sub) {
            sub = -n & 7;
            lane += fl & F_HALF ? 1 : -1;
        } else if (sub > n)
            sub -= n;
        else {
            sub = 0;
            t->fl &= ~F_CHANGE;
        }
    } else {
        sub += n;
        if (sub & 8) {
            sub = 0;
            lane += fl & F_HALF ? -1 : 1;
            t->fl &= ~F_CHANGE;
        }
    }
    t->sub = sub;
    if (lane < 0x60)
        t->fl &= ~F_HALF;
    else
        t->fl |= F_HALF;
    return lane;
}
