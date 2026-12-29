/* The map of the city, in the place of the street. A junction has 20 x 16 pixels. */
#include <string.h>
#include "../game.h"
#include "../rules/rules.h"
#include "../view/space.h"
#include "front.h"

#define COLUMNS 16
#define LINES 8
#define CELL_W 20
#define CELL_H 16
#define TOP 4                   /* rows over the first line of junctions */

enum { M_GROUND = 228, M_EDGE, M_ROAD, M_SIDE, M_GARAGE, M_US, M_VAN, M_DRUGS, M_GRID, M_ARROW };

static uint8_t *pixel(uint16_t x, uint8_t y)
{
    slot0_set(back_page + (uint8_t)(x >> 5));
    return (uint8_t *)(((x & 31) << 8) | y);
}

static void box(int16_t x, int16_t y, uint8_t w, uint8_t h, uint8_t colour)
{
    int16_t x2 = x + w, y2 = y + h;

    if (y < 0)
        y = 0;
    if (y2 > VIEW_ROWS)
        y2 = VIEW_ROWS;
    if (y >= y2)
        return;
    for (; x < x2; ++x)
        if (x >= 0 && x < 320)
            memset(pixel(x, y), colour, y2 - y);
}

static int16_t x_of(uint8_t x)
{
    return (int16_t)(int8_t)(x - map_x) * CELL_W + CELL_W / 2;
}

static int16_t y_of(uint8_t y)
{
    return TOP + (LINES - 1 - (int16_t)(int8_t)(y - map_y)) * CELL_H + CELL_H / 2;
}

/* How wide a road is: 3, 2 or 1 lanes each way. */
static uint8_t lanes_of(uint8_t kind)
{
    kind &= 3;
    return kind == 0 ? 3 : kind == 1 ? 2 : 1;
}

static void road(uint8_t x, uint8_t y, uint8_t east)
{
    uint8_t kind = east ? road_kind(W.kind_y, y) : road_kind(W.kind_x, x), w = lanes_of(kind) * 2 + 1, k;
    int16_t px = x_of(x), py = y_of(y);

    if (east)
        box(px - (w >> 1), py - (w >> 1), CELL_W + w, w, w > 3 ? M_ROAD : M_SIDE);
    else
        box(px - (w >> 1), py - CELL_H - (w >> 1), w, CELL_H + w, w > 3 ? M_ROAD : M_SIDE);
    if (!(kind & 0x80))
        return;
    /* One way: an arrow. */
    for (k = 0; k < 3; ++k)
        if (east)
            box(px + 10 + (kind & 4 ? -k : k), py - 2 + k, 1, 5 - 2 * k, M_ARROW);
        else
            box(px - 2 + k, py - 8 + (kind & 4 ? k : -k), 5 - 2 * k, 1, M_ARROW);
}

/* A mark in the way between two junctions: at is 0 to 100. */
static void mark(uint8_t x, uint8_t y, uint8_t x2, uint8_t y2, uint8_t at, uint8_t colour)
{
    int16_t px = x_of(x), py = y_of(y);

    if ((uint8_t)(x - map_x) > COLUMNS || (uint8_t)(y - map_y) > LINES)
        return;
    px += (int16_t)(int8_t)(x2 - x) * (int16_t)((uint16_t)at * CELL_W / 100);
    py -= (int16_t)(int8_t)(y2 - y) * (int16_t)((uint16_t)at * CELL_H / 100);
    box(px - 4, py - 4, 9, 9, M_EDGE);
    box(px - 3, py - 3, 7, 7, colour);
}

void *map_draw(void)
{
    uint8_t x, y, n, e;
    uint16_t c;
    gang_t at;

    slot2_set(PAGE_WORLD);
    slot3_set(PAGE_BOARD);
    for (c = 0; c < 320; ++c)
        memset(pixel(c, 0), M_GROUND, VIEW_ROWS);
    for (y = map_y - 1; y != (uint8_t)(map_y + LINES + 1); ++y)
        for (x = map_x - 1; x != (uint8_t)(map_x + COLUMNS + 1); ++x) {
            e = map_exits(x, y);
            if (!(e & 1))
                road(x, y, 1);
            if (!(e & 2))
                road(x, y, 0);
            if ((e & 15) == 5 && x < 32 && y < 32 && lanes_of(W.kind_x[x]) == 2 && (W.kind_y[y] & 3) > 1)
                box(x_of(x) + ((x ^ y) & 4 ? -9 : 5), y_of(y) - 2, 5, 5, M_GARAGE);
        }
    if (g.pass & 1) {
        gang_place(&me, &at);
        mark(at.x, at.y, at.nx, at.ny, at.at, M_US);
        for (n = 0; n < 3; ++n) {
            if (gang[n].fl & 0x80)
                continue;
            if (gang[n].fl & 4)
                gang_place(&things[ME + 2 + n], &at);
            else
                at = gang[n];
            mark(at.x, at.y, at.nx, at.ny, at.at, n ? M_DRUGS : M_VAN);
        }
    }
    box(0, 0, 160, TOP - 1, M_EDGE);
    box(160, 0, 160, TOP - 1, M_EDGE);
    return 0;
}
