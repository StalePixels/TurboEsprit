/* Written by tools/art/pack_own.py. Pages of the data behind the program. */
#ifndef OWN_H
#define OWN_H

#define OWN_VIEW 0
#define OWN_VIEW_PAGES 50
#define OWN_PICS 50
#define OWN_PICS_PAGES 4
#define OWN_TILES 54
#define OWN_TILES_PAGES 81
#define OWN_DASH 135
#define OWN_DASH_PAGES 6
#define OWN_SMALL 141
#define OWN_SMALL_PAGES 1
#define OWN_THEMES 142
#define OWN_THEMES_PAGES 1
#define OWN_MENU 143
#define OWN_MENU_PAGES 11
#define OWN_PAGES 154

/* The pages in RAM. */
#define PAGE_FRONTS 64
#define PAGE_PICS 114
#define PAGE_SLOTS 118
#define PAGE_TILES 119
#define PAGE_THEMES 200
#define PAGE_FREE 201

/* The colour themes, in PAGE_THEMES: how many, the bytes of one city of one theme, where the names are and the
 * bytes of one, a list of their addresses with the page at 0x4000, and where the swatches are and the colours
 * of one: two walls, trim and glass, 2 bytes each. */
#define THEMES 8
#define THEME_CITY 244
#define THEME_NAMES 7808
#define THEME_NAME 20
#define THEME_LIST 7968
#define THEME_SWATCHES 7984
#define THEME_SWATCH 4

#endif
