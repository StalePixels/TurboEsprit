/* Turbo Esprit: the start, the interrupt, and the course of the game. */
#include <stdint.h>
#include <string.h>
#include <arch/zxn.h>
#include <arch/zxn/esxdos.h>
#include <intrinsic.h>
#include <z80.h>

#include "mem/mem.h"
#include "irq/irq.h"
#include "file/file.h"
#include "spooge.h"
#include "game.h"
#include "rules/rules.h"
#include "view/view.h"
#include "front/front.h"

volatile uint8_t frames, ready;
uint8_t arrows, city;
show_t shows[2];
show_t *made = &shows[0];
static show_t *waits;           /* for the interrupt */
uint8_t up;                     /* 60 Hz shows 16 rows less: all goes up by so many */
static uint8_t frame_part;      /* 256ths of a pass in a frame. A pass is a fifth of a second */
uint8_t cycle_colours[4][2];
uint8_t back_page, back_number;
static const uint8_t picture_pages[PICTURES] = { PAGE_A, PAGE_B, PAGE_C };
const uint8_t dash_pages[6] = { 220, 221, 222, 223, 43, 31 };
volatile uint8_t tune_on;
int8_t engine;
uint8_t engine_revs, squeal;
uint16_t pictures;              /* made since the start */
uint16_t passes;
message_t message;
static uint8_t message_new;
uint8_t controls[7] = { 34, 32, 33, 6, 7, 38, 15 };     /* J L K A S M T */
uint8_t race_skill, race_play;
uint8_t map_x, map_y;

/* --- the interrupt ---------------------------------------------------------*/

static uint8_t shown;           /* sprites on the screen */

#define FOR_LAYER2 0x10
#define FOR_SPRITES 0x20
#define FOR_TEXT 0x30

static void colours_set(uint8_t select, uint8_t index, const uint8_t *from, uint8_t n)
{
    ZXN_NEXTREGA(REG_PALETTE_CONTROL, select);
    ZXN_NEXTREGA(REG_PALETTE_INDEX, index);
    do {
        ZXN_NEXTREGA(REG_PALETTE_VALUE_16, *from++);
        ZXN_NEXTREGA(REG_PALETTE_VALUE_16, *from++);
    } while (--n);
}

static void tick(void)
{
    static const uint8_t lamp[2][2] = { { 0x08, 0 }, { 0x1D, 0 } };
    uint8_t six = ZXN_READ_REG(REG_MMU6), seven = ZXN_READ_REG(REG_MMU7);

    ++frames;
    ZXN_NEXTREGA(REG_MMU6, NOISE_BANK * 2);
    ZXN_NEXTREGA(REG_MMU7, NOISE_BANK * 2 + 1);
    if (ready) {
        ZXN_NEXTREGA(REG_LAYER_2_RAM_PAGE, waits->page >> 1);
        IO_SPRITE_SLOT = 0;
        sprites_send((const uint8_t *)(0xE000 + ATTRIBUTES(waits != shows)), waits->sprites, shown);
        shown = waits->sprites;
        colours_set(FOR_LAYER2, C_DASH, waits->cycle, 32);
        colours_set(FOR_LAYER2, (uint8_t)(C_PANEL + 19), lamp[arrows & 1], 1);
        colours_set(FOR_LAYER2, (uint8_t)(C_PANEL + 20), lamp[arrows >> 1], 1);
        ready = 0;
    }
    noise_tick();
    ZXN_NEXTREGA(REG_MMU6, six);
    ZXN_NEXTREGA(REG_MMU7, seven);
}

void frame_wait(void)
{
    uint8_t n = frames;

    while (n == frames)
        ;
}

/* --- sound -----------------------------------------------------------------*/

void sound(uint8_t what)
{
    uint8_t six = ZXN_READ_REG(REG_MMU6), seven = ZXN_READ_REG(REG_MMU7);

    intrinsic_di();
    ZXN_NEXTREGA(REG_MMU6, NOISE_BANK * 2);
    ZXN_NEXTREGA(REG_MMU7, NOISE_BANK * 2 + 1);
    noise_start((void *)(uint16_t)what);
    ZXN_NEXTREGA(REG_MMU6, six);
    ZXN_NEXTREGA(REG_MMU7, seven);
    intrinsic_ei();
}

void tune(uint8_t which)
{
    intrinsic_di();
    sp_far16_ptr(tune_start, (void *)(uint16_t)which, SP_BANK16(NOISE_BANK));
    intrinsic_ei();
}

/* --- text ------------------------------------------------------------------*/

void text_put(uint8_t x, uint8_t y, uint8_t c, uint8_t colour)
{
    uint8_t *p, was = ZXN_READ_REG(REG_MMU3);

    slot3_set(11);
    p = (uint8_t *)(TEXT + ((uint16_t)y * 40 + x) * 2);
    *p++ = c - 32;
    *p = colour << 1;
    slot3_set(was);
}

void text_clear(uint8_t y, uint8_t rows)
{
    uint8_t was = ZXN_READ_REG(REG_MMU3);

    slot3_set(11);
    memset((void *)(TEXT + (uint16_t)y * 80), 0, (uint16_t)rows * 80);
    slot3_set(was);
}

void text_number(uint8_t x, uint8_t y, uint16_t n, uint8_t digits, uint8_t colour)
{
    while (digits) {
        --digits;
        text_put(x + digits, y, '0' + n % 10, colour);
        n /= 10;
    }
}

/* The rules have something to say. The front bank writes it after the pass. */
void say(uint8_t what, uint8_t who, uint8_t where)
{
    message.what = what;
    message.who = who;
    message.where = where;
    message_new = 1;
    if (what == SAY_VIEW)
        return;
    g.alert |= ALERT_TEXT;
    g.msg_time = what == SAY_BANG ? 10 : what == SAY_LOTUS ? 30 : 40;
    sound(SND_MSG);
}

/* --- keys ------------------------------------------------------------------*/

static const uint16_t half_rows[8] = { 0xFEFE, 0xFDFE, 0xFBFE, 0xF7FE, 0xEFFE, 0xDFFE, 0xBFFE, 0x7FFE };
static uint8_t joystick;        /* 1: there is one. The port has all bits set or a bit above the five when there is none */

static uint8_t joystick_now(void)
{
    return joystick ? z80_inp(0x001F) & 31 : 0;
}

static uint8_t is_down(uint8_t code)
{
    --code;
    if (code >= 40)
        return joystick_now() & 1 << (code - 40);
    return ~z80_inp(half_rows[code / 5]) & 1 << code % 5;
}

uint8_t key_now(void)
{
    uint8_t r, b, v;

    for (r = 7; r != 255; --r) {
        v = ~z80_inp(half_rows[r]) & 31;
        if (r == 0)
            v &= 0x1E;          /* SHIFT is not a key by itself */
        for (b = 0; v; ++b, v >>= 1)
            if (v & 1)
                return r * 5 + b + 1;
    }
    v = joystick_now();
    for (b = 41; v; ++b, v >>= 1)
        if (v & 1)
            return b;
    return 0;
}

uint8_t shift_down(void)
{
    return is_down(1);
}

static void controls_read(void)
{
    static const uint8_t bits[7] = { KEY_LEFT, KEY_RIGHT, KEY_FIRE, KEY_SLOW, KEY_FAST, KEY_MAP, KEY_QUIT };
    uint8_t n, k = 0;

    for (n = 0; n < 7; ++n)
        if (is_down(controls[n]))
            k |= bits[n];
    keys = k;
}

/* --- files -----------------------------------------------------------------*/

static orig_read_t want;

/* The ROM and the system's own page are there again. */
static void files_on(void)
{
    intrinsic_di();
    slot0_set(255);
    slot1_set(255);
    slot2_set(10);
    slot3_set(11);
}

static void own_read(uint16_t part, uint8_t page, uint8_t pages)
{
    sp_nex_data_seek((uint32_t)part * 8192 - (uint32_t)OWN_PAGES * 8192);
    for (; pages; --pages, ++page) {
        slot3_set(page);
        sp_nex_data_read((void *)0x6000, 8192);
    }
    slot3_set(11);
}

/* The game's block is at 0x686B of the original's memory, and a small one at 0xFA1E over its end. */
static void original_read(uint32_t at, uint16_t to, uint16_t length)
{
    want.file = 0;
    want.pos = at;
    want.len = length;
    want.page = PAGE_ORIG + (uint8_t)((to - 0x6000) >> 13);
    want.off = to & 0x1FFF;
    sp_far8_ptr(orig_read, &want, SPO_PAGE_DISK);
}

static void load(void)
{
    uint8_t n;

    original_read(9242, 0x686B, 0xFA1E - 0x686B);
    original_read(46578, 0xFA1E, 1100);
    own_read(OWN_VIEW, PAGE_FRONTS, OWN_VIEW_PAGES);
    own_read(OWN_PICS, PAGE_PICS, OWN_PICS_PAGES);
    own_read(OWN_TILES, PAGE_TILES, OWN_TILES_PAGES);
    for (n = 0; n < OWN_DASH_PAGES; ++n)
        own_read(OWN_DASH + n, dash_pages[n], 1);
    own_read(OWN_SMALL, PAGE_SMALL, 1);
}

void original_copy(void *to, uint16_t at, uint16_t n)
{
    uint8_t *p = to;

    for (; n; --n, ++at) {
        slot3_set(PAGE_ORIG + (uint8_t)((at >> 13) - 3));
        *p++ = *(const uint8_t *)(0x6000 | (at & 0x1FFF));
    }
}

/* The tables of scores, in a file beside the program. data is in the front bank. */
uint8_t tables_file(void *data, uint16_t n, uint8_t write)
{
    uint8_t *copy = (uint8_t *)FILE_BUFFER, f, bad = 1;

    files_on();
    memcpy(copy, data, n);
    f = esx_f_open("TurboEsprit.sco", write ? ESX_MODE_WRITE | ESX_MODE_OPEN_CREAT_TRUNC : ESX_MODE_READ | ESX_MODE_OPEN_EXIST);
    if (f != 255) {
        bad = (write ? esx_f_write(f, copy, n) : esx_f_read(f, copy, n)) != n;
        esx_f_close(f);
    }
    intrinsic_ei();
    if (!bad && !write)
        memcpy(data, copy, n);
    return bad;
}

/* --- pictures --------------------------------------------------------------*/

static void picture_next(void)
{
    if (++back_number == PICTURES)
        back_number = 0;
    back_page = picture_pages[back_number];
}

/* The picture is done. It waits its turn when the one before does not show yet. */
void picture_send(void)
{
    made->page = back_page;
    while (ready)
        ;
    waits = made;
    ready = 1;
    made = made == &shows[0] ? &shows[1] : &shows[0];
    picture_next();
    ++pictures;
}

static void layer2(uint8_t on)
{
    while (ready)
        ;
    frame_wait();
    ZXN_NEXTREGA(0x69, on ? 0x80 : 0);
}

static void palette_set(uint8_t select, const uint8_t *from)
{
    uint8_t n;

    for (n = 0; n < 8; ++n, from += 64) {
        intrinsic_di();
        colours_set(select, n * 32, from, 32);
        intrinsic_ei();
    }
}

/* A picture of the whole screen, from the NEX. */
void picture_show(uint8_t which)
{
    (void)which;
    layer2(0);
    IO_SPRITE_SLOT = 0;
    sprites_send(0, 0, 127);
    shown = 0;
    text_clear(0, 32);
    files_on();
    own_read(OWN_MENU, back_page, 10);
    own_read(OWN_MENU + 10, PAGE_SPARE, 1);
    slot3_set(PAGE_SPARE);
    palette_set(FOR_LAYER2, (const uint8_t *)0x6000);
    ZXN_NEXTREGA(REG_LAYER_2_RAM_PAGE, back_page >> 1);
    layer2(1);
}

static void machine_set(void)
{
    ZXN_NEXTREG(0x4A, 0);               /* what shows where nothing is */
    ZXN_NEXTREG(0x14, 0xE3);
    ZXN_NEXTREG(0x4B, 0xE3);            /* transparent in sprites */
    ZXN_NEXTREG(0x4C, 0x0F);            /* no colour of the text */
    ZXN_NEXTREG(0x68, 0x80);            /* no ULA */
    ZXN_NEXTREG(0x15, 0x73);            /* sprites, over the border, the lowest in front; text, sprites, Layer 2 */
    ZXN_NEXTREG(0x1C, 0x0F);
    ZXN_NEXTREG(0x19, 0);               /* sprites: only in the street */
    ZXN_NEXTREG(0x19, 159);
    ZXN_NEXTREG(0x19, 0);
    ZXN_NEXTREGA(0x19, (uint8_t)(VIEW_ROWS - 1 - up));
    ZXN_NEXTREGA(0x17, up);
    ZXN_NEXTREGA(0x31, up);
    ZXN_NEXTREG(0x18, 0);
    ZXN_NEXTREG(0x18, 159);
    ZXN_NEXTREG(0x18, 0);
    ZXN_NEXTREG(0x18, 254);             /* street.asm needs the last row */
    ZXN_NEXTREG(0x1B, 0);
    ZXN_NEXTREG(0x1B, 159);
    ZXN_NEXTREG(0x1B, 0);
    ZXN_NEXTREG(0x1B, 255);
    slot2_set(PAGE_SMALL);
    memcpy((void *)LETTERS, (void *)(0x4000 + 3104), 768);
    palette_set(FOR_SPRITES, (const uint8_t *)(0x4000 + 2048));
    palette_set(FOR_TEXT, (const uint8_t *)(0x4000 + 2560));
    text_clear(0, 32);
    ZXN_NEXTREGA(0x6E, (TEXT - 0x4000) >> 8);
    ZXN_NEXTREGA(0x6F, (LETTERS - 0x4000) >> 8);
    ZXN_NEXTREG(0x6B, 0x89);            /* text of one bit, over the ULA */
    ZXN_NEXTREG(REG_LAYER_2_CONTROL, 0x10);     /* 320 x 256 */
}

static void city_colours(void)
{
    slot2_set(PAGE_SMALL);
    palette_set(FOR_LAYER2, (const uint8_t *)(0x4000 + (uint16_t)city * 512));
    slot2_set(PAGE_SMALL);
    memcpy(cycle_colours, (void *)(0x4000 + 3072 + city * 8), 8);
}

/* --- the race --------------------------------------------------------------*/

#define RULE_START 0
#define RULE_PASS 1

/* The rest of a pass. */
static void *streets(void)
{
    walkers_pass();
    traffic_pass();
    return 0;
}

void streets_pass(void)
{
    sp_far16(streets, SP_BANK16(STREETS_BANK));
}

static void *rule(void *arg)
{
    slot2_set(PAGE_WORLD);
    slot3_set(PAGE_BOARD);
    if ((uint8_t)(uint16_t)arg == RULE_START) {
        if (!g.seed)            /* the first race: by when it starts, as in the original */
            g.seed = (uint16_t)frames << 8 | ZXN_READ_REG(REG_ACTIVE_VIDEO_LINE_L);
        rules_load();
        city_load(city);
        race_start(race_skill, race_play);
        life_start();
        return 0;
    }
    if (race_pass())
        return (void *)1;
    car_free();
    return 0;
}

uint8_t roll(void)
{
    return ZXN_READ_REG(REG_ACTIVE_VIDEO_LINE_L) ^ (uint8_t)(g.seed >> 8) ^ frames << 3 ^ frames >> 2;
}

uint8_t map_exits(uint8_t x, uint8_t y)
{
    return exits_at(x, y);
}

/* What the engine and the tyres do. */
static void engine_set(void)
{
    engine_revs = g.revs;
    engine = me.fl & F_CRASH ? -128 : g.speed;
    squeal = g.skid && g.speed;
}

static void front(void *(*what)(void))
{
    sp_far16(what, SP_BANK16(FRONT_BANK));
}

/* A pass and what it says. Returns 1 when the race is over. */
static uint8_t pass(void)
{
    uint16_t points = g.score, penalty = g.penalty;
    uint8_t map = g.map & 1;

    g.blank = 0;
    controls_read();
    if (sp_far16_ptr(rule, (void *)RULE_PASS, SP_BANK16(RULES_BANK)))
        return 1;
    ++passes;
    arrows = g.arrow_lit ? g.arrow : 0;
    if (points != g.score || penalty != g.penalty)
        front(score_show);
    if ((g.map & 1) != map) {
        if (map)
            sp_far16(view_reset, SP_BANK16(VIEW_BANK));
        else {
            map_x = g.jx - 8;
            map_y = g.jy - 3;
        }
    }
    if (g.map & 1) {
        if (keys & KEY_LEFT)
            --map_x;
        if (keys & KEY_RIGHT)
            ++map_x;
        if (keys & KEY_SLOW)
            ++map_y;
        if (keys & KEY_FAST)
            --map_y;
        if (map_x & 0x80)
            map_x = 0;
        else if (map_x > 16)
            map_x = 16;
        if (map_y & 0x80)
            map_y = 0;
        else if (map_y > 25)
            map_y = 25;
    }
    if (message_new) {
        message_new = 0;
        front(message_show);
    }
    engine_set();
    sp_far16(view_pass, SP_BANK16(VIEW_BANK));
    return 0;
}

static void draw(uint16_t part)
{
    if (g.map & 1) {
        front(map_draw);
        made->sprites = 0;
        memset(made->cycle, 0, sizeof made->cycle);
    } else
        sp_far16_ptr(view_frame, (void *)part, SP_BANK16(VIEW_BANK));
    front(dash_frame);
    picture_send();
}

/* A life starts: its number and the tune, over the street. */
static void life_intro(void)
{
    uint8_t n;

    g.new_life = 0;
    engine = -128;
    squeal = arrows = 0;
    sp_far16(view_reset, SP_BANK16(VIEW_BANK));
    sp_far16(view_pass, SP_BANK16(VIEW_BANK));
    draw(256);
    layer2(1);
    front(score_show);
    front(life_show);
    tune(TUNE_LIFE);
    for (n = 0; tune_on && (n < 25 || !key_now()); )
        if (n < 25) {
            frame_wait();
            ++n;
        }
    tune(TUNE_NONE);
    text_clear(0, 17);
}

static void race(void)
{
    uint16_t part = 256;
    uint8_t n, last, now, map_pass = 0;

    layer2(0);
    text_clear(0, 32);
    city_colours();
    sp_far16_ptr(rule, (void *)RULE_START, SP_BANK16(RULES_BANK));
    sp_far16(view_reset, SP_BANK16(VIEW_BANK));
    for (n = 0; n < PICTURES; ++n) {
        front(dash_show);
        picture_next();
    }
    g.blank = 1;
    life_intro();
    last = frames;
    for (;;) {
        if (part >= 256) {
            part -= 256;
            if (part > 255)
                part = 0;
            if (pass())
                break;
            if (g.new_life) {
                life_intro();
                last = frames;
                part = 0;
            }
            map_pass = 1;
        }
        now = frames;
        part += (uint16_t)(uint8_t)(now - last) * frame_part;
        last = now;
        if (g.map & 1) {                /* the map changes once a pass */
            if (map_pass)
                draw(0);
            else
                frame_wait();
            map_pass = 0;
        } else
            draw(part > 256 ? 256 : part);
    }
    engine = -128;
    squeal = arrows = 0;
}

int main(void)
{
    uint8_t v;

    intrinsic_di();
    ZXN_NEXTREG(REG_TURBO_MODE, 0x03);
    sp_far8(boot_run, SPO_PAGE_BOOT);
    load();
    engine = -128;
    frame_part = 26;
    if (ZXN_READ_REG(REG_PERIPHERAL_1) & 4) {
        frame_part = 21;
        up = 7;
    }
    sp_irq_im2_on((void *)VECTORS, tick);
    machine_set();
    v = z80_inp(0x001F);
    joystick = !(v & 0xE0) && (v & 3) != 3 && (v & 12) != 12;
    picture_next();
    slot3_set(PAGE_NUMBERS);
    sp_far16(view_start, SP_BANK16(VIEW_BANK));
    sp_far16_ptr(front_run, (void *)1, SP_BANK16(FRONT_BANK));
    for (;;) {
        race();
        sp_far16_ptr(front_run, (void *)0, SP_BANK16(FRONT_BANK));
    }
}
