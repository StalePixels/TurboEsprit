/* The colours of the city. */
#include <string.h>
#include <intrinsic.h>
#include "../game.h"
#include "../view/space.h"
#include "front.h"

#define SIDE 24                 /* colours of one side of the street */

void *city_colours(void)
{
    const uint8_t *p = (const uint8_t *)(0x4000 + (uint16_t)(uint8_t)(theme * 4 + city) * THEME_CITY);
    uint8_t c;

    slot2_set(PAGE_SMALL);
    palette_set(FOR_LAYER2, (const uint8_t *)(0x4000 + (uint16_t)city * 512));
    memcpy(cycle_colours, (void *)(0x4000 + 3072 + city * 8), 8);
    slot2_set(PAGE_THEMES);
    intrinsic_di();
    colours_set(FOR_LAYER2, C_TOWER, p, 2);
    intrinsic_ei();
    p += 4;
    for (c = C_LEFT; c != C_PANEL; c += SIDE, p += SIDE * 2) {
        intrinsic_di();
        colours_set(FOR_LAYER2, c, p, SIDE);
        intrinsic_ei();
    }
    return 0;
}
