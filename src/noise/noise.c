/* The sound, on the three AY chips. The interrupt calls noise_tick.
 *
 * Chip 1 and 2: the original's tunes for two voices of the beeper, from its own
 * data. Chip 3: the engine on A, the tyres and the effects on B and C. */
#include <string.h>
#include <z80.h>
#include "../game.h"
#include "../rules/rules.h"

#define CHIP_1 0xFF
#define CHIP_2 0xFE
#define CHIP_3 0xFD

static uint8_t registers[3][14];
static uint8_t sent[3][14];

static void send(void)
{
    uint8_t c, r, v;

    for (c = 0; c < 3; ++c) {
        z80_outp(0xFFFD, CHIP_1 - c);
        for (r = 0; r < 11; ++r) {
            v = registers[c][r];
            if (v == sent[c][r])
                continue;
            sent[c][r] = v;
            z80_outp(0xFFFD, r);
            z80_outp(0xBFFD, v);
        }
    }
}

static void tone(uint8_t chip, uint8_t voice, uint16_t period, uint8_t loud)
{
    uint8_t *r = registers[chip];

    r[voice * 2] = period;
    r[voice * 2 + 1] = period >> 8 & 15;
    r[8 + voice] = loud;
}

/* --- the tunes -------------------------------------------------------------*/

#define TUNES 0xFA13            /* for each: the second voice, then the first one */
#define LIFE_TUNE 0xE82B
#define LENGTHS 0xE6B0
#define PITCHES 0xE6C0

typedef struct {
    uint16_t at, start;
    uint16_t back[4];           /* calls */
    uint8_t depth;
    uint8_t notes;              /* that follow */
    uint8_t up, speed, again;
    uint16_t left;              /* frames of this note */
    uint16_t period;
    uint8_t age, on, over;
    uint8_t loud;               /* now: it goes to its aim in steps, so nothing clicks */
} voice_t;

static voice_t voices[2];
static uint8_t in_turn;
static uint8_t slow;            /* a frame of 60 Hz is less than one of the original's */

static uint8_t from(uint16_t at)
{
    uint8_t was = ZXN_READ_REG(REG_MMU3), v;

    slot3_set(PAGE_ORIG + (uint8_t)((at >> 13) - 3));
    v = *(const uint8_t *)(0x6000 | (at & 0x1FFF));
    slot3_set(was);
    return v;
}

static uint16_t word(uint16_t at)
{
    return from(at) | (uint16_t)from(at + 1) << 8;
}

static void note(voice_t *v)
{
    uint8_t c, n, octave = 0;
    uint16_t at;

    while (!v->notes) {
        c = from(v->at++);
        if (c < 0x80) {
            v->notes = c;
            break;
        }
        switch (c) {
        case 0x80:
            v->over = 1;
            v->on = 0;
            return;
        case 0x81:
            v->up = from(v->at++);
            break;
        case 0x82:
            v->up += from(v->at++);
            break;
        case 0x83:
            v->speed = from(v->at++);
            break;
        case 0x84:
            v->speed += from(v->at++);
            break;
        case 0x85:
            v->at = word(v->at);
            break;
        case 0x86:
            if (v->depth < 4)
                v->back[v->depth++] = v->at + 2;
            v->at = word(v->at);
            break;
        case 0x87:
            if (v->depth)
                v->at = v->back[--v->depth];
            break;
        case 0x88:                      /* two voices or one. Two take turns in the original, so each has half the time */
            in_turn ^= 1;
            v->speed = in_turn ? v->speed >> 1 : v->speed << 1;
            break;
        case 0x89:
            at = word(v->at);
            n = from(v->at + 2);
            v->at += 3;
            if (!v->again)
                v->again = n;
            if (--v->again)
                v->at = at;
            break;
        default:
            v->over = 1;
            v->on = 0;
            return;
        }
    }
    --v->notes;
    c = from(v->at++);
    v->left = (uint16_t)from(LENGTHS + (c >> 4)) * v->speed << in_turn;
    v->age = 0;
    c &= 15;
    v->on = c;
    if (!c)
        return;
    c += v->up;
    while (c >= 12) {
        c -= 12;
        ++octave;
    }
    v->period = word(PITCHES + c * 2) >> (octave + 2);
}

/* A plucked string: it is loud at once, then fades, and sinks before the next note. */
static uint8_t aim(const voice_t *v, uint8_t top)
{
    uint8_t age = v->age >> 2;

    if (!v->on || v->over)
        return 0;
    if (v->left < 2)
        return top - 6;
    return age + 7 < top ? top - age : 7;
}

#define UP 7
#define DOWN 2

static void tune_tick(void)
{
    uint8_t k, loud;
    voice_t *v = voices;

    for (k = 0; k < 2; ++k, ++v) {
        if (!v->over && !v->left)
            note(v);
        if (v->left)
            --v->left;
        loud = aim(v, k ? 12 : 14);
        if (v->loud < loud)
            v->loud = v->loud + UP < loud ? v->loud + UP : loud;
        else
            v->loud = v->loud > loud + DOWN ? v->loud - DOWN : loud;
        loud = v->loud;
        if (v->age < 255)
            ++v->age;
        tone(0, k, v->period, loud);
        /* The second chip: the melody a little lower on the right, where the first has it
         * on the left, and the bass an octave lower in the middle. */
        loud = loud > 3 ? loud - 3 : 0;
        if (k)
            tone(1, 1, v->period << 1, loud);
        else
            tone(1, 2, v->period + 1, loud);
    }
    if (voices[0].over && voices[1].over && !(voices[0].loud | voices[1].loud))
        tune_on = 0;
}

void *tune_start(void *which)
{
    uint8_t n = (uint8_t)(uint16_t)which, k;
    uint16_t at;

    memset(voices, 0, sizeof voices);
    for (k = 0; k < 2; ++k) {
        tone(0, k, 1, 0);
        tone(1, k + 1, 1, 0);
        voices[k].speed = 1;
    }
    tune_on = 0;
    if (n == TUNE_NONE)
        return 0;
    in_turn = 0;
    if (n < 2) {
        at = TUNES + n * 4;
        voices[1].at = word(at);
        voices[0].at = word(at + 2);
    } else {
        voices[0].at = LIFE_TUNE;
        voices[1].over = 1;
    }
    tune_on = 1;
    return 0;
}

/* --- the effects -----------------------------------------------------------*/

/* The original's effects of the beeper last some thousandths of a second. Here each has
 * its pitch and its character, and lasts long enough for an AY. A step: frames, the
 * period of the tone or 0, how much it changes in a frame, the noise or 32, loud. */
typedef struct {
    uint8_t frames;
    uint16_t period;
    int8_t change;
    uint8_t noise;
    uint8_t loud;
} step_t;

static const step_t steps[] = {
    { 0, 0, 0, 0, 0 },
#define FX_CRASH 1
    { 3, 300, 90, 4, 15 }, { 6, 900, 60, 12, 15 }, { 14, 1500, 40, 24, 13 }, { 20, 2200, 20, 31, 9 }, { 0, 0, 0, 0, 0 },
#define FX_KERB 6
    { 2, 1200, 60, 14, 13 }, { 4, 1700, 40, 22, 9 }, { 0, 0, 0, 0, 0 },
#define FX_SHOT 9
    { 1, 90, 0, 2, 15 }, { 3, 220, 70, 5, 13 }, { 5, 600, 80, 12, 8 }, { 0, 0, 0, 0, 0 },
#define FX_POINTS 13
    { 3, 111, 0, 32, 12 }, { 3, 83, 0, 32, 12 }, { 6, 55, 0, 32, 11 }, { 0, 0, 0, 0, 0 },
#define FX_ARROW 17
    { 1, 60, 0, 32, 9 }, { 1, 90, 0, 32, 5 }, { 0, 0, 0, 0, 0 },
#define FX_MESSAGE 20
    { 3, 70, 0, 32, 11 }, { 2, 0, 0, 32, 0 }, { 5, 94, 0, 32, 11 }, { 0, 0, 0, 0, 0 },
#define FX_WALKER 24
    { 4, 80, 6, 32, 13 }, { 8, 110, 14, 32, 12 }, { 6, 260, 30, 20, 9 }, { 0, 0, 0, 0, 0 },
};

/* In the order of SND_: how the effect starts, and what it may break off. */
static const uint8_t starts[10] = { 0, FX_CRASH, FX_KERB, FX_SHOT, FX_POINTS, FX_ARROW, FX_CRASH, FX_POINTS, FX_MESSAGE, FX_WALKER };
static const uint8_t ranks[10] = { 0, 9, 3, 5, 4, 1, 9, 4, 2, 6 };

typedef struct {
    uint8_t step, left, rank;
    uint16_t period;
} effect_t;

static effect_t effects[2];     /* voices B and C */

void *noise_start(void *what)
{
    uint8_t n = (uint8_t)(uint16_t)what;
    effect_t *e = &effects[0];

    if (e->step && (!effects[1].step || effects[1].rank < e->rank))
        ++e;
    if (e->step && e->rank > ranks[n])
        return 0;
    e->step = starts[n];
    e->rank = ranks[n];
    e->left = 0;
    return 0;
}

static uint8_t mixer, hiss;

static void effect_tick(uint8_t k)
{
    effect_t *e = &effects[k];
    const step_t *s = &steps[e->step];
    uint8_t voice = k + 1;

    if (!e->step) {
        registers[2][8 + voice] = 0;
        return;
    }
    if (!e->left) {
        e->left = s->frames;
        e->period = s->period;
        if (!e->left) {
            e->step = 0;
            registers[2][8 + voice] = 0;
            return;
        }
    }
    tone(2, voice, e->period, s->loud);
    if (e->period)
        mixer &= ~(1 << voice);
    if (s->noise < 32) {
        mixer &= ~(8 << voice);
        hiss = s->noise;
    }
    e->period += s->change;
    if (!--e->left)
        ++e->step;
}

/* The engine: the period of its lowest note at each step of the revs. */
static uint16_t turning;
static uint8_t shake;

static void engine_tick(void)
{
    uint16_t aim;

    if (engine == -128) {
        registers[2][8] = 0;
        turning = 1900;
        return;
    }
    aim = 1900 - (uint16_t)engine_revs * 70 - (uint16_t)(engine < 0 ? -engine : engine) * 22;
    if (turning > aim + 24)
        turning -= 24;
    else if (turning + 24 < aim)
        turning += 24;
    shake ^= 1;
    tone(2, 0, turning + (shake ? 18 : 0), engine_revs > 10 ? 11 : 10);
    mixer &= ~1;
    if (squeal && !effects[1].step) {
        tone(2, 2, 74 + (shake ? 7 : 0), 9);
        mixer &= ~4;
    }
}

void noise_tick(void)
{
    static uint8_t ready;               /* 0 at the start: a variable in a bank has no other first value */
    uint8_t n;

    if (!ready) {
        ready = 1;
        ZXN_NEXTREGA(0x08, ZXN_READ_REG(0x08) | 0x02);     /* three chips */
        for (n = 0; n < 3; ++n) {
            memset(registers[n], 0, 14);
            memset(sent[n], 0xFF, 14);
            registers[n][7] = 0x38;
        }
        slow = ZXN_READ_REG(REG_PERIPHERAL_1) & 4 ? 6 : 0;
    }
    if (tune_on && (!slow || --slow))
        tune_tick();
    else if (tune_on)
        slow = 6;                       /* 60 Hz: one frame of six is not the tune's */
    mixer = 0x3F;
    effect_tick(0);
    effect_tick(1);
    engine_tick();
    registers[2][7] = mixer;
    registers[2][6] = hiss;
    send();
}
