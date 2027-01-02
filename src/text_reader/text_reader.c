#include <stdint.h>
#include <input.h>

#include "mem/mem.h"
#include "irq/irq.h"
#include "text_screen/text_screen.h"
#include "text_reader/text_reader.h"

#define TOP         2           /* the first row of the text */
#define ROWS        26
#define LEFT        7
#define WIDTH       66
#define ROW_KEYS    30

/* Where each row of the text starts. PART: it is a part of a longer line. */
#define STARTS      ((uint16_t *)SP_PTR(TEXT_SCREEN_FREE))
#define STARTS_MAX  1024
#define PART        0x8000

static const text_file_t *text;
static uint16_t size;
static uint8_t mapped;          /* the page in MMU2 */
static uint8_t line[WIDTH];     /* a row, with spaces to its end */
static uint8_t ended;           /* the row goes to the end of its line */

static uint8_t byte_at(uint16_t at)
{
    uint8_t page = text->page + (uint8_t)(at >> 13);

    if (page != mapped) {
        mapped = page;
        sp_mmu_slot_map(2, page);
    }
    return *SP_PTR(0x4000 | (at & 0x1FFF));
}

/* Makes the row that starts at `at`, and returns where the next one starts. A
 * line ends with LF, CR or both. */
static uint16_t row_make(uint16_t at)
{
    uint8_t col = 0, space = 0, word = 0, c;
    uint16_t after = 0;         /* the last space, and the byte after it */

    ended = 1;
    while (at != size) {
        c = byte_at(at++);
        if (c == '\n')
            break;
        if (c == '\r') {
            if (at != size && byte_at(at) == '\n')
                ++at;
            break;
        }
        if (c <= ' ') {
            if (word) {
                space = col;
                after = at;
            }
            if (col == WIDTH)
                continue;
            c = ' ';
        } else {
            if (col == WIDTH) {
                ended = 0;
                if (space) {
                    col = space;
                    at = after;
                } else
                    --at;
                break;
            }
            word = 1;
            if (c & 0x80)
                c = '?';
        }
        line[col++] = c;
    }
    while (col != WIDTH)
        line[col++] = ' ';
    return at;
}

/* Fills STARTS, and returns how many rows there are. */
static uint16_t rows_find(void)
{
    uint16_t at = 0, rows = 0, start;
    uint8_t part = 0;

    while (at != size && rows != STARTS_MAX) {
        start = at;
        at = row_make(at);
        if (!ended)
            part = 1;
        STARTS[rows++] = part ? start | PART : start;
        if (ended)
            part = 0;
    }
    return rows;
}

/* A heading has capitals and no small letters, and is not wrapped. */
static uint8_t line_attr(void)
{
    uint8_t attr = TEXT_PLAIN, i, c;

    for (i = 0; i != WIDTH; ++i) {
        c = line[i];
        if (c >= 'a' && c <= 'z')
            return TEXT_PLAIN;
        if (c >= 'A' && c <= 'Z')
            attr = TEXT_HEAD;
    }
    return attr;
}

static void text_draw(uint16_t first, uint16_t rows)
{
    uint8_t *to = SP_PTR(TEXT_SCREEN_MAP + (TOP * 80 + LEFT) * 2), row, i, attr;
    uint16_t start;

    for (row = 0; row != ROWS && first != rows; ++row, ++first) {
        start = STARTS[first];
        row_make(start & ~PART);
        attr = start & PART ? TEXT_PLAIN : line_attr();
        for (i = 0; i != WIDTH; ++i) {
            *to++ = line[i];
            *to++ = attr;
        }
        to += (80 - WIDTH) * 2;
    }
}

void *text_reader(void *what)
{
    uint8_t was = text_screen_open(TEXT_SCREEN_80), old = sp_mmu_slot_get(2), k, c;
    uint16_t at = 0, rows, last, to;

    c = text_screen_label(ROW_KEYS, LEFT, "Q", "Up");
    c = text_screen_label(ROW_KEYS, c, "A", "Down");
    c = text_screen_label(ROW_KEYS, c, "O", "Page up");
    c = text_screen_label(ROW_KEYS, c, "P", "Page down");
    text_screen_label(ROW_KEYS, c, "SPACE", "Back");

    text = what;
    size = text->length > TEXT_LENGTH_MAX ? TEXT_LENGTH_MAX : text->length;
    mapped = old;
    rows = rows_find();
    last = rows > ROWS ? rows - ROWS : 0;
    text_draw(0, rows);
    in_wait_nokey();
    while ((k = text_screen_key()) != TEXT_SPACE) {
        to = at;
        if (k == TEXT_UP && at)
            --to;
        else if (k == TEXT_DOWN && at != last)
            ++to;
        else if (k == TEXT_LEFT)
            to = at > ROWS - 1 ? at - (ROWS - 1) : 0;
        else if (k == TEXT_RIGHT)
            to = at + (ROWS - 1) < last ? at + (ROWS - 1) : last;
        if (to != at) {
            at = to;
            text_draw(at, rows);
        }
        /* a line each 3 frames, 3 pages a second */
        sp_frame_wait(k == TEXT_LEFT || k == TEXT_RIGHT ? 16 : 3);
    }
    sp_mmu_slot_map(2, old);
    if (!was)
        text_screen_close();
    /* the key is not one for the menu or the game */
    in_wait_nokey();
    return 0;
}
