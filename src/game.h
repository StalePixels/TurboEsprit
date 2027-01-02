#ifndef GAME_H
#define GAME_H

#include <stdint.h>
#include <arch/zxn.h>
#include "own.h"

/* --- banks and pages -------------------------------------------------------*/
#define RULES_BANK 16
#define VIEW_BANK 17
#define FRONT_BANK 18
#define NOISE_BANK 19
#define STREETS_BANK 22         /* the other half of the rules */
#define SPLASH_BANK 21          /* until boot_run. Then its pages are SPO_PAGE_PICS and one of dash_pages[] */
#define PICTURES 3              /* one shows, one waits for the next frame, one is drawn */
#define PAGE_A 18               /* 10 pages each */
#define PAGE_B 48
#define PAGE_C 210
#define PAGE_ORIG 58            /* the original from 0x6000 on, each byte at its own place in a page */
#define PAGE_WORLD 63           /* world_t of the rules, at 0x4000 */
#define PAGE_BOARD 46           /* the board, at 0x6000 */
#define PAGE_SPARE 47
#define PAGE_SMALL 30           /* colours and letters: small() in tools/art/pack_own.py */
/* own.h has the pages of what tools/art makes: PAGE_FRONTS on (view.bin), PAGE_PICS
 * (pics.bin), PAGE_SLOTS (for each tile, the pattern that has it), PAGE_TILES (tiles.bin),
 * PAGE_THEMES (theme_page() in tools/art/pack_own.py). Two texts come after it. */
#define PAGE_README PAGE_FREE   /* README.TXT */
#define PAGE_GUIDE (PAGE_FREE + 1)      /* the instructions, file ORIG_GUIDE of game.cfg */
#define ORIG_GUIDE 1
#define PAGE_NUMBERS (PAGE_FRONTS + 3)
#define PAGE_ROWS (PAGE_FRONTS + 4)
#define PAGE_GROUND (PAGE_FRONTS + 10)
/* dash.bin is in pages 220 to 223, 43 and 31: dash_pages[] */

/* --- fixed places in main memory -------------------------------------------*/
#define VECTORS 0xBFE0          /* 32 bytes, over the stack */
#define PUSHES 0xBB00           /* code that street.asm makes */
#define TEXT 0x6000             /* the tilemap, 40 x 32, 2 bytes each */
#define LETTERS 0x6C00
#define FILE_BUFFER 0x7000      /* in the same page, 11 */

#define slot0_set(page) ZXN_NEXTREGA(REG_MMU0, (page))
#define slot1_set(page) ZXN_NEXTREGA(REG_MMU1, (page))
#define slot2_set(page) ZXN_NEXTREGA(REG_MMU2, (page))
#define slot3_set(page) ZXN_NEXTREGA(REG_MMU3, (page))

/* --- shared by all banks, in main memory -----------------------------------*/
extern volatile uint8_t frames;         /* counts the frames */

/* What goes with a picture. There are two: one is made, and the interrupt shows the
 * other at the next frame when ready is 1. */
typedef struct {
    uint8_t page;
    uint8_t sprites;            /* how many */
    uint8_t cycle[64];          /* the colours of the lines and the pavement */
} show_t;
/* Their sprites are in the second page of the noise bank, 5 bytes each: the interrupt has that
 * bank in slots 6 and 7. The view writes them through slot 1. */
#define PAGE_ATTRIBUTES (NOISE_BANK * 2 + 1)
#define ATTRIBUTES(n) ((n) ? 0x280 : 0)

extern show_t shows[2];
extern show_t *made;
extern volatile uint8_t ready;
extern uint8_t back_page, back_number;  /* the picture that is drawn: its page, and 0 to 2 */
extern uint8_t cycle_colours[4][2];     /* a line, the road, the edge of a slab, a slab */
extern uint8_t arrows;                  /* lit: 1 left, 2 right */

extern uint8_t city;                    /* 0 to 3 */
extern uint8_t theme;                   /* the colours of the houses: 0 to THEMES - 1. They change when a race starts */
extern const uint8_t dash_pages[6];

void *machine_set(void);                /* boot/machine.c: once, after the data is loaded */

void sprites_send(const uint8_t *from, uint8_t n, uint8_t before) __z88dk_callee;

/* noise/: the interrupt calls noise_tick 50 or 60 times a second */
void noise_tick(void);
void *noise_start(void *what);          /* SND_ */
void *tune_start(void *which);          /* 0 and 1 for the menus, 2 before a life, TUNE_NONE */
#define TUNE_NONE 255
extern volatile uint8_t tune_on;
extern int8_t engine;                   /* the speed of the car, or -128: silent */
extern uint8_t engine_revs, squeal;

#endif
