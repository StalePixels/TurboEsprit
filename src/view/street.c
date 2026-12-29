/* The street: what is where in the next picture. street.asm draws it. */
#include <string.h>
#include "../game.h"
#include "../rules/rules.h"
#include "view.h"

#define PIECES 17               /* buildings on a side: this block, the side street, the next block */
#define SIDE_STREET 8
#define BLOCK 100               /* cells of a block, without the side street */
#define NO_ROW 0xFF             /* a row that has no ground */
#define ROWS (VIEW_ROWS - HORIZON)
#define FIRST_ROW 6             /* the rows over it are in the picture of the far end */

static uint16_t have[PICTURES][2][160];        /* for each picture and side: the list that a column shows */
static uint8_t have_roof[PICTURES][2][160];     /* the row of the roof: the sky over it is there */
static uint8_t have_row[PICTURES][ROWS];
static uint8_t have_face[PICTURES][2];         /* the size of the front across a side street */
static uint8_t have_end[PICTURES];             /* the size of the front at the end, or 255: the far end */
static uint8_t have_road[PICTURES];
static uint8_t back;                    /* back_number */

static int16_t distance[3][160];
static int16_t row_distance[ROWS];
static uint8_t band[ROWS], wide[3][ROWS], road_wide[3][ROWS];

static const uint8_t near_pages[3] = NEAR_PAGES;
static uint8_t near_page;               /* the near fronts of this road, the left side */
static uint8_t road;                    /* 0 for three lanes each way, 1, 2 */
static uint8_t edge;                    /* units from the middle to the walls */
static uint16_t along;                  /* 256ths of a cell */
static uint8_t pieces[PIECES];
static uint8_t scenery[2][PIECES];      /* a copy of left[] and right[] */
static uint8_t open[2];                 /* the side street is open */
static uint8_t end_closed, cross, has_junction, stop_line, zebra_a, zebra_b;
static uint16_t along_to;
static int16_t moved_by;

uint8_t view_road(void)
{
    return road;
}

void *view_start(void)
{
    slot3_set(PAGE_NUMBERS);
    memcpy(distance, (void *)(0x6000 + V_DISTANCE), sizeof distance);
    memcpy(row_distance, (void *)(0x6000 + V_ROWS), sizeof row_distance);
    memcpy(band, (void *)(0x6000 + V_BAND), sizeof band);
    memcpy(wide, (void *)(0x6000 + V_WIDE), sizeof wide);
    memcpy(road_wide, (void *)(0x6000 + V_ROAD), sizeof road_wide);
    memcpy(sky_rows, (void *)(0x6000 + V_SKY), sizeof sky_rows);
    things_start();
    pushes_make();
    return 0;
}

static void cycles_make(void);

void *view_reset(void)
{
    memset(have, 0, sizeof have);
    memset(have_roof, 0, sizeof have_roof);
    memset(have_row, 0xFE, sizeof have_row);
    memset(have_face, 0, sizeof have_face);
    memset(have_end, 0, sizeof have_end);
    cycles_make();
    return 0;
}

/* How many columns, from the middle, are as far as d or farther. */
static uint8_t columns_to(int16_t d)
{
    const int16_t *t = distance[road];
    uint8_t low = 0, high = 160, k;

    while (low != high) {
        k = (low + high) >> 1;
        if (t[k] >= d)
            low = k + 1;
        else
            high = k;
    }
    return low;
}

/* The lower edge of a front with the size of column x. */
static uint8_t foot(uint8_t x)
{
    uint16_t v = (uint16_t)x * 2 + 1;

    if (road == 0)
        v = (v * 3 + 4) >> 3;
    else if (road == 1)
        v = (v + 1) >> 1;
    else
        v = (v * 3 + 2) >> 2;
    v += HORIZON;
    return v < VIEW_ROWS ? v : VIEW_ROWS;
}

static uint16_t front_of(uint8_t height, uint8_t piece)
{
    uint8_t style = (height * 5 + piece) % 3;

    --height;
    return 0x2000 + 96 * (uint16_t)(style * 4 + (height & 3));
}

static void forget(uint8_t side, uint8_t from, uint8_t to)
{
    uint16_t *p = &have[back][side][from];

    while (from < to) {
        *p++ = 0;
        ++from;
    }
}

/* A front that looks at us, in columns from to - 1 down to from. size: its column. */
static void front_facing(uint8_t side, uint8_t from, uint8_t to, uint8_t size, uint8_t height, uint8_t piece, uint8_t low)
{
    uint16_t v = (uint16_t)size * 2 + 1;
    uint32_t u;

    wall_right = side;
    wall_x = to - 1;
    wall_n = to - from;
    wall_page = PAGE_FRONTS;
    wall_table = front_of(height, piece);
    wall_roofs = (uint16_t)have_roof[back][side];
    wall_last = (uint16_t)have[back][side];
    face_row = size;
    face_y = foot(size);
    face_low = low;
    face_step = -(uint16_t)((uint16_t)edge * 366 / v);
    u = (uint32_t)((uint16_t)(to * 2 - 1) * (uint16_t)edge) * 183 / v;
    if (low)
        u -= (uint16_t)edge * 183;
    face_u = u % (48 * 256);
    face_draw();
}

static void side_front(uint8_t side, uint8_t from, uint8_t to, uint8_t size)
{
    uint8_t y = foot(size), kerb = y + ((y - HORIZON) >> 2), n, *p = face_list;
    static const uint8_t bands[4] = { HORIZON + 38, HORIZON + 19, HORIZON + 10, 0 };

    if (have_face[back][side] != size) {
        have_face[back][side] = size;
        forget(side, from, to);
    }
    if (kerb < y + 2)
        kerb = y + 2;
    if (kerb > VIEW_ROWS)
        kerb = VIEW_ROWS;
    for (n = 0; n < 4; ++n) {
        *p++ = C_ROAD + n;
        *p++ = -(bands[n] > kerb ? bands[n] : kerb);
    }
    *p++ = C_SIDE_KERB;
    *p++ = 1 - kerb;
    *p++ = C_SIDE_PAVE;
    *p++ = -y;
    *p = 0;
    front_facing(side, from, to, size, scenery[side][SIDE_STREET + 1], SIDE_STREET + 1 + side, 1);
}

static uint8_t from_of[PIECES];         /* the farthest column of each building: the same on both sides */

static void pieces_measure(void)
{
    uint8_t k;
    int16_t d = -along;

    for (k = 0; k < PIECES - 1; ++k) {
        d += pieces[k] << 8;
        from_of[k] = d >= FAR_CELLS << 8 ? 0 : d < distance[road][159] ? 160 : columns_to(d);
    }
    from_of[k] = 0;
}

static void walls(uint8_t side, uint8_t last)
{
    uint8_t to = 160, from, k = 0, farther = edge * 3 >> 2, height;
    uint16_t start = 0, end;

    wall_distance = (uint16_t)distance[road];
    for (;; ++k) {
        end = start + pieces[k];
        from = from_of[k];
        if (from < last)
            from = last;
        if (from < to) {
            height = scenery[side][k];
            if (k == SIDE_STREET && open[side]) {
                side_front(side, from, to, from_of[k]);
            } else {
                wall_right = side;
                wall_long = pieces[k] > 12;
                wall_last = (uint16_t)have[back][side];
                wall_add = along - (start << 8);
                wall_table = front_of(height, k);
                wall_roofs = (uint16_t)have_roof[back][side];
                if (to > farther) {
                    uint8_t nearer = from > farther ? from : farther;

                    wall_x = to - 1;
                    wall_n = to - nearer;
                    wall_page = near_page + side;
                    stems_draw();
                    to = nearer;
                }
                if (from < to) {
                    wall_x = to - 1;
                    wall_n = to - from;
                    wall_page = PAGE_FRONTS + 1 + side;
                    walls_draw();
                }
            }
            to = from;
            if (to == last)
                return;
        }
        if (k == PIECES - 1)
            return;
        start = end;
    }
}

static void ground_row(uint8_t y, uint8_t what)
{
    uint8_t page = PAGE_GROUND + road * 2, n = y;

    row_y = HORIZON + y;
    row_n = wide[road][y];
    if (what == 1) {
        row_colour = band[y];
        row_fill();
        return;
    }
    if (what == 3)
        page += 6;
    if (n >= 51) {
        n -= 51;
        ++page;
    }
    row_page = page;
    row_from = 0x6000 + (uint16_t)n * 160;
    row_copy();
    if (what == 2) {
        row_n = road_wide[road][y];
        row_colour = C_LINE;
        row_line();
    }
}

void ground_all(void)
{
    uint8_t y, what, *h = &have_row[back][FIRST_ROW];
    int16_t d, nearer = (BLOCK << 8) - along, farther = nearer + ((uint16_t)cross << 8);
    int16_t a = (52 << 8) - along, b = a + ((uint16_t)(BLOCK + cross) << 8);

    for (y = FIRST_ROW; y != ROWS; ++y, ++h) {
        d = row_distance[y];
        what = 0;
        if (d >= nearer) {
            if (d >= farther) {
                if (end_closed)
                    what = NO_ROW;
                else if (zebra_b && d >= b && d < b + 0x380)
                    what = 3;
            } else if (has_junction)
                what = 1;
        } else if (stop_line && d >= nearer - 0x130 && d < nearer - 0x40)
            what = 2;
        else if (zebra_a && d >= a && d < a + 0x380)
            what = 3;
        if (*h == what)
            continue;
        *h = what;
        if (what != NO_ROW)
            ground_row(y, what);
    }
}

/* The columns that show a side street, as the edges of a gap between the houses. */
int16_t gap_left, gap_right;

void view_gap(uint8_t side)
{
    int16_t a = (BLOCK << 8) - along;
    uint8_t nearer = columns_to(a), farther = columns_to(a + ((uint16_t)cross << 8));

    if (side) {
        gap_left = 160 + farther;
        gap_right = 160 + nearer;
    } else {
        gap_left = 160 - nearer;
        gap_right = 160 - farther;
    }
}

/* The state after a pass, in the terms of the picture. */
void *view_pass(void)
{
    uint8_t n, at;

    slot2_set(PAGE_WORLD);
    slot3_set(PAGE_BOARD);
    road = 3 - g.road.lanes;
    edge = g.road.lanes * 8 + 8;
    cross = g.cross;
    at = me.fl & F_SIDE ? me.row + 100 : me.at;
    along_to = (uint16_t)(193 + cross - at) << 8;
    moved_by = g.scroll;
    memcpy(scenery[0], W.left, PIECES);
    memcpy(scenery[1], W.right, PIECES);
    scenery[0][SIDE_STREET] = scenery[1][SIDE_STREET] = 2;
    for (n = 0; n < PIECES; ++n)
        pieces[n] = 12;
    pieces[7] = pieces[PIECES - 1] = 16;
    pieces[SIDE_STREET] = cross;
    open[0] = !(g.exits & 4);
    open[1] = !(g.exits & 1);
    end_closed = g.exits & 2;
    has_junction = open[0] || open[1];
    stop_line = has_junction && (g.lights || (g.stop & 1) || end_closed);
    zebra_a = g.zebra_near & 1;
    zebra_b = g.zebra_far & 1;
    things_pass();
    return 0;
}

void walls_all(void)
{
    uint8_t side, last = columns_to(FAR_CELLS << 8), size = 255, k;
    int16_t d;

    if (end_closed) {
        d = ((uint16_t)(BLOCK + cross) << 8) - along;
        k = columns_to(d);
        if (k >= last)
            last = size = k;
        if (size == 160)
            size = 159;
    }
    pieces_measure();
    for (side = 0; side < 2; ++side) {
        if (last < 160)
            walls(side, last);
        if (size != 255) {
            if (have_end[back] != size)
                forget(side, 0, last);
            front_facing(side, 0, last, size, 3, 4, 0);
        }
    }
    if (size == 255 && have_end[back] != 255) {
        wall_n = last;
        memset(have_roof[back][0], 0, last);
        memset(have_roof[back][1], 0, last);
        wall_roofs = (uint16_t)have_roof[back][0];
        face_y = 52;
        slot3_set(PAGE_NUMBERS);
        end_draw();
    }
    have_end[back] = size;
}

/* Two rows of 16 colours, one after the other. A step takes 16 of them: of each 16
 * steps, 7 are a line on the road, and 2 the edge of a slab. */
static uint8_t cycles[2][64];

static void cycles_make(void)
{
    uint8_t n, k, *p;
    const uint8_t *c;

    for (k = 0; k < 2; ++k) {
        p = cycles[k];
        for (n = 0; n < 32; ++n) {
            c = cycle_colours[k * 2 + ((n & 15) >= (k ? 2 : 7))];
            *p++ = c[0];
            *p++ = c[1];
        }
    }
}

void *view_frame(void *arg)
{
    uint16_t part = (uint16_t)arg;
    uint8_t k;

    back = back_number;
    if (have_road[back] != road) {
        have_road[back] = road;
        memset(have[back], 0, sizeof have[0]);
        memset(have_roof[back], 0, sizeof have_roof[0]);
        memset(have_row[back], 0xFE, sizeof have_row[0]);
        have_end[back] = 0;
    }
    wall_rows = PAGE_ROWS + road * 2;
    near_page = PAGE_FRONTS + near_pages[road];
    along = along_to - (uint16_t)(moved_by * (int16_t)(256 - part));
    ground_all();
    walls_all();
    /* The lines on the road and the slabs. */
    k = along >> 7 & 15;
    memcpy(made->cycle, cycles[0] + k * 2, 32);
    k = along >> 6 & 15;
    memcpy(made->cycle + 32, cycles[1] + k * 2, 32);
    things_frame(part);
    return 0;
}
