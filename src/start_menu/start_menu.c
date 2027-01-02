#include <stdint.h>
#include <arch/zxn.h>
#include <input.h>

#include "text_screen/text_screen.h"
#include "start_menu/start_menu.h"

#define ROW_TITLE   4
#define ROW_ITEMS   8           /* and every second row after it. Between them, the colours */
#define ROW_KEYS    29
#define LEFT        4
#define COL_VALUE   18
#define END         38          /* of a value, and of the bar */

/* The paper and ink pairs of the colours of a value: 8 for each item. */
#define PAIR_COLOURS 8

const char * const start_switch_names[2] = { "Off", "On" };

/* The paper of a pair. A game has sp_pal_9bit_load in page disk, where this code cannot
 * call it. */
static void colour_set(uint8_t index, const uint8_t *colour)
{
    uint8_t control = ZXN_READ_REG(REG_PALETTE_CONTROL);

    ZXN_NEXTREGA(REG_PALETTE_CONTROL, (control & 0x0F) | RPC_SELECT_TILEMAP_PALETTE_0);
    ZXN_NEXTREGA(REG_PALETTE_INDEX, index);
    ZXN_NEXTREGA(REG_PALETTE_VALUE_16, colour[0]);
    ZXN_NEXTREGA(REG_PALETTE_VALUE_16, colour[1]);
    ZXN_NEXTREGA(REG_PALETTE_CONTROL, control);
}

static void item_draw(const start_item_t *item, uint8_t n, uint8_t chosen)
{
    uint8_t row = ROW_ITEMS + n * 2, attr = chosen ? TEXT_BAR : TEXT_PLAIN, value, pair, i;
    const uint8_t *colour;

    for (i = LEFT - 1; i != END; ++i)
        text_screen_put(row, i, " ", attr);
    text_screen_put(row, LEFT, item->label, attr);
    if (item->kind != START_KIND_CHOICE)
        return;
    value = *(uint8_t *)item->data;
    text_screen_put(row, COL_VALUE, item->names[value], attr);
    /* a name that is too long ends with the bar */
    text_screen_put(row, END, "  ", TEXT_PLAIN);
    colour = item->colours + (uint16_t)value * item->each * 2;
    pair = PAIR_COLOURS + n * START_COLOURS_MAX;
    for (i = 0; i != item->each; ++i, ++pair, colour += 2) {
        colour_set(pair * 2, colour);
        text_screen_put(row + 1, COL_VALUE + i * 2, "  ", pair * 2);
    }
}

/* Returns 1 to start the game, 0 to go back. */
static uint8_t run(const start_menu_t *menu, uint8_t first)
{
    const start_item_t *shown[START_ITEMS_MAX], *item = menu->items;
    uint8_t n = 0, at = 0, i, k, to, *value;

    for (i = menu->count; i && n != START_ITEMS_MAX; --i, ++item)
        if (!item->needs || *item->needs)
            shown[n++] = item;
    if (!n)
        return first;
    for (;;) {
        text_screen_open(TEXT_SCREEN_40);
        text_screen_put(ROW_TITLE, LEFT, menu->title, TEXT_HEAD);
        for (i = 0; i != n; ++i)
            item_draw(shown[i], i, i == at);
        i = text_screen_label(ROW_KEYS, LEFT, "Q", "Up");
        i = text_screen_label(ROW_KEYS, i, "A", "Down");
        text_screen_label(ROW_KEYS, i, "O P", "Change");
        i = text_screen_label(ROW_KEYS + 1, LEFT, "ENTER", "Select");
        if (!first)
            text_screen_label(ROW_KEYS + 1, i, "SPACE", "Back");

        do {
            in_wait_nokey();
            do
                k = text_screen_key();
            while (!k);
            item = shown[at];
            to = at;
            if (k == TEXT_SPACE) {
                if (!first)
                    return 0;
            } else if (k == TEXT_UP) {
                if (at)
                    --to;
            } else if (k == TEXT_DOWN) {
                if (at + 1 != n)
                    ++to;
            } else if (item->kind == START_KIND_CHOICE) {
                value = item->data;
                if (k == TEXT_LEFT)
                    *value = (*value ? *value : item->count) - 1;
                else if (++*value == item->count)
                    *value = 0;
            } else if (k == TEXT_ENTER) {
                if (item->kind == START_KIND_GAME)
                    return 1;
                break;
            }
            item_draw(item, at, 0);
            at = to;
            item_draw(shown[at], at, 1);
        } while (1);
        if (item->page(item->data))
            return 1;
    }
}

void *start_menu_page(void *menu)
{
    return (void *)(uint16_t)run(menu, 0);
}

void *start_menu(const start_menu_t *menu)
{
    run(menu, 1);
    text_screen_close();
    /* the last key is not one for the game */
    in_wait_nokey();
    return 0;
}
