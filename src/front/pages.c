/* The pages before and after a race: the city, the menu, the keys, the tables. */
#include <string.h>
#include "../game.h"
#include "../rules/rules.h"
#include "front.h"

#define CITY_PAGE 0xFD1D        /* the pages of text: see words.c */
#define MENU_PAGE 0xFA21
#define MENU_SKILL 0xFA38       /* the digit in it */
#define KEYS_PAGE 0xFBE6
#define TABLE_PAGE 0xF876
#define ANY_KEY 0xF8F8
#define ERROR_PAGE 0xFB7A
#define FOUR_PAGE 0xFB26        /* the 4 of "1 to 4" */
#define SKILL_PAGE 0x73EB
#define PRACTICE_PAGE 0x73DA
#define FIRST_TABLES 0xF757
#define CITY_LETTERS 0xFD23

#define DOWN 3                  /* rows from the top */

/* A table: the last one, then seven, the best one at the end. */
typedef struct {
    uint8_t name[7];
    uint8_t skill;
    uint16_t value;
} line_t;

static line_t tables[2][8];
static uint8_t skill;           /* 0 to 3 */

static const char key_names[] = "cZXCVASDFGQWERT1234509876POIUYeLKJHsyMNB><$^@";

static void name_of(uint8_t code, uint8_t x, uint8_t y, uint8_t colour)
{
    uint8_t c = code ? key_names[code - 1] : ' ', d = ' ';

    switch (c) {
    case 'c': c = 'C'; d = 'S'; break;
    case 'y': c = 'S'; d = 'S'; break;
    case 'e': c = 'E'; d = 'N'; break;
    case 's': c = 'S'; d = 'P'; break;
    }
    text_put(x, y, c, colour);
    text_put(x + 1, y, d, colour);
}

static void keys_up(void)
{
    while (key_now())
        frame_wait();
}

/* Waits for a key and plays the music. */
static uint8_t key_wait(void)
{
    uint8_t k;

    keys_up();
    do {
        frame_wait();
        if (!tune_on)
            tune(TUNE_MENU + (frames & 1));
        k = key_now();
    } while (!k);
    sound(SND_ARROW);
    return k;
}

/* The digit of a key, or 255. */
static uint8_t digit_of(uint8_t code)
{
    uint8_t c = code ? key_names[code - 1] : 0;

    return c >= '0' && c <= '9' ? c - '0' : 255;
}

static void clear(void)
{
    text_clear(0, 32);
}

static uint8_t city_page(void)
{
    uint8_t n;

    clear();
    page_of(CITY_PAGE, DOWN, 7);
    do
        n = digit_of(key_wait());
    while (n < 1 || n > 4);
    return n - 1;
}

static void keys_page(void)
{
    uint8_t n, k, i;

    clear();
    page_of(KEYS_PAGE, DOWN, 7);
    for (n = 0; n < 7; ++n)
        name_of(controls[n], 23, (n * 2) + 5 + DOWN, 1);
    for (n = 0; n < 7; ++n) {
        text_put(23, n * 2 + 5 + DOWN, '?', 3);
        text_put(24, n * 2 + 5 + DOWN, ' ', 3);
again:
        k = key_wait();
        for (i = 0; i < n; ++i)
            if (controls[i] == k)
                goto again;
        controls[n] = k;
        name_of(k, 23, n * 2 + 5 + DOWN, 2);
    }
    key_wait();
}

static void table_lines(uint8_t which)
{
    const line_t *t = &tables[which][7];
    uint8_t n, k, y = 7 + DOWN, colour;

    word_change(0x8B, which ? 0x8C : 0x8B);
    page_of(TABLE_PAGE, DOWN, 7);
    word_change(0, 0);
    for (n = 0; n < 8; ++n, --t, ++y) {
        colour = n == 7 ? 5 : n ? 2 : 1;
        for (k = 0; k < 7; ++k)
            text_put(10 + k, y, t->name[k], colour);
        text_put(20, y, t->skill, colour);
        text_number(24, y, t->value, 5, colour);
        text_put(29, y, '0', colour);
    }
}

static void table_page(uint8_t which)
{
    clear();
    table_lines(which);
    page_of(ANY_KEY, DOWN, 7);
    key_wait();
}

/* Seven letters at a line of a table. */
static void name_ask(line_t *t, uint8_t y)
{
    uint8_t n = 0, k, c;

    memset(t->name, ' ', 7);
    for (;;) {
        for (k = 0; k < 7; ++k)
            text_put(10 + k, y, k == n ? '_' : t->name[k], 1);
        k = key_wait();
        c = key_names[k - 1];
        if (c == 'e' || k > 40)
            break;
        if (c == '0' && shift_down()) {
            if (n)
                t->name[--n] = ' ';
            continue;
        }
        if (c == 's')
            c = ' ';
        if (c >= 'a' || n == 7)
            continue;
        t->name[n++] = c;
    }
    for (k = 0; k < 7; ++k)
        text_put(10 + k, y, t->name[k], 1);
}

/* The race is over. The score less the penalty goes to one table or to the other. */
static void result(void)
{
    uint8_t which = g.score < g.penalty, n;
    uint16_t v = which ? g.penalty - g.score : g.score - g.penalty;
    line_t *t = tables[which];

    t[0].value = v;
    t[0].skill = '1' + skill;
    tables[!which][0].value = 0;
    tables[!which][0].skill = '1' + skill;
    for (n = 0; n < 7 && v >= t[n + 1].value; ++n)
        if (n)
            t[n] = t[n + 1];
    if (!n)
        return;
    memset(t[n].name, ' ', 7);
    t[n].skill = '1' + skill;
    t[n].value = v;
    clear();
    table_lines(which);
    name_ask(&t[n], 7 + DOWN + 7 - n);
    table_page(which);
}

static void failed(void)
{
    clear();
    page_of(ERROR_PAGE, DOWN, 3);
    key_wait();
}

/* The menu. Returns when a race starts. */
void *front_run(void *first)
{
    uint8_t n;

    picture_show(PICTURE_MENU);
    if (first) {
        original_copy(tables, FIRST_TABLES, sizeof tables);
        city = city_page();
    } else if (g.play)
        result();
    for (;;) {
        clear();
        page_of(MENU_PAGE, DOWN, 7);
        text_put(27, 4 + DOWN, '1' + skill, 1);
        text_put(9, 26, '0', 5);
        letters_put(14, 26, CITY_LETTERS, 13, 5);
        n = digit_of(key_wait());
        switch (n) {
        case 0:
            city = city_page();
            break;
        case 1:
            page_of(FOUR_PAGE, DOWN, 1);
            text_put(27, 4 + DOWN, '?', 3);
            do
                n = digit_of(key_wait());
            while (n < 1 || n > 4);
            skill = n - 1;
            break;
        case 2:
            keys_page();
            break;
        case 3:
        case 4:
            table_page(n - 3);
            break;
        case 5:
            if (tables_file(tables, sizeof tables, 1))
                failed();
            break;
        case 6:
            if (tables_file(tables, sizeof tables, 0))
                failed();
            break;
        case 7:
        case 8:
            race_skill = skill;
            race_play = n == 8;
            clear();
            keys_up();
            return 0;
        }
    }
}

/* Before a life: the skill and the lives, or that it is practice. */
void *life_show(void)
{
    uint8_t x, y;

    for (y = 4; y < 11; ++y)
        for (x = 8; x < 32; ++x)
            text_put(x, y, ' ', ON_BLACK);
    if (g.play) {
        page_of(SKILL_PAGE, 1, ON_BLACK);
        text_put(21, 6, '1' + skill, ON_BLACK);
        text_put(21, 8, '0' + g.lives, ON_BLACK);
    } else
        page_of(PRACTICE_PAGE, 1, ON_BLACK);
    return 0;
}
