/* The rules beside the original's own code, pass by pass. */
#define HOST
#include "../../src/rules/rules.h"
#include "z80.h"
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

static uint8_t m[65536], ports[8], hi;
static z80 z;
static unsigned long frame;
static uint8_t rolls_[4096];
static int dice_z, dice_c;

uint8_t host_rand(void) { return rolls_[dice_c++ & 4095]; }
static int said;
static uint16_t say_last;
/* The last message with the name of a car: which one, the word of the name, and the street with 0x80 for E. */
static uint8_t told[3], heard[3];
static void hear(uint8_t what, uint8_t word, uint8_t where) { heard[0] = what; heard[1] = word; heard[2] = where; }
void say(uint8_t what, uint8_t who, uint8_t where) { static const uint8_t words[] = { 0x8A, 0x88, 0x89 }; if (what == SAY_SEEN || what == SAY_ESCAPED || what == SAY_SUBMITS) hear(what, words[who], where); ++said; g.msg_time = what == SAY_VIEW ? g.msg_time : what == SAY_BANG ? 10 : what == SAY_LOTUS ? 30 : 40; if (what != SAY_VIEW) g.alert |= ALERT_TEXT; say_last = what; }
void sound(uint8_t what) { (void)what; }

static uint8_t rb(void *u, uint16_t a) { (void)u; return m[a]; }
static void wb(void *u, uint16_t a, uint8_t v) { (void)u; if (a >= 0x4000) m[a] = v; }
static uint8_t in(z80 *c, uint8_t p)
{
    uint8_t r = 0xFF;
    int i;
    (void)c;
    if (p & 1)
        return p == 0x1F ? 0 : 0xFF;
    for (i = 0; i < 8; ++i)
        if (!(hi >> i & 1))
            r &= ~ports[i];
    return r;
}
static void out(z80 *c, uint8_t p, uint8_t v) { (void)c; (void)p; (void)v; }

static int trace, traced = 255;
static int until(uint16_t stop, long limit)
{
    unsigned long end = z.cyc + limit;
    int first = 1;
    static const uint16_t rolls[] = { 0x93E0, 0x9096, 0x9193, 0xB170, 0xE990, 0xF62C, 0xF71B, 0 };
    int i;

    while (z.cyc < end) {
        if (z.cyc / 69888 != frame) { frame = z.cyc / 69888; z80_gen_int(&z, 0xFF); }
        if (z.pc == stop && !first)
            return 1;
        first = 0;
        if (z.pc == 0xBA5F) {
            uint16_t text = m[z.sp] | m[(uint16_t)(z.sp + 1)] << 8;

            if (text == 0xDEBF || text == 0xDF81 || text == 0xBA48) {
                told[0] = text == 0xDEBF ? SAY_SEEN : text == 0xDF81 ? SAY_ESCAPED : SAY_SUBMITS;
                told[1] = m[text + 2];
                told[2] = text == 0xDEBF ? z.l | (m[0xDECA] == 'E' ? 0x80 : 0) : 0;
            }
        }
        if (m[z.pc] == 0xED && m[(uint16_t)(z.pc + 1)] == 0x5F && z.pc > 0x9000) {
            for (i = 0; rolls[i]; ++i)
                if (rolls[i] == z.pc)
                    break;
            if (z.pc != 0xF9FD && z.pc != 0xA5E3 && z.pc != 0xAC5D) {
                z.a = rolls_[dice_z++ & 4095];
                z.pc += 2;
                z.cyc += 9;
                continue;
            }
        }
        if (trace) { static uint16_t lp; if (z.pc >= 0x7300 && (z.pc < lp || z.pc > lp + 4)) { if (z.pc == 0xAB61) printf("\n#%d ", 28 - m[0x7603]); if (trace == 2 || m[0x7603] == traced) printf("%04x ", z.pc); } lp = z.pc; }
        hi = m[z.pc] == 0xDB ? z.a : z.b;
        z80_step(&z);
    }
    return 0;
}

static void key(int row, int bit, int down) { if (down) ports[row] |= 1 << bit; else ports[row] &= ~(1 << bit); }
static void tap(int row, int bit) { key(row, bit, 1); until(0, 8 * 69888); key(row, bit, 0); until(0, 60 * 69888); }

typedef struct { const char *name; uint16_t at; int size; const void *mine; } item_t;
static uint8_t original[0xA000], mirror[256];
extern const uint8_t *image;
static int bad;

static void cmp(const char *name, uint16_t at, const void *mine, int n)
{
    if (memcmp(m + at, mine, n)) {
        int i;
        ++bad;
        printf("  %s:", name);
        for (i = 0; i < n && i < 16; ++i) printf(" %02x/%02x", m[at + i], ((const uint8_t *)mine)[i]);
        printf("\n");
    }
}
#define C(name, at, v) cmp(name, at, &(v), sizeof(v))
static void compare(void)
{
    int i, k;
    char t[32];
    uint8_t v;
    uint16_t w;

    bad = 0;
    C("jx", 0x7504, g.jx); C("jy", 0x7505, g.jy); C("ox", 0x7506, g.ox); C("oy", 0x7507, g.oy);
    v = m[0x75F0] & 3; if (v != g.heading) { ++bad; printf("  heading %d/%d\n", v, g.heading); }
    C("exits", 0x75F1, g.exits); C("in", 0x7606, g.in_exits); C("out", 0x7607, g.out_exits);
    C("here", 0x7601, g.here); C("there", 0x7602, g.there); C("cross", 0x75F5, g.cross); C("cross_was", 0x75FF, g.cross_was);
    C("left", 0x75D6, g.road.left); C("lanes", 0x75DF, g.road.lanes); C("lanes_was", 0x7609, g.lanes_was);
    C("along", 0x7508, g.along); C("far", 0x7502, g.view_end);
    C("prio", 0x75E7, g.prio); C("stop", 0x75EC, g.stop); C("lights", 0x75F2, g.lights); C("busy", 0x75FD, g.busy);
    C("zebra_near", 0x75FB, g.zebra_near); C("zebra_far", 0x75FC, g.zebra_far);
    C("pass", 0x75F8, g.pass); C("light", 0x75FA, g.light); C("light_time", 0x75F9, g.light_time); C("seed", 0x9560, g.seed);
    C("speed", 0xE967, g.speed); C("revs", 0xE968, g.revs); v = (m[0xE965] | m[0xE966] << 8) - 0xEAB5; if (v != g.gear) { ++bad; printf("  gear %d/%d\n", v, g.gear); }
    C("myfl", 0x760B, g.myfl); C("slide", 0x760D, g.slide);
    C("score", 0x750B, g.score); C("penalty", 0x750D, g.penalty); C("heat", 0x9494, g.heat); C("fuel", 0x9495, g.fuel); C("tank", 0x9496, g.tank);
    v = m[0x760E]; if (v != g.alert) { ++bad; printf("  alert %02x/%02x\n", v, g.alert); }
    v = m[0x73FF] - 0x30; if (v != g.lives) { ++bad; printf("  lives %d/%d\n", v, g.lives); }
    C("msg_time", 0x760F, g.msg_time);
    if (memcmp(told, heard, 3)) { ++bad; printf("  message %d %02x %02x/%d %02x %02x\n", told[0], told[1], told[2], heard[0], heard[1], heard[2]); }
    C("skill", 0x7510, g.skill); C("hits", 0x750F, g.hits);
    v = m[0xA093] != 0; if (v != (g.arrow != 0)) { ++bad; printf("  arrow %d/%d\n", m[0xA093], g.arrow); }
    for (i = 1; i < N_THINGS; ++i) {
        const uint8_t *a = m + 0x7702 + 12 * i, *b = (const uint8_t *)&things[i];
        int on = (a[1] | b[1]) & 0x80;
        if (i > 3 && i < 12) continue;
        for (k = 0; k < 12; ++k) if (a[k] != b[k]) break;
        /* what is left in a thing that is not there does not matter, but its flags do */
        if (k < 12 && (on || a[1] != b[1] || a[2] != b[2])) { ++bad; sprintf(t, "thing %d", i); cmp(t, 0x7702 + 12 * i, b, 12); }
    }
    for (i = 0; i < 3; ++i) { sprintf(t, "gang %d", i); cmp(t, 0x785E + 10 * i, &gang[i], 10); }
    C("meet", 0xE088, g.meet_x); C("send", 0xDDD1, g.send_time); C("gives", 0xDDD2, g.gives);
    for (i = 0; i < 2048; ++i) if (m[0x5C00 + i] != cell(0x5C00 + i)) { ++bad; printf("  road %04x %02x/%02x\n", 0x5C00 + i, m[0x5C00 + i], cell(0x5C00 + i)); if (bad > 12) break; }
    for (i = 0xFD60; i < 0x10000; ++i) if (m[i] != cell(i)) { ++bad; printf("  side %04x %02x/%02x\n", i, m[i], cell(i)); if (bad > 16) break; }
    if ((dice_z - dice_c) & 4095) { ++bad; printf("  rolls_ %d/%d\n", dice_z, dice_c); }
    (void)w;
}

static const uint16_t draws[] = { 0x7D64, 0x806C, 0x8377, 0x8532, 0x862E, 0x876F, 0xE0FF, 0xA36F };

int main(int argc, char **argv)
{
    FILE *f = fopen(argv[1], "rb");
    int seed = atoi(argv[3]), passes = atoi(argv[4]), i, n, hold = 0, city = seed & 3, skill = seed >> 2 & 3, play = (seed >> 4 & 3) != 3;
    uint8_t want = 0;
    static const uint8_t mem_key[7][3] = { {6,3,1}, {6,1,2}, {1,0,4}, {1,1,8}, {6,2,16}, {7,2,32}, {2,4,64} };

    if (!f || fread(m, 1, 65536, f) < 65536) return 2;
    fclose(f);
    memcpy(original, m + 0x6000, sizeof original);
    image = original;
    memcpy(mirror, m + 0x5B00, 256);
    f = fopen(argv[2], "rb");
    if (!f || fread(m, 1, 16384, f) < 16384) return 2;
    fclose(f);
    z80_init(&z);
    z.read_byte = rb; z.write_byte = wb; z.port_in = in; z.port_out = out;
    srand(seed * 7919 + 1);
    for (i = 0; i < 4096; ++i) rolls_[i] = rand() >> 7;
    until(0, 120 * 69888L);
    memcpy(m + 0x686B, image + 0x86B, 65536 - 0x686B);
    memcpy(m + 0x5B00, mirror, 256);
    z.pc = 0xFD11; z.sp = 0x6700; z.iy = 0x5C3A; z.iff1 = z.iff2 = 1; z.interrupt_mode = 1;
    until(0, 100 * 69888); tap(7, 0); tap(7, 0);
    tap(3, city); until(0, 60 * 69888);
    m[0xFA38] = '1' + skill;
    *(uint16_t *)(m + 0x9560) = seed * 1237 + 77;
    n = play ? 2 : 3;
    key(4, n, 1);
    if (!until(0x7347, 100 * 69888)) { printf("no start %04x\n", z.pc); return 2; }
    dice_z = 0;
    memset(&g, 0, sizeof g);
    rules_load();
    city_load(city);
    g.seed = *(uint16_t *)(m + 0x9560);
    race_start(skill, play);
    /* The original's drawing does not change its state. Without it the test is five times faster. */
    for (i = 0; i < (int)(sizeof draws / sizeof *draws); ++i) m[draws[i]] = 0xC9;
    m[0xA41E] = 0xC3; m[0xA41F] = 0x52; m[0xA420] = 0xA4;
    until(0x7300, 2000 * 69888L);
    key(4, n, 0);
    life_start();
    if (*(uint16_t *)(m + 0x9560) != g.seed) printf("start seed %04x/%04x\n", *(uint16_t *)(m + 0x9560), g.seed);
    for (i = 0; i < passes; ++i) {
        compare();
        if (bad) { printf("seed %d pass %d: %d differences\n", seed, i, bad); return 1; }
        if (seed >= 1000) {
            /* This driver turns at the junctions, and tries to get out when it stands across the road. */
            int at = me.at - 100 - g.cross, w = i / 20 % 5;
            static const uint8_t ways[5] = { 25, 26, 4, 21, 22 };
            static int turned, left;
            static uint8_t side;

            want = g.speed >= 7 ? 0 : 8;
            if (left) {
                --left;
                want = 24 | side;
            } else if (!me.dir && !(me.fl & F_SIDE) && at >= -4 && at <= 5 && i - turned > 40 && (g.exits & 5) != 5) {
                turned = i;
                side = g.exits & 1 ? 1 : g.exits & 4 ? 2 : 1 + (rand() >> 5 & 1);
                left = 1 + (rand() >> 5) % 6;
            } else if (me.dir && i - turned > 20)
                want = ways[w];
        } else if (!hold--) {
            int r = rand() >> 5 & 63;
            hold = rand() >> 5 & 15;
            want = r < 34 ? 8 : r < 37 ? 4 : 0;
            r = rand() >> 5 & 15;
            if (r < 3) want |= 1; else if (r < 6) want |= 2; else if (r == 6) want |= 3;
            r = rand() >> 5 & 15;
            if (r < 5) want |= 16;
            if (r == 15 && !(rand() >> 5 & 3)) want |= 32;
            if (r == 14 && !(rand() >> 5 & 15)) want |= 64;
        }
        keys = want;
        for (n = 0; n < 7; ++n) key(mem_key[n][0], mem_key[n][1], want & mem_key[n][2] ? 1 : 0);
        if (getenv("AT") && atoi(getenv("AT")) == i + 1) { trace = 1; if (getenv("ID")) traced = 28 - atoi(getenv("ID")); else trace = 2; }
        if (race_pass()) { printf("seed %d: game over after %d passes, all equal\n", seed, i + 1); return 0; }
        if (!until(0x7300, 6000 * 69888L)) { printf("lost %04x\n", z.pc); return 2; }
    }
    printf("seed %d: %d passes equal\n", seed, passes);
    return 0;
}
