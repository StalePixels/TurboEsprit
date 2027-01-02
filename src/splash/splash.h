/* The Stale Pixels splash. See splash.c for what it uses and what it leaves behind.
 *
 * Call it from main memory:
 *     sp_far16(splash_show, SP_BANK16(21));
 */
#ifndef SPLASH_H
#define SPLASH_H

#include <stdint.h>

/* What splash_show() returns for a key: row 0 is CAPS SHIFT to V, row 3 is 1 to 5, row 7
 * is SPACE to B, and bit 0 of bits is the outer key. Row 8 is a mouse or joystick button. */
#define SPLASH_KEY(row, bits) ((uint16_t)((row) + 1) << 8 | (bits))

/* Shows the splash and returns when the screen is black: 0 at its end, or the
 * SPLASH_KEY() of the key or button that ended it early. */
void *splash_show(void);

#endif
