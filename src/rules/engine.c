/* Fuel and temperature. */
#include "rules.h"

void tank_fill(void)
{
    g.fuel = 11;
    g.tank = 40;
}

void arrow_blink(void)
{
    if (!(g.pass & 1))
        return;
    g.arrow_lit ^= 1;
    sound(SND_ARROW);
}

/* Once in 64 passes. */
void heat_pass(void)
{
    uint8_t r, v, up;

    if ((g.pass & 0x3F) || g.arrow || (g.alert & ALERT_OVER))
        return;
    r = roll();
    if (!(r & 0x42)) {
        v = g.heat;
        if (g.alert & ALERT_FUEL)
            up = r & 0x0C;
        else {
            if ((uint8_t)g.seed == 0x68) {
                g.alert |= ALERT_FUEL;
                say(SAY_FAULT, 0, 0);
            }
            up = v < 7 || (v == 7 && (r & 0x20));
        }
        if (up)
            ++v;
        else if (v)
            --v;
        if (cheat_cool && v > 9)
            v = 9;
        g.heat = v;
        if (v == 10)
            say(SAY_OVERHEAT, 0, 0);
        else if (v > 10) {
            g.alert |= ALERT_OVER;
            say(SAY_SEIZED, 0, 0);
        }
    }
    if (cheat_fuel)
        return;
    if (g.tank >= g.revs) {
        g.tank -= g.revs;
        return;
    }
    g.tank = 40;
    if (!--g.fuel) {
        g.alert |= ALERT_OVER;
        say(SAY_NO_FUEL, 0, 0);
    } else if (g.fuel == 1)
        say(SAY_LOW_FUEL, 0, 0);
}

/* At a garage: a street with one side. */
void cool_pass(void)
{
    if (!(g.busy & 0x80) || !(me.fl & F_SIDE) || g.arrow)
        return;
    if (g.alert & ALERT_FUEL) {
        g.alert &= ~ALERT_FUEL;
        say(SAY_REPAIRED, 0, 0);
    }
    g.tank += 3;
    if (g.tank < 40)
        return;
    if (++g.fuel == 12)
        tank_fill();
    else
        g.tank = 20;
}
