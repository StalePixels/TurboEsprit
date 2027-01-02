/* The state of the game. In main memory, for all banks read it. */
#include "rules.h"

#ifdef HOST
uint8_t world[0x4000];
#endif
state_t g;
thing_t things[N_THINGS];
gang_t gang[3];
thing_t saved;
uint8_t keys;
uint8_t cheat_lives, cheat_fuel, cheat_cool, cheat_safe;
