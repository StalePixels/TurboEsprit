#ifndef VIEW_H
#define VIEW_H

#include <stdint.h>
#include "space.h"
#include "sprites.h"

/* street.asm */
extern uint8_t wall_x, wall_n, wall_page, wall_right, wall_long, wall_rows;
extern uint16_t wall_add, wall_table, wall_last, wall_distance, wall_roofs;
extern uint8_t face_y, face_low, face_row, face_list[16];
extern uint16_t face_u, face_step;
extern uint8_t row_y, row_n, row_page, row_colour;
extern uint16_t row_from;
extern uint8_t sky_rows[136];
void pushes_make(void);
void walls_draw(void);
void stems_draw(void);
void face_draw(void);
void end_draw(void);
void row_copy(void);
void row_fill(void);
void row_line(void);

/* tiles.asm */
extern uint16_t pic_from;
extern int16_t pic_x, pic_y, clip_left, clip_right;
extern uint8_t pic_colour, tiles_used, tiles_stamp, find_left;
extern uint8_t *tiles_at, slot_stamp[128];
extern uint16_t slot_tile[128];
void tiles_out(void);
uint8_t *find_post(uint8_t *from) __z88dk_fastcall;

/* street.c, bank view */
void *view_start(void);                 /* once */
void *view_reset(void);                 /* both pictures are drawn again from nothing */
void *view_pass(void);                  /* after a pass of the rules */
void *view_frame(void *part);           /* makes the hidden picture. part: 0 to 256 of the pass */

void ground_all(void);
void walls_all(void);
extern int16_t gap_left, gap_right;
void view_gap(uint8_t side);

/* things.c */
void things_start(void);
void things_pass(void);
void things_frame(uint16_t part);
uint16_t times(uint16_t a, uint16_t b) __z88dk_callee;      /* a * b / 256 */
int16_t part_of(int16_t n, uint8_t part) __z88dk_callee;    /* n * part / 256 */

#endif
