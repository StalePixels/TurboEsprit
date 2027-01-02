/* A menu before the game starts. The game gives the items in a table, and the
 * choices go to variables of the game:
 *
 *     static const start_item_t items[] = {
 *         START_GAME("Start"),
 *         START_SWITCH("Lives", &cheat_lives)
 *     };
 *     const start_menu_t main_menu = { "MY GAME", items, 2 };
 *
 *     start_menu(&main_menu);
 *
 * docs/library.md of SPO/OGE describes it. */
#ifndef START_MENU_H
#define START_MENU_H

#include <stdint.h>

#define START_ITEMS_MAX 10      /* that show in one menu */
#define START_COLOURS_MAX 8     /* under one value */

typedef struct {
    uint8_t kind;
    const char *label;
    void *data;                 /* the uint8_t variable, or the argument of the page */
    void *(*page)(void *);
    const uint16_t *needs;      /* 0, or the item is left out while this is 0 */
    const char * const *names;
    uint8_t count;
    const uint8_t *colours;
    uint8_t each;
} start_item_t;

typedef struct {
    const char *title;
    const start_item_t *items;
    uint8_t count;
} start_menu_t;

#define START_KIND_GAME   0
#define START_KIND_PAGE   1
#define START_KIND_CHOICE 2

/* Starts the game. */
#define START_GAME(label) \
    { START_KIND_GAME, label, 0, 0, 0, 0, 0, 0, 0 }

/* Opens a page: calls page(data), which draws a screen of its own and returns 0
 * to come back to the menu, or another value to start the game. */
#define START_PAGE(label, page, data) \
    { START_KIND_PAGE, label, data, page, 0, 0, 0, 0, 0 }

/* Opens another menu, such as a list of cheats. */
#define START_MENU(label, menu) START_PAGE(label, start_menu_page, (void *)(menu))

/* Off and on: 0 and 1 in a uint8_t. */
#define START_SWITCH(label, variable) \
    { START_KIND_CHOICE, label, variable, 0, 0, start_switch_names, 2, 0, 0 }

/* A choice of `count` names: 0 to count - 1 in a uint8_t. The menu shows 20
 * characters of a name. */
#define START_CHOICE(label, variable, names, count) \
    { START_KIND_CHOICE, label, variable, 0, 0, names, count, 0, 0 }

/* The same, with colours under the name: `each` of them for the first value,
 * then for the second. A colour is 2 bytes: RRRGGGBB, then the low bit of blue. */
#define START_COLOURS(label, variable, names, count, colours, each) \
    { START_KIND_CHOICE, label, variable, 0, 0, names, count, colours, each }

extern const char * const start_switch_names[2];

/* Shows a menu until the player starts the game. */
void *start_menu(const start_menu_t *menu);

/* The page of START_MENU. */
void *start_menu_page(void *menu);

#endif
