#ifndef FRONT_H
#define FRONT_H

#include <stdint.h>
#include "../text_reader/text_reader.h"

/* dash.c: the dashboard of the picture that is drawn */
void *dash_show(void);                  /* all of it */
void *dash_frame(void);                 /* what moves */

/* map.c */
void *map_draw(void);

/* city.c */
void *city_colours(void);               /* the palette of the street, by city and theme */

/* words.c */
void page_of(uint16_t at, uint8_t rows_down, uint8_t colour);
void word_put(uint8_t x, uint8_t y, uint8_t word, uint8_t colour);
void word_change(uint8_t from, uint8_t to);
void letters_put(uint8_t x, uint8_t y, uint16_t at, uint8_t n, uint8_t colour);
void *message_show(void);
void *score_show(void);

/* start.c */
void *start_run(void);                  /* the menu before the game */

/* pages.c */
void *front_run(void *first);           /* first: not 0 when the program starts */
void *life_show(void);

/* --- main.c does these for them ---------------------------------------------*/
typedef struct {
    uint8_t what, who, where;
} message_t;
extern message_t message;
extern text_file_t readme, guide;        /* the texts of the menu before the game */
extern uint8_t controls[7];             /* the keys, in the order of the bits of `keys` */
extern uint8_t race_skill, race_play;
extern uint8_t up;                      /* the rows that all goes up by on a display of 60 Hz */
extern uint8_t map_x, map_y;            /* the junction at the lower left of the map */

#define ON_BLACK 8                      /* a colour of text with a black ground */
void text_put(uint8_t x, uint8_t y, uint8_t c, uint8_t colour);
void text_clear(uint8_t y, uint8_t rows);
void text_number(uint8_t x, uint8_t y, uint16_t n, uint8_t digits, uint8_t colour);
uint8_t key_now(void);                  /* 1 to 40: row * 5 + place, 41 to 45: the joystick, or 0 */
uint8_t shift_down(void);
void frame_wait(void);
void original_copy(void *to, uint16_t at, uint16_t n);
uint8_t tables_file(void *data, uint16_t n, uint8_t write);
uint8_t map_exits(uint8_t x, uint8_t y);
#define FOR_LAYER2 0x10                 /* a palette */
#define FOR_SPRITES 0x20
#define FOR_TEXT 0x30
/* n colours of 2 bytes from index on. Interrupts must be off. */
void colours_set(uint8_t select, uint8_t index, const uint8_t *from, uint8_t n);
void palette_set(uint8_t select, const uint8_t *from);  /* all 256 */
#define PICTURE_MENU 0
void picture_show(uint8_t which);
#define TUNE_MENU 0                     /* two of them */
#define TUNE_LIFE 2
void tune(uint8_t which);

#endif
