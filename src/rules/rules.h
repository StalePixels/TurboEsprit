/* The rules: the city, the traffic, the player's car. They change the state
 * once a pass and never the screen. docs/map.md describes the original. */
#ifndef RULES_H
#define RULES_H

#include <stdint.h>

/* A cell of the board has the address that it has in the original:
 * 0x5C00-0x63FF the road ahead, a page for each lane, and 0xFD60-0xFFFF the
 * two side roads, 12 cells for each row. */
typedef uint16_t cell_t;
#define CELL(lane, at) ((cell_t)((uint16_t)(lane) << 8 | (uint8_t)(at)))
#define LANE(c) ((uint8_t)((c) >> 8))
#define AT(c) ((uint8_t)(c))

#define C_BODY 0xFF             /* the rest of a car's length */
#define BESIDE_RIGHT 0xFD            /* a car that reaches in from the lane before */
#define BESIDE_LEFT 0xFE             /* the same from the lane after */

/* Flags of a thing. */
#define F_ON 0x80
#define F_SIDE 0x40             /* on a side road */
#define F_HALF 0x20             /* in the right half of the road */
#define F_STEER 0x08
#define F_CHANGE 0x04           /* on its way to another lane */
#define F_CRASH 0x02
#define F_STOP 0x01
/* Kinds. */
#define K_CAR 0x01
#define K_SPECIAL 0x02
#define K_GANG 0x04             /* one of the three cars of gang[] */
/* Plans of a car. */
#define P_TURNING 0x03
#define P_TURN 0x80
#define P_RIGHT 0x40
#define P_CROSS 0x10            /* turns across the other lane */
#define P_HALT 0x20

typedef struct {
    uint8_t sub;                /* eighths of a lane */
    uint8_t fl;
    uint8_t kind;               /* the two top bits count the explosion */
    uint8_t ink;
    uint8_t pic;
    uint8_t dir;                /* 0 away from us, 1 to the right, 2 to us, 3 to the left. +4, +8: in a turn */
    uint8_t at, lane;           /* the cell */
    uint8_t out, row;           /* on a side road: cells from the corner, and the row */
    uint8_t plan;
    uint8_t speed;
} thing_t;

/* A gang car. */
#define G_ARRIVED 0x04          /* it is a thing on the board */
#define G_NEAR 0x08
#define G_BEATEN 0x40
#define G_GONE 0x80
#define S_DRUGS 1
#define S_MEETS 2               /* waits at the meeting place, or is on its way */
#define S_HOME 4                /* it has what it came for, or was warned */
#define S_PAID 8

#define N_WALKERS 3             /* things 1 to 3 */
#define ME 12
#define N_THINGS 28

typedef struct {
    uint8_t fl;                 /* bits 0-1 heading; 04 arrived, 08 in view, 40 stopped, 80 gone */
    uint8_t x, y;               /* the junction behind it */
    uint8_t nx, ny;             /* the junction in front of it */
    uint8_t at;                 /* the way between them, up to 0x5E */
    uint8_t state;
    uint8_t skill;
    uint8_t hx, hy;             /* where it goes, or came from */
} gang_t;

typedef struct {
    uint8_t cross;              /* the width of the cross street */
    uint8_t lanes;              /* its lanes each way */
    uint8_t rest[6];
} width_t;

typedef struct {
    uint8_t left, right;        /* the outer lanes: the pavements */
    uint8_t rest1[7];
    uint8_t lanes;              /* each way */
    uint8_t trim1, trim2;
} layout_t;

typedef struct {
    /* where we are */
    uint8_t jx, jy;             /* the junction ahead: east, north */
    uint8_t ox, oy;             /* the last one */
    uint8_t heading;            /* 0 north, 1 east, 2 south, 3 west */
    uint8_t exits;              /* 1 right, 2 here, 4 left, 8 ahead: set when there is no road */
    uint8_t in_exits, out_exits;
    uint8_t here, there;        /* kinds of this road and of the cross street */
    uint8_t kind_was;
    layout_t road;
    uint8_t lanes_was;
    uint8_t cross, cross_was;
    uint8_t cross_lanes;
    uint8_t along;              /* how far the block has gone by */
    cell_t view_end;                 /* the farthest cell in view, left lane */
    uint16_t scroll;            /* cells of this pass, with a sign */
    uint8_t prio, stop;         /* who gives way at the junction */
    uint8_t lights;             /* 1: it has traffic lights */
    uint8_t busy;               /* 1: a car is crossing; 80: a junction with one side street */
    uint8_t zebra_far, zebra_near;
    uint8_t moved;              /* how we came to this block: 0 left, 1 right, 2 ahead, 3 back, 4 round */
    uint8_t shape;
    uint8_t swap;               /* building pattern of a one-sided junction */

    /* time */
    uint8_t pass;
    uint8_t light_time, light, light_next;
    uint8_t light_at;
    uint16_t seed;

    /* the car */
    uint8_t myfl;
    uint8_t turns, slide;       /* steps left of a turn; how long the tyres slide */
    int8_t speed;
    uint8_t revs;
    uint8_t gear;               /* offset of the gear in gears[] */
    uint8_t held, throttle;
    uint8_t steps;              /* cells of this pass */
    uint8_t keys_was;
    cell_t target;
    uint8_t dist;
    uint8_t arrow;              /* 1 left, 2 right */
    uint8_t arrow_lit;
    uint8_t heat, fuel;
    uint16_t tank;
    uint8_t alert;              /* ALERT_ */
    uint8_t msg_time;
    uint8_t map;                /* 1: the map shows, 2: its key is down */
    uint8_t play;               /* 0: practice */
    uint8_t lives;
    uint8_t ending, ended;      /* passes until the life is over; the game is over */
    uint16_t score, penalty;
    uint8_t skill[4];           /* speed of the gang, of the hit car, haste, armour */
    uint8_t hits;               /* what the hit car can take */

    /* the gang */
    uint8_t meet_x, meet_y;
    uint8_t gate_x, gate_y;
    uint8_t send_time, gives;
    uint8_t next_home;

    /* of one pass */
    uint8_t want, seen, count, reach, met;

    /* for the picture and the sound */
    uint8_t skid;               /* the tyres squeal */
    uint8_t shot, shot_to, gun_x;
    uint8_t blank;              /* another view: do not go there smoothly */
    uint8_t new_life;           /* a life starts */
} state_t;

/* What the original has in tables. */
typedef struct {
    uint8_t map[256];
    uint8_t kind_x[32], kind_y[32];
    uint8_t edge_x, edge_y;
    uint8_t homes[17];
    layout_t layouts[3];
    width_t widths[3];
    uint8_t lane_rules[64];
    uint8_t shape_of[128];
    uint8_t shapes[32];
    uint8_t allow[16];
    uint8_t arcs[24];
    uint8_t gears[45];
    uint8_t turns[16];
    uint8_t paces[33];
    uint8_t phases[17];
    uint8_t scale[58];          /* pixels for 32 units, at each distance */
    uint8_t skills[16];
    thing_t first[N_THINGS];    /* the things at the start */
    uint8_t distance_of[36];
    /* the buildings on each side, from the far end of the block: height, flags */
    uint8_t left[18], right[18];
} world_t;

/* The world has two pages, at 0x4000 and 0x6000: the tables, and the board from
 * 0x5B00 on. A cell is there at its own address without the top bit. */
#ifdef HOST
extern uint8_t world[0x4000];
#define W (*(world_t *)world)
#define cell(c) (world[((c) & 0x7FFF) - 0x4000])
#define roll() host_rand()
uint8_t host_rand(void);
#else
#define W (*(world_t *)0x4000)
#define cell(c) (*(uint8_t *)((c) & 0x7FFF))
uint8_t roll(void);
#endif

#define ALERT_FUEL 1
#define ALERT_OVER 2            /* this life ends without a crash */
#define ALERT_TEXT 4            /* a message shows */
#define ALERT_CRASH 8

extern state_t g;
extern thing_t things[N_THINGS];
extern gang_t gang[3];
extern thing_t saved;

#define me things[ME]
#define UNDER 0x5B00            /* the original has a table of mirrored bytes there, and cars look at it */
#define ROAD 0x5C00
#define OVER 0x6400             /* to 0x68FF: always 0 */
#define SIDES 0xFD60
#define SIDE_LEFT 0xFD6B
#define SIDE_RIGHT 0xFEB0

/* Keys: 1 left, 2 right, 4 slow, 8 fast, 10 fire, 20 map, 40 quit. */
#define KEY_LEFT 1
#define KEY_RIGHT 2
#define KEY_SLOW 4
#define KEY_FAST 8
#define KEY_FIRE 0x10
#define KEY_MAP 0x20
#define KEY_QUIT 0x40
extern uint8_t keys;

/* The cheats, 0 or 1. With all of them 0 the rules are the original's. */
extern uint8_t cheat_lives;     /* a life that ends without KEY_QUIT does not count */
extern uint8_t cheat_fuel;      /* the tank stays as it is */
extern uint8_t cheat_cool;      /* the heat stays under 10, where the engine overheats */
extern uint8_t cheat_safe;      /* the hit car only bumps */

/* What the rules tell the rest of the program. */
#define SAY_VIEW 1              /* the direction, or the name of the map */
#define SAY_GAME_OVER 2
#define SAY_FAULT 3
#define SAY_OVERHEAT 4
#define SAY_SEIZED 5
#define SAY_LOW_FUEL 6
#define SAY_NO_FUEL 7
#define SAY_REPAIRED 8
#define SAY_SUBMITS 9
#define SAY_SEEN 10
#define SAY_HIDING 11
#define SAY_ESCAPED 12
#define SAY_DRUGS 13
#define SAY_RUNNING 14
#define SAY_CLOSING 15
#define SAY_BANG 16
#define SAY_LOTUS 17
void say(uint8_t what, uint8_t who, uint8_t where);

#define SND_CRASH 1
#define SND_KERB 2
#define SND_SHOT 3
#define SND_POINTS 4
#define SND_ARROW 5
#define SND_BLAST 6
#define SND_LIFE 7
#define SND_MSG 8
#define SND_WALKER 9
void sound(uint8_t what);

/* board.c */
uint16_t next_seed(void);
uint8_t outer_lane(const thing_t *t);
cell_t side_cell(uint8_t right, uint8_t row);
void to_side(thing_t *t);
uint8_t take_off(thing_t *t, uint8_t fl);
uint8_t put_on(thing_t *t, uint8_t id);
uint8_t put_at(thing_t *t, uint8_t id, cell_t c);
uint8_t clear4(cell_t c, uint8_t back);
uint8_t what_is(cell_t c, uint8_t way);
uint8_t thing_blocking(const thing_t *t);
cell_t blocked_cell(void);
void block_at(cell_t c, uint8_t by);
uint8_t take_from(thing_t *t, uint8_t fl, cell_t c);
uint8_t put_walker(cell_t c, uint8_t id);
void off_walker(cell_t c, uint8_t id);
uint8_t side_step(thing_t *t, uint8_t n, uint8_t lane);
void set_cell(thing_t *t, cell_t c);
uint8_t is_mouth(uint8_t v);

/* road.c */
void step(uint8_t dir, uint8_t *x, uint8_t *y);
uint8_t road_kind(const uint8_t *table, uint8_t n);
uint8_t exits_at(uint8_t x, uint8_t y);
void block_make(void);
void board_make(void);
void lights_set(uint8_t v);
void lights_next(void);
void scroll_pass(void);

/* shared.c */
extern uint8_t allow, dice;
uint8_t allowed(uint8_t kind);
void spawn_road(thing_t *t);

/* traffic.c */
void traffic_pass(void);
void walkers_pass(void);
void plan_make(thing_t *t);
void spawn_ahead(thing_t *t);
void side_move(thing_t *t, uint8_t sub, uint8_t under, cell_t *c, uint8_t *gone);
void gone(thing_t *t);

/* gang.c */
gang_t *gang_of(const thing_t *t);
void gang_pass(void);
void gang_reset(void);
void gang_lost(thing_t *t);
void gang_left(thing_t *t);
void gang_enter(void);
extern thing_t *entered;        /* the last one that gang_enter tried, or 0 */
void gang_restart(gang_t *k);
void gang_warn(void);
void gang_place(const thing_t *t, gang_t *out);

/* walkers.c */
void walker_gone(const thing_t *t);

/* car.c */
void car_pass(void);
void car_free(void);            /* after a pass */
void score_add(uint8_t n);
void penalty_add(uint8_t n);
void me_off(void);
uint8_t me_on(void);
void me_settle(void);
void pedals(void);
uint8_t across_at(const thing_t *t);

/* engine.c */
void heat_pass(void);
void cool_pass(void);
void tank_fill(void);
void arrow_blink(void);

/* game.c. streets_pass is in main.c: walkers_pass and traffic_pass in their bank */
void streets_pass(void);
void rules_load(void);
void city_load(uint8_t city);
void race_start(uint8_t skill, uint8_t play);
void life_start(void);
uint8_t race_pass(void);

#endif
