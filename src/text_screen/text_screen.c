/* The part of the text screen that is in page boot, with the framework's
 * tilemap functions. */
#include <stdint.h>
#include <arch/zxn.h>

#include "mem/mem.h"
#include "tilemap/tilemap.h"
#include "palette/palette.h"
#include "layer2/layer2.h"
#include "spooge.h"
#include "text_screen/text_screen.h"

static const uint8_t pairs[] = {
    CFG_COL_BACKGROUND, CFG_COL_TEXT,
    CFG_COL_BACKGROUND, CFG_COL_TITLE,
    CFG_COL_KEY, CFG_COL_BACKGROUND,
    CFG_COL_BAR_BACKGROUND, CFG_COL_TITLE
};

/* The control register is the last, so the tilemap comes back complete. */
#define KEPT 4
static const uint8_t registers[KEPT] = {
    REG_TILEMAP_BASE_ADDRESS, REG_TILE_DEFINITIONS_BASE_ADDRESS,
    REG_DEFAULT_TILEMAP_ATTRIBUTE, REG_TILEMAP_CONTROL
};
static uint8_t kept[KEPT];
static uint8_t on, slot3, layer2;

void *text_screen_on(void *columns)
{
    uint8_t control = (uint8_t)(uint16_t)columns | RTC_ACTIVATE_TEXT_MODE, was = on, i;

    if (!was) {
        for (i = 0; i != KEPT; ++i)
            kept[i] = ZXN_READ_REG(registers[i]);
        layer2 = IO_LAYER_2_CONFIG & IL2C_SHOW_LAYER_2;
        slot3 = sp_mmu_slot_get(3);
        sp_mmu_slot_map(3, 11);
        on = 1;
        sp_pal_8bit_load(RPC_SELECT_TILEMAP_PALETTE_0, 0, pairs, sizeof(pairs));
        sp_font_rom_copy(SP_PTR(TEXT_SCREEN_LETTERS));
        sp_l2_hide();
    }
    sp_tmap_setup(SP_PTR(TEXT_SCREEN_MAP), TEXT_SCREEN_MAP >> 8, TEXT_SCREEN_LETTERS >> 8, 0, control);
    for (i = 0; i != SP_TMAP_ROWS; ++i)
        sp_tmap_blank(i, 0, 80, ' ', TEXT_PLAIN);
    ZXN_WRITE_REG(REG_TILEMAP_CONTROL, control | RTC_ENABLE_TILEMAP);
    return (void *)(uint16_t)was;
}

void *text_screen_off(void)
{
    uint8_t i;

    for (i = 0; i != KEPT; ++i)
        ZXN_WRITE_REG(registers[i], kept[i]);
    sp_mmu_slot_map(3, slot3);
    if (layer2)
        sp_l2_show();
    on = 0;
    return 0;
}
