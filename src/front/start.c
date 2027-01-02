/* The menu before the game, once after the data is loaded. */
#include <stdint.h>
#include "mem/mem.h"
#include "spooge.h"
#include "../game.h"
#include "../rules/rules.h"
#include "../start_menu/start_menu.h"
#include "../text_reader/text_reader.h"
#include "front.h"

/* In PAGE_THEMES, which is in slot 2 while the menu shows. */
#define NAMES ((const char * const *)(0x4000 + THEME_LIST))
#define SWATCHES ((const uint8_t *)(0x4000 + THEME_SWATCHES))

static const start_item_t cheat_items[] = {
    START_SWITCH("Lives", &cheat_lives),
    START_SWITCH("Fuel", &cheat_fuel),
    START_SWITCH("Cool engine", &cheat_cool),
    START_SWITCH("Safe hit-car", &cheat_safe)
};
static const start_menu_t cheats = { "CHEATS", cheat_items, 4 };

static const start_item_t items[] = {
    START_GAME("Start"),
    START_TEXT("README", &readme),
    START_TEXT("Instructions", &guide),
    START_MENU("Cheats", &cheats),
    START_COLOURS("City colours", &theme, NAMES, THEMES, SWATCHES, THEME_SWATCH)
};
static const start_menu_t menu = { "TURBO ESPRIT", items, 5 };

/* The instructions, an original file. */
static void guide_read(void)
{
    orig_read_t want;           /* on the stack: a request is in main memory */

    want.file = ORIG_GUIDE;
    want.pos = 0;
    want.len = (uint16_t)orig_maps[ORIG_GUIDE].size;
    want.page = guide.page;
    want.off = 0;
    if (sp_far8_ptr(orig_read, &want, SPO_PAGE_DISK) == SPO_OK)
        guide.length = want.len;
}

/* Interrupts are off, and the ROM and the system's own pages are mapped. */
void *start_run(void)
{
    sp_far8_ptr(readme_load, &readme, SPO_PAGE_DISK);
    guide_read();
    slot2_set(PAGE_THEMES);
    start_menu(&menu);
    slot2_set(10);
    return 0;
}
