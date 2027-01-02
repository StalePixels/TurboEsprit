/* Written by tools/art/pack_view.py. */
#ifndef SPACE_H
#define SPACE_H

#define VIEW_ROWS 136
#define HORIZON 46
#define EYE 24
#define FAR_CELLS 58
#define VIEW_PAGES 50
#define NEAR_PAGES { 20, 30, 40 }
#define V_DISTANCE 0x0000
#define V_ROWS 0x03C0
#define V_BAND 0x0474
#define V_WIDE 0x04CE
#define V_ROAD 0x05DC
#define V_SCALE 0x06EA
#define V_SKY 0x0A00
#define V_END 0x0A88
#define C_TOWER 14
#define C_DASH 16
#define C_SLAB 32
#define C_ROAD 48
#define C_LINE 54
#define C_LEFT 64
#define C_RIGHT 88
#define C_FACE 112
#define C_LEFT_FAR 136
#define C_RIGHT_FAR 160
#define C_SIDE_ROAD 60
#define C_SIDE_PAVE 61
#define C_SIDE_KERB 62
#define C_PANEL 184

#endif
