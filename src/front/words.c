/* The words of the original, from the player's own file. They go to the tilemap. */
#include "../game.h"
#include "../rules/rules.h"
#include "front.h"

#define WORDS 0xA98F            /* words, one after the other: the last letter has its top bit set */

/* A byte of the original. Its page stays in slot 3. */
static uint8_t from(uint16_t at)
{
    slot3_set(PAGE_ORIG + (uint8_t)((at >> 13) - 3));
    return *(const uint8_t *)(0x6000 | (at & 0x1FFF));
}

static uint8_t column, line, colour;
static uint8_t change_from, change_to;  /* a word that stands for another one */

static void put(uint8_t c)
{
    if (column < 40)
        text_put(column, line, c, colour);
    ++column;
}

/* A letter, or a word from its number on. Returns how many letters. */
static uint8_t say_one(uint8_t c, uint8_t show)
{
    uint16_t at = WORDS;
    uint8_t n = 0;

    if (c < 0x80) {
        if (show)
            put(c);
        return 1;
    }
    if (c == change_from)
        c = change_to;
    for (c &= 0x7F; c; --c)
        while (!(from(at++) & 0x80))
            ;
    do {
        c = from(at++);
        if (show)
            put(c & 0x7F);
        ++n;
    } while (!(c & 0x80));
    return n;
}

/* A page of text: how many letters, then letters, places (0xFF, x, y) and steps (0xFE, x). 0x8F and a
 * colour at the start clear the screen. */
void page_of(uint16_t at, uint8_t rows_down, uint8_t with)
{
    uint8_t n, c;

    colour = with;
    if (from(at) == 0x8F)
        at += 2;
    while ((n = from(at++)) != 0 && n < 0x80)
        while (n) {
            c = from(at++);
            if (c == 0xFF) {
                column = (from(at) >> 3) + 4;
                line = (from(at + 1) >> 3) + rows_down;
                at += 2;
            } else if (c == 0xFE)
                column += from(at++) >> 3;
            else {
                say_one(c, 1);
                --n;
            }
        }
}

void word_put(uint8_t x, uint8_t y, uint8_t word, uint8_t with)
{
    column = x;
    line = y;
    colour = with;
    say_one(word, 1);
}

void word_change(uint8_t a, uint8_t b)
{
    change_from = a;
    change_to = b;
}

/* Letters at a place of the original, as they are. */
void letters_put(uint8_t x, uint8_t y, uint16_t at, uint8_t n, uint8_t with)
{
    column = x;
    line = y;
    colour = with;
    for (; n; --n)
        put(from(at++));
}

/* --- the line of messages ---------------------------------------------------*/

/* Where each one is: x, how many letters, the letters. In the order of SAY_. */
static const uint16_t messages[] = {
    0, 0, 0x74AB, 0x9400, 0x9429, 0x9441, 0x947C, 0x948D, 0x94B5, 0xBA48, 0xDEBF, 0xDF60, 0xDF81, 0xDFAD, 0xE011, 0xB22D, 0xF713, 0xF725
};
static const uint8_t who_words[] = { 0x8A, 0x88, 0x89 };

#define MESSAGE_LINE 31

void *message_show(void)
{
    uint8_t what = message.what, n, k, c, wide = 0;
    uint16_t at, p;

    text_clear(MESSAGE_LINE, 1);
    if (what == SAY_VIEW && (g.map & 1)) {
        p = 0xFDBD + city * 4;
        at = from(p) | (uint16_t)from(p + 1) << 8;
        letters_put(12, MESSAGE_LINE, at, 16, 2);
        return 0;
    }
    if (what == SAY_VIEW) {
        /* The way that we look, or that the road goes out of the city. */
        c = ((g.jx | g.jy) & 0xE0) && (g.heading & 1 ? g.heading == (g.jx & 0x80 ? 3 : 1) : g.heading == (g.jy & 0x80 ? 2 : 0));
        at = c ? 0xBB0B : 0xBB00;
        n = from(at + 1) - 1;
        word_put(c ? 12 : 15, MESSAGE_LINE, 0x81 + g.heading, 2);
        for (at += 3; n; --n)
            say_one(from(at++), 1);
        return 0;
    }
    at = messages[what] + 1;
    n = from(at++);
    for (k = 0; k < n; ++k) {
        c = from(at + k);
        wide += c >= 0xC0 ? 2 : c && c < 0x80 ? 1 : c ? say_one(c, 0) : k ? 1 : say_one(who_words[message.who], 0);
    }
    column = wide < 40 ? (40 - wide) >> 1 : 0;
    line = MESSAGE_LINE;
    colour = what == SAY_BANG || what == SAY_LOTUS || what == SAY_GAME_OVER ? 3 : what < SAY_REPAIRED ? 1 : 2;
    for (k = 0; k < n; ++k) {
        c = from(at + k);
        if (c >= 0xC0) {
            c = message.where & 0x7F;
            if (c > 9)
                put('0' + c / 10);
            put('0' + c % 10);
            ++k;                        /* it is two bytes: a number */
            continue;
        }
        if (!c)
            c = k ? (message.where & 0x80 ? 'E' : 'N') : who_words[message.who];
        say_one(c, 1);
    }
    return 0;
}

/* The line with penalty and score. */
void *score_show(void)
{
    word_put(4, 30, 0x8C, 0);
    text_number(12, 30, g.penalty, 5, 7);
    text_put(17, 30, '0', 7);
    word_put(20, 30, 0x8B, 0);
    text_number(27, 30, g.score, 5, 7);
    text_put(32, 30, '0', 7);
    return 0;
}
