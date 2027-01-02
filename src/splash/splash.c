/* The Stale Pixels splash: the name of the team in the keys of a 48K Spectrum. The keys
 * slide in from the right, one after another, and each goes down a pixel as it arrives.
 *
 * splash_show() is the only function to call. It works on any core from 3.02, at 50 and
 * 60 Hz, and lasts as long at both. It needs its own 16K bank and no other RAM, and keeps
 * nothing for later: the bank is free when it has returned. It calls sp_scanline_wait,
 * which is in main memory. AGENTS.md in StalePixels/splash has how a game takes it in.
 *
 * Every key is hardware sprites with one 16-colour block of the palette, so a fade is
 * palette writes and a slide is sprite positions. The background is the ULA with all its
 * colours the same: whatever is in the ULA screen does not show.
 *
 * What it leaves behind, at its end and after a skip:
 *   - The screen is black. NextReg 0x15 is 0 (sprites off, order SLU), 0x68 is 0x80 (ULA
 *     off), 0x69 is 0 (Layer 2 off, Timex mode 0), 0x6B is 0 (tilemap off), 0x4A is 0.
 *   - NextReg 0x43 is 0: the first palette of every layer is chosen. The first palettes
 *     are as they were. The splash uses the second ULA palette (entries 0 to 31) and the
 *     second sprite palette (entries 0 to 180), and leaves them black.
 *   - NextRegs 0x14 and 0x4B are 0xE3, the ULA clip window is the whole ULA screen, and
 *     the copper is stopped.
 *   - All 128 sprites are hidden. Sprite patterns 0 to 38 (8-bit numbers) are used.
 *   - The three AY chips are silent and the first is chosen.
 *   - The CPU speed, NextReg 0x08 and the interrupt state are as they were. Interrupts
 *     are off while the splash runs.
 */
#include <stdint.h>
#include <string.h>
#include <z80.h>
#include <arch/zxn.h>

#include "input/input.h"
#include "irq/irq.h"
#include "sprite/sprite.h"
#include "splash.h"
#include "keys.h"

extern uint8_t keys_bin[];               /* z80_otir takes no pointer to const */

#define BLOCKS (KEYS + 1)               /* palette blocks: the keys, then the stripe */
#define STRIPE_BLOCK KEYS
/* The first line on which a screen shows nothing, border included. There are 8 such lines,
 * at each display timing and on VGA and HDMI. At 60 Hz the top border comes next. */
#define BLANK_50HZ 248
#define BLANK_60HZ 224
#define VOICES 9                        /* three on each AY chip */

#define PORT_SPRITE 0x303B
#define PORT_AY_REG 0xFFFD
#define PORT_AY_DATA 0xBFFD
#define PORT_MOUSE 0xFADF

/* Time is in 1/300 s: a frame is 6 at 50 Hz and 5 at 60 Hz. */
#define RISE_TIME 90                    /* the background comes up */
#define FIRST_AT 40                     /* the first key starts */
#define NEXT_AFTER 25                   /* the time from one key to the next */
#define LIGHT_TIME 150                  /* a key comes to full light on its way */
#define SEAT_TIME 30                    /* a key is down a pixel when it arrives */
#define CHORD_AT 585
#define CHORD_GAP 14                    /* the time from one note to the next */
#define STRIPE_AT 600
#define STRIPE_TIME 150
#define LEAVE_AT 795                    /* all colours go to black from here to END_AT */
#define END_AT 1175

static uint16_t now;
static uint8_t frame;
static uint16_t blank;                  /* BLANK_50HZ or BLANK_60HZ */

static uint8_t light[KEYS];             /* the row of the ramp that a key shows */
static uint8_t down[KEYS];              /* pixels that a key is down */
static uint16_t away[KEYS];             /* pixels that a key is to the right of its place */
static uint8_t stripe_row;
static uint8_t level;                   /* 0 is black, BLACK_STEPS is the full colours */
static uint8_t moved;                   /* the sprites have to be written */
static uint8_t repaint;                 /* level has changed: work out all colours again */

static uint8_t attrs[128 * 5];
static uint8_t colours[BLOCKS][30];     /* entries 1 to 15 of each block at full light */
static uint8_t shown[BLOCKS][32];       /* entries 0 to 15 at the light of level */
static uint8_t changed[BLOCKS];
static uint8_t back[2];

typedef struct {
    uint16_t period;
    uint16_t volume;                    /* 256 for each step of the AY */
    uint8_t decay;                      /* loss of volume in 1/300 s */
} voice_t;
static voice_t voices[VOICES];
static uint8_t noise;

static uint8_t rows_before[8];
static uint8_t buttons_before;

/* ---- sound ---- */

static void voice_start(uint8_t v, uint16_t period, uint8_t volume, uint8_t decay)
{
    voice_t *s = &voices[v];

    s->period = period;
    s->volume = (uint16_t)volume << 8;
    s->decay = decay;
}

/* True in the one frame in which at comes. */
static uint8_t is_now(uint16_t at)
{
    if (now < at)
        return 0;
    at = now - at;
    return at < frame;
}

/* A key goes down: a dull tap and a low thump. Each key sounds a little different. */
static void sound_down(uint8_t i)
{
    noise = 13 + (i * 5 & 7);
    voice_start(0, 0, 5, 85);
    voice_start(1, 900 + (i * 7 & 15) * 12, 6, 60);
}

/* The closing chord, D major 9, from the bottom up. */
static const uint16_t chord[6] = { 745, 497, 372, 296, 197, 166 };
static const uint8_t chord_volume[6] = { 10, 9, 8, 9, 8, 7 };

static void sound_chord(void)
{
    uint8_t i;
    uint16_t at = CHORD_AT;

    for (i = 0; i < 6; ++i, at += CHORD_GAP)
        if (is_now(at))
            voice_start(3 + i, chord[i], chord_volume[i], 5);
}

static void ay_write(uint8_t reg, uint8_t value)
{
    z80_outp(PORT_AY_REG, reg);
    z80_outp(PORT_AY_DATA, value);
}

static void sound_frame(uint8_t quit)
{
    uint8_t v, n, chip;
    uint16_t step;
    voice_t *s = voices;

    for (v = 0, n = 0, chip = 0xFF; v < VOICES; ++v, ++s) {
        if (n == 0) {
            z80_outp(PORT_AY_REG, chip);        /* 0xFF, 0xFE, 0xFD: the three chips */
            ay_write(6, noise);
            ay_write(7, v ? 0x38 : 0x15);       /* the first chip: noise, then tone */
        }
        ay_write(n << 1, (uint8_t)s->period);
        ay_write((n << 1) + 1, (uint8_t)(s->period >> 8));
        ay_write(8 + n, (uint8_t)(s->volume >> 8));
        step = quit ? 512 : (uint16_t)s->decay * frame;
        s->volume = s->volume > step ? s->volume - step : 0;
        if (++n == 3) {
            n = 0;
            --chip;
        }
    }
}

/* ---- picture ---- */

static uint8_t *attr;

static void sprite(uint16_t x, uint8_t y, uint8_t pattern, uint8_t block)
{
    attr[0] = (uint8_t)x;
    attr[1] = y;
    attr[2] = block << 4 | (uint8_t)(x >> 8);
    attr[3] = 0xC0 | pattern >> 1;
    attr[4] = pattern & 1 ? 0xC0 : 0x80;
    attr += 5;
}

static void sprites_build(void)
{
    uint8_t i, n, y;
    uint16_t x;
    const uint8_t *p;

    memset(attrs, 0, sizeof(attrs));
    attr = attrs;
    for (i = 0; i < KEYS; ++i) {
        x = key_x[i] + away[i];
        if (x >= 320)
            continue;
        p = parts + key_letter[i] * (KEY_PARTS * 3);
        for (n = 0; n < KEY_PARTS && p[2] != 255; ++n, p += 3) {
            y = key_y[i] + p[1];
            /* The key itself goes down, and the words on the case do not. */
            if (p[1] == 11 || p[1] == 27)
                y += down[i];
            sprite(x + p[0], y, p[2], i);
        }
    }
    sprite(STRIPE_X, STRIPE_Y, STRIPE_FIRST, STRIPE_BLOCK);
    sprite(STRIPE_X + 16, STRIPE_Y, STRIPE_FIRST + 1, STRIPE_BLOCK);
    /* A later sprite is in front. */
    for (i = 0; i < KEYS; ++i)
        if (down[i])
            for (n = 0, p = still; n < STILL_PARTS; ++n, p += 3)
                sprite(key_x[i] + away[i] + p[0], key_y[i] + p[1], p[2], i);
    /* The other slots are hidden, and are 5 bytes long too: with a 0 in byte 3 they would
     * be 4, and the writes would go round to slot 0. */
    for (; attr != attrs + sizeof(attrs); attr += 5)
        attr[3] = 0x40;
}

/* count colours from src to dst, as dark as level says. */
static void darken(uint8_t *dst, const uint8_t *src, uint8_t count)
{
    const uint8_t *red = dark + ((uint16_t)level << 3);
    const uint8_t *green = dark + DARK_CHANNEL + ((uint16_t)level << 3);
    const uint8_t *blue = dark + 2 * DARK_CHANNEL + ((uint16_t)level << 3);
    uint8_t c, b;

    do {
        c = *src++;
        b = blue[(uint8_t)((c & 3) << 1 | *src++)];
        *dst++ = red[c >> 5] << 5 | green[c >> 2 & 7] << 2 | b >> 1;
        *dst++ = b & 1;
    } while (--count);
}

static void light_set(uint8_t i, uint8_t row)
{
    if (light[i] == row)
        return;
    light[i] = row;
    memcpy(colours[i], ramp + row * 30, 30);
    changed[i] = 1;
}

static void stripe_set(uint8_t row)
{
    if (stripe_row == row)
        return;
    stripe_row = row;
    memcpy(colours[STRIPE_BLOCK], stripe_ramp + (row << 3), 8);
    changed[STRIPE_BLOCK] = 1;
}

static void level_set(uint8_t l)
{
    if (level != l) {
        level = l;
        repaint = 1;
    }
}

/* Writes the background to the second ULA palette and shown to the second sprite palette.
 * It takes 6 of the 8 blank lines, so all the colours change where no line shows. */
static void colours_send(void) __naked __preserves_regs(iyl,iyh)
{
__asm
    nextreg 0x43,#0x4A          ; write the second ULA palette, show the second palettes
    nextreg 0x40,#0
    ld hl,(_back)
    ld b,#32
colours_send_back:
    ld a,l
    nextreg 0x44,a
    ld a,h
    nextreg 0x44,a
    djnz colours_send_back
    nextreg 0x43,#0x6A          ; write the second sprite palette
    nextreg 0x40,#0
    ld bc,#0x243B
    ld a,#0x44
    out (c),a
    inc b                       ; port 0x253B: the inc b before each outi keeps it there
    ld hl,#_shown
    ld a,#11                     ; KEYS
colours_send_block:
    REPT 32                     ; 16 entries
    inc b
    outi
    ENDR
    dec a
    jp nz,colours_send_block
    REPT 10                     ; entries 0 to 4 of the stripe
    inc b
    outi
    ENDR
    nextreg 0x43,#0x0A
    ret
__endasm;
}

/* The same routine in C, for reading. It is not compiled: it is too slow for the time.
static void colours_send(void)
{
    uint8_t i;
    const uint8_t *p = shown[0];

    ZXN_WRITE_REG(REG_PALETTE_CONTROL, 0x4A);
    ZXN_WRITE_REG(REG_PALETTE_INDEX, 0);
    for (i = 0; i < 32; ++i) {
        ZXN_WRITE_REG(REG_PALETTE_VALUE_16, back[0]);
        ZXN_WRITE_REG(REG_PALETTE_VALUE_16, back[1]);
    }
    ZXN_WRITE_REG(REG_PALETTE_CONTROL, 0x6A);
    ZXN_WRITE_REG(REG_PALETTE_INDEX, 0);
    for (i = 0; i < KEYS * 16 + 5; ++i) {
        ZXN_WRITE_REG(REG_PALETTE_VALUE_16, *p++);
        ZXN_WRITE_REG(REG_PALETTE_VALUE_16, *p++);
    }
    ZXN_WRITE_REG(REG_PALETTE_CONTROL, 0x0A);
}
*/

/* Works out what changed, waits for the blank lines and writes it. */
static void picture_frame(void)
{
    uint8_t i, send = repaint;

    if (moved)
        sprites_build();
    for (i = 0; i < BLOCKS; ++i)
        if (changed[i] | repaint) {
            darken(shown[i] + 2, colours[i], 15);
            changed[i] = 0;
            send = 1;
        }
    if (repaint)
        darken(back, ramp, 1);

    sp_scanline_wait(blank);

    if (send)
        colours_send();
    /* The sprites start far below the top of the picture, so they have more time. */
    if (moved) {
        z80_outp(PORT_SPRITE, 0);
        z80_otir(attrs, 0x57, 0);
        z80_otir(attrs + 256, 0x57, 0);
        z80_otir(attrs + 512, 0x57, 128);
    }
    moved = repaint = 0;
}

/* ---- the slide ---- */

/* 0 before start, most from start + length on, and in proportion between them. */
static uint8_t part(uint16_t start, uint16_t length, uint8_t most)
{
    if (now <= start)
        return 0;
    start = now - start;
    /* WORKAROUND(z88dk peep-414l4): start >= length ? most : start * most / length
     * compares without the high byte of start. */
    start = start * most / length;
    if (start > most)
        start = most;
    return (uint8_t)start;
}

static void down_set(uint8_t i, uint8_t y)
{
    if (down[i] != y) {
        down[i] = y;
        moved = 1;
    }
}

static void keys_frame(void)
{
    uint8_t i;
    uint16_t start = FIRST_AT, x, t;

    for (i = 0; i < KEYS; ++i, start += NEXT_AFTER) {
        t = now > start ? now - start : 0;
        x = t < SLIDE_TIME ? slide[t / SLIDE_STEP] : 0;
        if (away[i] != x) {
            away[i] = x;
            moved = 1;
        }
        light_set(i, part(start, LIGHT_TIME, ROW_LIT));
        /* The slide's last pixels are slow: the key goes down as it covers them. */
        t = start + SLIDE_TIME - 12;
        down_set(i, now >= t && now < t + SEAT_TIME);
        if (is_now(t))
            sound_down(i);
    }
}

/* ---- the call ---- */

/* The key or button that went down since the last call, as splash_show() returns it, or
 * 0. One that is held from before does not count. */
static uint16_t pressed(void)
{
    uint8_t i, v, new, mode;
    uint16_t port = 0xFEFE, hit = 0;

    for (i = 0; i < 8; ++i) {
        v = ~z80_inp(port) & 0x1F;
        new = v & ~rows_before[i];
        rows_before[i] = v;
        if (new)
            hit = SPLASH_KEY(i, new);
        port = port << 1 | 0x0100;
        port = port & 0xFF00 | 0xFE;
    }
    v = ~z80_inp(PORT_MOUSE) & (SP_MOUSE_LEFT | SP_MOUSE_RIGHT | SP_MOUSE_MIDDLE);
    mode = ZXN_READ_REG(REG_PERIPHERAL_1);
    if (SP_JOY_MODE_1(mode) == SP_JOY_KEMPSTON1 || SP_JOY_MODE_1(mode) == SP_JOY_MD1
        || SP_JOY_MODE_2(mode) == SP_JOY_KEMPSTON1 || SP_JOY_MODE_2(mode) == SP_JOY_MD1)
        v |= sp_joy1_read() & ~SP_JOY_DIRS;
    if (SP_JOY_MODE_1(mode) == SP_JOY_KEMPSTON2 || SP_JOY_MODE_1(mode) == SP_JOY_MD2
        || SP_JOY_MODE_2(mode) == SP_JOY_KEMPSTON2 || SP_JOY_MODE_2(mode) == SP_JOY_MD2)
        v |= sp_joy2_read() & ~SP_JOY_DIRS;
    new = v & ~buttons_before;
    buttons_before = v;
    if (new)
        hit = SPLASH_KEY(8, new);
    return hit;
}

static void layers_off(void)
{
    ZXN_WRITE_REG(REG_SPRITE_LAYER_SYSTEM, 0);
    ZXN_WRITE_REG(REG_ULA_CONTROL, 0x80);
    ZXN_WRITE_REG(REG_DISPLAY_CONTROL, 0);
    ZXN_WRITE_REG(REG_TILEMAP_CONTROL, 0);
    ZXN_WRITE_REG(REG_FALLBACK_COLOR, 0);
}

static void patterns_send(void)
{
    uint8_t g, n, rows, i;
    uint8_t *p = keys_bin;

    z80_outp(PORT_SPRITE, 0);
    for (g = 0; g < PATTERN_GROUPS * 2; g += 2) {
        rows = groups[g + 1];
        for (n = groups[g]; n; --n) {
            z80_otir(p, 0x5B, rows << 3);
            p += rows << 3;
            for (i = 128 - (rows << 3); i; --i)
                z80_outp(0x5B, 0);
        }
    }
}

void *splash_show(void)
{
    uint8_t irq = sp_irq_save(), speed, sound, i;
    uint16_t quit = 0;

    speed = ZXN_READ_REG(REG_TURBO_MODE) & 3;
    ZXN_WRITE_REG(REG_TURBO_MODE, 3);
    sound = ZXN_READ_REG(REG_PERIPHERAL_3);
    ZXN_WRITE_REG(REG_PERIPHERAL_3, sound | 0x02);      /* three AY chips */
    frame = 6;
    blank = BLANK_50HZ;
    if (sp_video_is_60hz()) {
        frame = 5;
        blank = BLANK_60HZ;
    }

    sp_scanline_wait(blank);
    ZXN_WRITE_REG(REG_COPPER_CONTROL_H, 0);
    layers_off();
    ZXN_WRITE_REG(REG_GLOBAL_TRANSPARENCY_COLOR, 0xE3);
    ZXN_WRITE_REG(REG_SPRITE_TRANSPARENCY_INDEX, 0);
    ZXN_WRITE_REG(REG_CLIP_WINDOW_CONTROL, 0x04);
    ZXN_WRITE_REG(REG_CLIP_WINDOW_ULA, 0);
    ZXN_WRITE_REG(REG_CLIP_WINDOW_ULA, 255);
    ZXN_WRITE_REG(REG_CLIP_WINDOW_ULA, 0);
    ZXN_WRITE_REG(REG_CLIP_WINDOW_ULA, 191);
    sp_spr_hide_all(0, 0);
    patterns_send();

    memset(voices, 0, sizeof(voices));
    noise = 0;
    memset(down, 0, sizeof(down));
    memset(away, 0, sizeof(away));
    memset(light, 255, sizeof(light));
    memset(shown, 0, sizeof(shown));
    for (i = 0; i < KEYS; ++i)
        light_set(i, 0);
    stripe_row = 255;
    stripe_set(0);
    now = 0;
    level = 0;
    moved = repaint = 1;
    memset(rows_before, 0xFF, sizeof(rows_before));
    buttons_before = 0xFF;
    pressed();

    /* The second palettes are black before they show. */
    picture_frame();
    ZXN_WRITE_REG(REG_ULA_CONTROL, 0);
    ZXN_WRITE_REG(REG_SPRITE_LAYER_SYSTEM, RSLS_SPRITES_VISIBLE | RSLS_SPRITES_OVER_BORDER);

    do {
        now += frame;
        if (quit) {
            level_set(level > 4 ? level - 4 : 0);
        } else {
            level_set(part(0, RISE_TIME, BLACK_STEPS) - part(LEAVE_AT, END_AT - LEAVE_AT, BLACK_STEPS));
            keys_frame();
            stripe_set(part(STRIPE_AT, STRIPE_TIME, STRIPE_ROWS - 1));
            sound_chord();
            quit = pressed();
        }
        picture_frame();
        sound_frame(quit != 0);
    } while (quit ? level : now < END_AT);

    sp_scanline_wait(blank);
    layers_off();
    sp_spr_hide_all(0, 0);
    memset(voices, 0, sizeof(voices));
    sound_frame(0);
    z80_outp(PORT_AY_REG, 0xFF);
    ZXN_WRITE_REG(REG_PALETTE_CONTROL, 0);
    ZXN_WRITE_REG(REG_SPRITE_TRANSPARENCY_INDEX, 0xE3);
    ZXN_WRITE_REG(REG_PERIPHERAL_3, sound);
    ZXN_WRITE_REG(REG_TURBO_MODE, speed);
    sp_irq_restore(irq);
    return (void *)quit;
}
