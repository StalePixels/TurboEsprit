/* The part of the text screen that is in the page of the menu and the reader:
 * their texts are there too. */
#include <stdint.h>
#include <input.h>

#include "mem/mem.h"
#include "spooge.h"
#include "text_screen/text_screen.h"

static uint8_t columns;

uint8_t text_screen_open(uint8_t mode)
{
    columns = mode == TEXT_SCREEN_40 ? 40 : 80;
    return (uint8_t)(uint16_t)sp_far8_ptr(text_screen_on, (void *)(uint16_t)mode, SPO_PAGE_BOOT);
}

void text_screen_close(void)
{
    sp_far8(text_screen_off, SPO_PAGE_BOOT);
}

uint8_t text_screen_put(uint8_t row, uint8_t col, const char *s, uint8_t attr)
{
    uint8_t *to = SP_PTR(TEXT_SCREEN_MAP) + ((uint16_t)row * columns + col) * 2;

    for (; *s && col < columns; ++s, ++col) {
        *to++ = *s;
        *to++ = attr;
    }
    return col;
}

uint8_t text_screen_label(uint8_t row, uint8_t col, const char *key, const char *what)
{
    col = text_screen_put(row, col, key, TEXT_HEAD);
    return text_screen_put(row, col + 1, what, TEXT_PLAIN) + 3;
}

uint8_t text_screen_key(void)
{
    /* What in_inkey gives, and what this returns. 8 to 11 are the cursor keys. */
    static const uint8_t keys[] = {
        11, TEXT_UP, 'q', TEXT_UP, 'Q', TEXT_UP,
        10, TEXT_DOWN, 'a', TEXT_DOWN, 'A', TEXT_DOWN,
        8, TEXT_LEFT, 'o', TEXT_LEFT, 'O', TEXT_LEFT,
        9, TEXT_RIGHT, 'p', TEXT_RIGHT, 'P', TEXT_RIGHT,
        13, TEXT_ENTER, ' ', TEXT_SPACE, 0
    };
    const uint8_t *p = keys;
    uint8_t k = (uint8_t)in_inkey();

    for (; *p; p += 2)
        if (*p == k)
            return p[1];
    return 0;
}
