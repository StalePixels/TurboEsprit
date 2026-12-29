#ifndef FRONT_H
#define FRONT_H

#include <stdint.h>

/* dash.c: the dashboard of the picture that is drawn */
void *dash_show(void);                  /* all of it */
void *dash_frame(void);                 /* what moves */

/* map.c */
void *map_draw(void);

/* words.c */
void page_of(uint16_t at, uint8_t rows_down, uint8_t colour);
void word_put(uint8_t x, uint8_t y, uint8_t word, uint8_t colour);
void word_change(uint8_t from, uint8_t to);
void letters_put(uint8_t x, uint8_t y, uint16_t at, uint8_t n, uint8_t colour);
void *message_show(void);
void *score_show(void);

/* pages.c */
void *front_run(void *first);           /* first: not 0 when the program starts */
void *life_show(void);

/* --- main.c does these for them ---------------------------------------------*/
typedef struct {
    uint8_t what, who, where;
} message_t;
extern message_t message;
extern uint8_t controls[7];             /* the keys, in the order of the bits of `keys` */
extern uint8_t race_skill, race_play;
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
#define PICTURE_MENU 0
void picture_show(uint8_t which);
#define TUNE_MENU 0                     /* two of them */
#define TUNE_LIFE 2
void tune(uint8_t which);

#endif
