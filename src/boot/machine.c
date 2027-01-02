/* The layers, their palettes and the letters, once at the start. */
#include <string.h>
#include "../game.h"
#include "../view/space.h"
#include "../front/front.h"

void *machine_set(void)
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
    return 0;
}
