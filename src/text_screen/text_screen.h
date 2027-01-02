/* The screen that the start menu and the text reader share: the tilemap in text
 * mode, in the colours of game.cfg. docs/library.md of SPO/OGE has the memory,
 * the palette and the registers that it uses. */
#ifndef TEXT_SCREEN_H
#define TEXT_SCREEN_H

#include <stdint.h>

/* In page 11, which is in MMU3 while the screen is on. */
#define TEXT_SCREEN_MAP     0x6000      /* 5120 bytes */
#define TEXT_SCREEN_LETTERS 0x7400      /* 1024 bytes */
#define TEXT_SCREEN_FREE    0x7800      /* 2048 bytes, for the reader */

/* Rows are 0 to 31. A display at 60 Hz does not show rows 0 and 31, so nothing
 * goes there. */

#define TEXT_SCREEN_40      0           /* columns */
#define TEXT_SCREEN_80      0x40        /* RTC_80x32_MODE */

/* Attributes: the number of a paper and ink pair, times two. */
#define TEXT_PLAIN  0
#define TEXT_HEAD   2
#define TEXT_KEY    4
#define TEXT_BAR    6

/* What text_screen_key returns. */
#define TEXT_UP     1                   /* Q */
#define TEXT_DOWN   2                   /* A */
#define TEXT_LEFT   3                   /* O */
#define TEXT_RIGHT  4                   /* P */
#define TEXT_ENTER  5
#define TEXT_SPACE  6

/* --- in the page of the menu and the reader --------------------------------*/

/* Clears the screen, and turns it on when it is off. Returns 1 when it was on. */
uint8_t text_screen_open(uint8_t columns);

/* Puts back what was there before text_screen_open. */
void text_screen_close(void);

/* Writes text, to the end of the row at most. Returns the column after it. */
uint8_t text_screen_put(uint8_t row, uint8_t col, const char *s, uint8_t attr);

/* Writes the name of a key and what it does. Returns the column for the next. */
uint8_t text_screen_label(uint8_t row, uint8_t col, const char *key, const char *what);

/* The key that is down, or 0. */
uint8_t text_screen_key(void);

/* --- in page boot ----------------------------------------------------------*/

void *text_screen_on(void *columns);
void *text_screen_off(void);

#endif
