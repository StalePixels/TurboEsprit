/* The dashboard: the needles, the wheel. The lamps are colours of the palette. */
#include <string.h>
#include "../game.h"
#include "../rules/rules.h"
#include "../view/space.h"
#include "front.h"

#define DASH_ROW 136
#define DASH_ROWS 104
#define BOX_X 94                /* the part that turns with the wheel: tools/art/dash.py */
#define BOX_Y 66
#define BOX_W 133
#define BOX_H 38
#define NEEDLES 4
#define LONGEST 18

typedef struct {
    uint8_t x, y, length;       /* x: from 0, on the left half or a little more */
} dial_t;

static const dial_t dials[NEEDLES] = { { 138, 182, 13 }, { 182, 182, 13 }, { 81, 180, 9 }, { 239, 180, 9 } };
/* The tips of a needle of 16 pixels, each 10 degrees from 140 on. */
static const int8_t tip_x[27] = { -12, -14, -15, -16, -16, -15, -14, -12, -10, -8, -5, -3, 0, 3, 5, 8, 10, 12, 14, 15, 16, 16, 15, 14, 12, 10, 8 };
static const int8_t tip_y[27] = { 10, 8, 5, 3, 0, -3, -5, -8, -10, -12, -14, -15, -16, -16, -15, -14, -12, -10, -8, -5, -3, 0, 3, 5, 8, 10, 12 };

typedef struct {
    uint8_t n;
    uint8_t at;                 /* the angle that shows, or 255 */
    uint8_t x[LONGEST], y[LONGEST], old[LONGEST];
} needle_t;

static needle_t needles[PICTURES][NEEDLES];
static uint8_t wheel[PICTURES];
static uint8_t eased[NEEDLES];  /* 8ths of 10 degrees */

/* Columns of dash.bin: from byte at, n columns of high bytes, to column x and row y. */
static void columns(uint16_t at, uint8_t page, uint16_t x, uint8_t y, uint16_t n, uint8_t high)
{
    uint8_t *to, k;
    uint16_t left;

    for (; n; --n, ++x) {
        slot0_set(back_page + (uint8_t)(x >> 5));
        to = (uint8_t *)((uint16_t)((uint8_t)x & 31) << 8 | y);
        slot3_set(dash_pages[page]);
        left = 8192 - at;
        k = high;
        if (left <= k) {
            memcpy(to, (void *)(0x6000 + at), left);
            to += left;
            k -= left;
            at = 0;
            slot3_set(dash_pages[++page]);
        }
        if (k)
            memcpy(to, (void *)(0x6000 + at), k);
        at += k;
    }
}

void *dash_show(void)
{
    uint8_t b = back_number, n;

    uint16_t x;

    columns(0, 0, 0, DASH_ROW, 320, DASH_ROWS);
    for (x = 0; x < 320; ++x) {             /* black under the lines of text */
        slot0_set(back_page + (uint8_t)(x >> 5));
        memset((void *)((x & 31) << 8 | DASH_ROW + DASH_ROWS), 0, 256 - DASH_ROW - DASH_ROWS);
    }
    for (n = 0; n < NEEDLES; ++n) {
        needles[b][n].n = 0;
        needles[b][n].at = 255;
    }
    wheel[b] = 0;
    return 0;
}

static uint8_t *pixel(uint8_t x, uint8_t y)
{
    slot0_set(back_page + (x >> 5));
    return (uint8_t *)((uint16_t)(x & 31) << 8 | y);
}

static void needle_off(needle_t *p)
{
    uint8_t n = p->n;

    while (n) {
        --n;
        *pixel(p->x[n], p->y[n]) = p->old[n];
    }
    p->n = 0;
}

static void needle_on(needle_t *p, const dial_t *d, uint8_t at)
{
    int16_t dx = (int16_t)tip_x[at] * 16, dy = (int16_t)tip_y[at] * 16, x = (d->x << 8) + 128, y = (d->y << 8) + 128;
    uint8_t n, *q;

    x += dx * 2;
    y += dy * 2;
    for (n = 0; n < d->length - 2; ++n) {
        p->x[n] = x >> 8;
        p->y[n] = y >> 8;
        q = pixel(p->x[n], p->y[n]);
        p->old[n] = *q;
        *q = (uint8_t)(C_PANEL + 33);
        x += dx;
        y += dy;
    }
    p->n = n;
    p->at = at;
}

void *dash_frame(void)
{
    uint8_t b = back_number, n, v, to[NEEDLES], turn, k;
    needle_t *p;

    turn = me.dir > 1 ? (me.dir & 1 ? 1 : 2) : me.fl & F_CHANGE ? (me.fl & F_STEER ? 2 : 1) : 0;
    if (wheel[b] != turn) {
        uint16_t at = (uint16_t)(320u * DASH_ROWS + (uint16_t)turn * (BOX_W * BOX_H));

        for (n = 0; n < 2; ++n)         /* they may reach into the box */
            needle_off(&needles[b][n]);
        needles[b][0].at = needles[b][1].at = 255;
        columns(at & 0x1FFF, at >> 13, BOX_X, (uint8_t)(DASH_ROW + BOX_Y), BOX_W, BOX_H);
        wheel[b] = turn;
    }
    to[0] = g.revs * 12;
    if (to[0] > 208)
        to[0] = 208;
    v = g.speed < 0 ? -g.speed : g.speed;
    to[1] = (uint16_t)v * 208 / 15;
    if (to[1] > 208)
        to[1] = 208;
    to[2] = 48 + (g.fuel > 11 ? 11 : g.fuel) * 10;
    to[3] = 48 + (g.heat > 11 ? 11 : g.heat) * 10;
    for (n = 0; n < NEEDLES; ++n) {
        k = eased[n];
        if (k < to[n])
            k += ((uint8_t)(to[n] - k) >> 3) + 1;
        else if (k > to[n])
            k -= ((uint8_t)(k - to[n]) >> 3) + 1;
        eased[n] = k;
        v = k >> 3;
        if (v > 26)
            v = 26;
        p = &needles[b][n];
        if (p->at == v)
            continue;
        needle_off(p);
        needle_on(p, &dials[n], v);
    }
    return 0;
}
